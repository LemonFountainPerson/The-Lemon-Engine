#include "LemonEngine.h"


//static int outgoing = 0;

// isaac64 RNG should only be used by Networking, as it is often re-seeded for encryption (For regular game RNG use PickRandomIntBetween or PickRandomFloatBetween)
void randinitTime(void);

void randinit(NetworkKey seed);

void isaac64(void);

Uint64 rand64(void);


bool InitialiseNetwork(void)
{
	if (!NET_Init())
	{
		SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Error", "Failed to initialise Networking! \nEnsure SDL3_net.dll is in directory with executable.", NULL);

		return false;
	}

	Networking.online = false;
	Networking.connectMode = OFFLINE;
	Networking.NetworkTick = 0;

	InitialiseMessageLog(&Networking.Chat, 20);

	Networking.serverPort = 0;
	Networking.serverAddress = NULL;
	Networking.clientID = NO_CLIENT_ID;

	Networking.timeElapsed = 0.0;
	NewConsoleVariable("net_updaterate", "time between updates", CONVAR_FLOAT, "0.033", 0);
	NewConsoleVariable("net_connectiontimeout", "max time allowed before a connection is considered lost", CONVAR_FLOAT, "16.0", 0);
	NewConsoleVariable("net_password", "password required to join server", CONVAR_STRING, "\0", CONFLAG_PROTECTED);


	Networking.Server = NULL;
	Networking.streamedData = NULL;
	for (int i = 0; i < MAX_CLIENTS; i++)
	{	
		Networking.Clients[i].socket = NULL;
		ClearClientSlot(i);
	}
	Networking.clientCount = 0;

	for (int i = 0; i < MAX_BLOCKED_CLIENTS; i++)
	{
		Networking.blockedIPs[i] = NULL;
	}
	Networking.blockedIndex = 0;

	strcpy(Networking.ClientUsername, "Unnamed");
	strcpy(Networking.serverUsername, "Unnamed");
	
	memset(&Networking.NetworkEvents, 0, sizeof(GameEventManager));
	resetTrackedObjects();

	CopyString(Networking.setUpString, LEMON_VERSION, SETUP_STRING_LENGTH);

	return true;
}

bool IsOnline(void)
{
	return Networking.online;
}

bool OpenServer(const char ip[], Uint16 portNumber)
{	
	if (!LEMON_NETWORKING_ENABLED)
	{
		return false;
	}

	if (Networking.connectMode == SERVER)
	{
		putConsole("Server already running!");
		return false;
	}

	if (Networking.connectMode == CLIENT)
	{
		putConsole("Currently connected to server; disconnect before attempting to create own server.");
		return false;
	}

	Networking.streamedData = malloc(sizeof(LargePacketBuffer) * MAX_CLIENTS);
	if (Networking.streamedData == NULL)
	{
		putConsoleError("Failed to initialise streamed data buffers!");
		return false;
	}
	memset(Networking.streamedData, 0, sizeof(LargePacketBuffer) * MAX_CLIENTS);

	if (ip == NULL || ip[0] == '\0' || strcmp(ip, "NULL") == 0)
	{
		Networking.serverAddress = NULL;
		Networking.connectMode = SERVER_CREATING_SOCKET;
	}
	else
	{
		Networking.serverAddress = NET_ResolveHostname(ip);
		Networking.connectMode = SERVER_RESOLVING_ADDRESS;
	}

	Networking.serverPort = portNumber;
	Networking.timeElapsed = 0.0;

	return true;
}

void CloseServer(void)
{
	if (Networking.connectMode != SERVER)
	{
		return;
	}

	Networking.online = false;
	Networking.connectMode = OFFLINE;

	for (int i = 0; i < MAX_BLOCKED_CLIENTS; i++)
	{
		if (Networking.blockedIPs[i] != NULL)
		{
			NET_UnrefAddress(Networking.blockedIPs[i]);
			Networking.blockedIPs[i] = NULL;
		}
	}

	if (Networking.streamedData != NULL)
	{
		free(Networking.streamedData);
		Networking.streamedData = NULL;
	}
	
	for (int i = 0; i < MAX_CLIENTS; i++)
	{
		ClearClientSlot(i);
	}

	Networking.clientCount = 0;

	if (Networking.serverAddress != NULL)
	{
		NET_UnrefAddress(Networking.serverAddress);
		Networking.serverAddress = NULL;
	}

	if (Networking.Server != NULL)
	{
		NET_DestroyServer(Networking.Server);
		Networking.Server = NULL;
	}

	CleanUpUnownedTrackedObjects();
	resetTrackedObjects();

	putConsole("Server closed!");

	return;
}

bool ConnectToServer(const char ip[], Uint16 portNumber)
{
	if (!LEMON_NETWORKING_ENABLED)
	{
		return false;
	}

	if (Networking.connectMode == SERVER)
	{
		putConsole("Server already running!");
		return false;
	}

	if (Networking.connectMode == CLIENT)
	{
		DisconnectFromServer();
	}

	Networking.streamedData = malloc(sizeof(LargePacketBuffer));
	if (Networking.streamedData == NULL)
	{
		putConsoleError("Failed to initialise streamed data buffer!");
		return false;
	}
	memset(Networking.streamedData, 0, sizeof(LargePacketBuffer));

	Networking.serverAddress = NET_ResolveHostname(ip);
	if (Networking.serverAddress == NULL)
	{
		return false;
	}

	Networking.connectMode = CLIENT_RESOLVING_ADDRESS;
	Networking.serverPort = portNumber;
	Networking.timeElapsed = 0.0;

	return true;
}

void DisconnectFromServer(void)
{
	if (Networking.connectMode != CLIENT)
	{
		return;
	}

	if (Networking.serverAddress != NULL)
	{
		NET_UnrefAddress(Networking.serverAddress);
		Networking.serverAddress = NULL;
	}

	if (Networking.streamedData != NULL)
	{
		free(Networking.streamedData);
		Networking.streamedData = NULL;
	}

	CleanUpUnownedTrackedObjects();
	resetTrackedObjects();

	if (Networking.Clients[SERVER_CLIENT_SLOT].State == CLIENT_STATE_JOINED)
	{
		NetworkPacket packet = {0};
		packet.type = PACKET_CLIENT_DISCONNECTED;
		packet.tickSent = TickNumber();
		packet.data.disconnect.clientID = Networking.clientID;
		strcpy(packet.data.disconnect.reason, "Disconnect by user");

		WritePacketToClient(SERVER_CLIENT_SLOT, packet);
		SDL_Delay(50);
	}

	ClearClientSlot(SERVER_CLIENT_SLOT);
	Networking.online = false;
	Networking.connectMode = OFFLINE;
	Networking.clientID = NO_CLIENT_ID;
	CopyString(Networking.serverUsername, GetMyUsername(), MAX_LEN);
	
	return;
}

void DisconnectWithMessage(const char message[])
{
	putConsole("Disconnecting... (%s)", message);

	DisconnectFromServer();

	return;
}

void CleanUpNetworkData(void)
{
	if (Networking.connectMode == SERVER)
	{
		CloseServer();
	}
	else if (Networking.connectMode == CLIENT)
	{
		DisconnectFromServer();
	}

	NET_Quit();

	return;
}

void ClearClientSlot(int index)
{
	ClientSlot *slot = &Networking.Clients[index];

	if (slot->socket != NULL)
	{
		NET_DestroyStreamSocket(slot->socket);
		slot->socket = NULL;
	}

	slot->username[0] = '\0';
	slot->State = CLIENT_STATE_DISCONNECTED;
	slot->Timer = 0.0;
	ClearPacketBuffer(&slot->packetBuffer);
	slot->CamPos.x = 0.0;
	slot->CamPos.y = 0.0;
	slot->prevCamPos.x = 0.0;
	slot->prevCamPos.y = 0.0;

	memset(&slot->key, 0, sizeof(NetworkKey));
	memset(&slot->p, 0, sizeof(NetworkKey));
	
	return;
}

void ClearPacketBuffer(PacketBuffer *input)
{
	input->bytesRead = 0;
	memset(&input->packet, 0, sizeof(NetworkPacket));

	return;
}

void resetTrackedObjects(void)
{
	for (int i = 0; i < MAX_TRACKED_OBJECTS; i++)
	{
		Networking.TrackedObjects[i].ownerID = NO_CLIENT_ID;
		ClearObjectReference(&Networking.TrackedObjects[i].object);
		Networking.TrackedObjects[i].OriginWorld = NULL;
		Networking.TrackedObjects[i].clientDeleted = false;
		Networking.TrackedIDs[i] = -1;
	}

	Networking.TrackedObjectCount = 0;

	return;
}

void CleanUpUnownedTrackedObjects(void)	// should be used for clean-up only
{
	if (Networking.connectMode != OFFLINE)
	{
		return;
	}

	TrackedObject *list = Networking.TrackedObjects;
	for (int i = 0; i < MAX_TRACKED_OBJECTS; i++)
	{
		if (list[i].ownerID == Networking.clientID || list[i].ownerID == NO_CLIENT_ID)
		{
			continue;
		}

		ClearTrackedObject(i);
	}

	return;
}

void deleteTrackedObjectsOwnedBy(int ownerClientID)
{
	TrackedObject *list = Networking.TrackedObjects;

	for (int i = 0; i < MAX_TRACKED_OBJECTS; i++)
	{
		if (list[i].ownerID != ownerClientID)
		{
			continue;
		}

		RemoveTrackedObject(i);
	}

	return;
}

void CleanUpTrackedObjectsFromWorld(World *GameWorld)
{
	TrackedObject *list = Networking.TrackedObjects;

	for (int i = 0; i < MAX_TRACKED_OBJECTS; i++)
	{
		if (list[i].OriginWorld != GameWorld)
		{
			continue;
		}

		ClearTrackedObject(i);
	}

	return; 
}

void setTrackedObjectPreviousPositions(void)
{
	TrackedObject *list = Networking.TrackedObjects;

	for (int i = 0; i < MAX_TRACKED_OBJECTS; i++)
	{
		if (!ObjectDeleted(list[i].object))
		{
			PhysicsBox *objBox = getBox(GetObject(list[i].object));
			list[i].prevXPos = objBox->xPos + (objBox->xSize / 2);
			list[i].prevYPos = objBox->yPos + (objBox->ySize / 2);
		}
	}

	return; 
}

void removeClient(int index, const char reason[])
{
	if (!inRange(index, 0, MAX_CLIENTS - 1))
	{
		return;
	}

	if (Networking.connectMode == SERVER)
	{
		ClientSlot *client = &Networking.Clients[index];

		if (client->State == CLIENT_STATE_DISCONNECTED)
		{
			return;
		}

		client->State = CLIENT_STATE_LEAVING;
		client->Timer = 0.0;

		// tell other clients that this client has left the game
		NetworkPacket packet = {0};
		packet.type = PACKET_CLIENT_DISCONNECTED;
		packet.tickSent = TickNumber();
		packet.data.disconnect.clientID = index;
		strcpy(packet.data.disconnect.reason, reason);

		SendPacketToAllClients(packet);

		deleteTrackedObjectsOwnedBy(index);
	}

	const char *name = GetUsername(index);

	if (name == NULL || name[0] == '\0')
	{
		return;
	}

	if (reason != NULL)
	{
		putConsole("%s left the game (%s)", name, reason);
	}
	else
	{
		putConsole("%s left the game", name);
	}

	return;
}


void OpenedServer(World *GameWorld)
{

	return;
}

void NewClientJoinedServer(int clientID)
{
	putConsole("%s joined the game", GetUsername(clientID));
	
	return;
}

void JoinedServer(World *GameWorld)
{

	return;
}

const char* GetUsername(int clientID)
{
	if (Networking.clientID == clientID || clientID == LOCAL_CLIENT_ID)	
	{
		return GetMyUsername();
	}

	if (IsOnline())
	{
		if (clientID >= 0 && clientID < MAX_CLIENTS)
		{
			return Networking.Clients[clientID].username;
		}

		if (clientID == SERVER_CLIENT_ID)
		{
			return Networking.serverUsername;
		}
	}

	return "\0";
}

const char* GetMyUsername(void)
{
	return Networking.ClientUsername;
}

void SetUsernameLocally(int clientID, const char username[])
{
	if (clientID == Networking.clientID || clientID == LOCAL_CLIENT_ID)
	{
		CopyStringSafe(Networking.ClientUsername, username, MAX_LEN);

		clientID = Networking.clientID;
	}

	if (clientID >= 0)
	{
		CopyStringSafe(Networking.Clients[clientID].username, username, MAX_LEN);
	}
	else if (clientID == SERVER_CLIENT_ID)
	{
		CopyStringSafe(Networking.serverUsername, username, MAX_LEN);
	}

	return;
}

void SetMyUsername(const char newUsername[])
{
	SetUsername(newUsername, Networking.clientID);
}

void SetUsername(const char newUsername[], int clientID)
{
	if (Networking.connectMode != SERVER && clientID != Networking.clientID)
	{
		return;
	}

	SetUsernameLocally(clientID, newUsername);

	if (!IsOnline())
	{
		return;
	}
	
	NetworkPacket packet = {0};
	packet.type = PACKET_CLIENT_NAME;
	packet.tickSent = TickNumber();
	packet.data.clientInfo.clientID = clientID;
	strcpy(packet.data.clientInfo.clientUsername, GetUsername(clientID));

	if (Networking.connectMode == CLIENT)
	{
		WritePacketToClient(SERVER_CLIENT_SLOT, packet);
	}
	else if (Networking.connectMode == SERVER)
	{
		SendPacketToAllClientsExcept(packet, clientID);
	}

	return;
}

void KickClient(const char username[])
{
	if (Networking.connectMode != SERVER)
	{
		return;
	}

	for (int i = 0; i < MAX_CLIENTS; i++)
	{
		if (Networking.Clients[i].socket != NULL && strcmp(Networking.Clients[i].username, username) == 0)
		{
			KickClientID(i);

			return;
		}
	}

	putConsole("Couldn't find '%s'", username);

	return;
}


bool KickClientID(int ClientID)
{
	if (Networking.connectMode != SERVER || ClientID < 0)
	{
		return false;
	}

	ClientSlot *kickTarget = &Networking.Clients[ClientID];

	if (kickTarget->State == CLIENT_STATE_JOINED)
	{
		NetworkPacket packet = {0};
		packet.type = PACKET_CLIENT_DISCONNECTED;
		packet.tickSent = TickNumber();
		packet.data.disconnect.clientID = ClientID;
		strcpy(packet.data.disconnect.reason, "Kicked");

		WritePacketToClient(ClientID, packet);

		// save IP to block it from reconnecting
		NET_StreamSocket *socket = Networking.Clients[ClientID].socket;
		Networking.blockedIndex = Networking.blockedIndex % MAX_BLOCKED_CLIENTS; 
		Networking.blockedIPs[Networking.blockedIndex] = NET_GetStreamSocketAddress(socket);
		Networking.blockedIndex = (Networking.blockedIndex + 1) % MAX_BLOCKED_CLIENTS;

		removeClient(ClientID, "Kicked");

		return true;
	}
	
	return false;
}

bool WritePacketToSocket(NET_StreamSocket *socket, NetworkPacket *packet)
{
	//outgoing += sizeof(NetworkPacket);
	return NET_WriteToStreamSocket(socket, packet, sizeof(NetworkPacket));
}

bool WritePacketToClient(int client, NetworkPacket packet)
{
	// a copy is used in case the data needs to be re-used outside this function
	//outgoing += sizeof(NetworkPacket);
	encryptPacket(&packet, Networking.Clients[client].key);
	return NET_WriteToStreamSocket(Networking.Clients[client].socket, &packet, sizeof(NetworkPacket));
}

void encryptPacket(NetworkPacket *input, NetworkKey key)
{
	// CBC implementation
	randinitTime();
	Uint64 padding = rand64();

	randinit(key);

	Uint64 *plain = (Uint64 *)input;

	// if padding is not the first 8 bytes, swap it with whatever is actually there, to be swapped back at decryption
	int offset = offsetof(NetworkPacket, padding);
	if (offset != 0)
	{
		plain[offset / 8] = plain[0];
	}

	plain[0] = padding;
	
	Uint64 prevBlock = 0;
	int size64 = sizeof(NetworkPacket) / 8; // engine is 64-bit, so we can assume size will always be a multiple of 8 bytes
	int i = 0;

	while (i < size64)
	{	
		plain[i] = plain[i] ^ prevBlock;
		plain[i] += rand64();
		prevBlock = plain[i];

		i++;
	}

	return;
} 

void decryptPacket(NetworkPacket *input, NetworkKey key)
{
	randinit(key);

	Uint64 *plain = (Uint64 *)input;
	Uint64 blockCopy;
	Uint64 prevBlock = 0;
	int size64 = sizeof(NetworkPacket) / 8; // engine is 64-bit, so we can assume size will always be a multiple of 8 bytes
	int i = 0;
	
	while (i < size64)
	{	
		blockCopy = plain[i];
		plain[i] -= rand64();
		plain[i] = plain[i] ^ prevBlock;
		prevBlock = blockCopy;
		i++;
	}

	int offset = offsetof(NetworkPacket, padding);
	if (offset != 0)
	{
		// if swapping back, the padding value will also hold hold this first value, but this makes no difference
		plain[0] = plain[offset / 8];
	}

	return;
}

void SendPacketToAllClients(NetworkPacket packet)
{
	int count = Networking.clientCount;
	ClientSlot *Clients = Networking.Clients;
	for (int i = 0; i < MAX_CLIENTS && count > 0; i++)
	{
		if (Clients[i].State == CLIENT_STATE_JOINED)
		{
			// pasted from WritePacketToClient to avoid packet copying 
			WritePacketToClient(i, packet);
			count--;
		}
	}

	return;
}

void SendPacketToAllClientsExcept(NetworkPacket packet, int exception)
{
	ClientSlot *Clients = Networking.Clients;
	int count = Networking.clientCount;
	for (int i = 0; i < MAX_CLIENTS && count > 1; i++)
	{
		if (i != exception && Clients[i].State == CLIENT_STATE_JOINED)
		{
			WritePacketToClient(i, packet);
			count--;
		}
	}

	return;
}

int ReadPacketFromClient(int client, NetworkPacket *dest)
{
	NET_StreamSocket *socket = Networking.Clients[client].socket;
	PacketBuffer *buffer = &Networking.Clients[client].packetBuffer;

	// previous network update had an incomplete packet read, continue it here
	if (buffer->bytesRead > 0)
	{
		int remainingBytes = sizeof(NetworkPacket) - buffer->bytesRead;
		Uint8 *packet = (Uint8 *)&buffer->packet;
		int bytesRead = NET_ReadFromStreamSocket(socket, &packet[buffer->bytesRead], remainingBytes);
		buffer->bytesRead += bytesRead;

		if (buffer->bytesRead < sizeof(NetworkPacket))
		{
			// if returned -1 for an error, then we should return it as well
			return bytesRead;
		}

		buffer->bytesRead = 0;
		memcpy(dest, &buffer->packet, sizeof(NetworkPacket));
		return sizeof(NetworkPacket);
	}
	else
	{
		int bytesRead = NET_ReadFromStreamSocket(socket, dest, sizeof(NetworkPacket));

		if (bytesRead < sizeof(NetworkPacket) && bytesRead > 0)
		{
			// incomplete read, save data read so far and move on
			buffer->bytesRead = bytesRead;
			memcpy(&buffer->packet, dest, bytesRead);
		}

		return bytesRead;
	}
}


// splits big data chunks into smaller pieces to transmit as individual packets
// If data is compressed small enough, only 1 packet may be sent
bool TransmitLargeData(int client, void *input, int sizeBytes, PacketType header, PacketType trailing)
{
	Uint8 compressed[STREAMED_PACKET_MAX_SIZE];
	NetworkPacket packet = {0};
	packet.type = header;
	packet.tickSent = TickNumber();
	int newSize = CompressData(input, sizeBytes, compressed, STREAMED_PACKET_MAX_SIZE);

	// compression failed to meet size requirement or otherwise failed
	if (newSize < 0)
	{
		return false;
	}

	int bytePos = 0;
	while (newSize - bytePos > sizeof(PacketData))
	{
		memcpy(&packet.data, compressed + bytePos, sizeof(PacketData));
		bytePos += sizeof(PacketData);
		WritePacketToClient(client, packet);

		packet.type = trailing;
	}

	memcpy(&packet.data, compressed + bytePos, newSize - bytePos);
	WritePacketToClient(client, packet);

	return true;
}

bool DecodeLargeData(NetworkPacket *input, LargePacketBuffer *inputBuffer, PacketType header, void *dest, int destSize)
{
	if (input == NULL || inputBuffer == NULL || dest == NULL || destSize < 1)
	{
		return false;
	}

	if (input->type == header)
	{
		inputBuffer->size = CompressedDataSize(&input->data);
		inputBuffer->bytesRead = 0;
	}

	if (inputBuffer->size > STREAMED_PACKET_MAX_SIZE || inputBuffer->size < 1)
	{
		return false;
	}

	Uint8 *buffer = (Uint8 *)&inputBuffer->buffer;

	int bytesToRead = clamp(inputBuffer->size, 0, sizeof(PacketData));

	memcpy(buffer + inputBuffer->bytesRead, &input->data, bytesToRead);
	inputBuffer->bytesRead += bytesToRead;
	
	if (inputBuffer->bytesRead < inputBuffer->size)
	{
		// wait until next data block
		return false;
	}

	int result = DecompressData(buffer, inputBuffer->size, dest, destSize);

	if (result <= 0)
	{
		return false;
	}

	return true;
}


// always generates data at least as big as destSize, or failure
// returns size of compressed data, -1 for failure
// compresses in the form [size][data] where size is a 16 bit unsigned int
int CompressData(void *source, int sourceSize, void *dest, int destSize) 
{
	if (sourceSize < 3 || destSize < 3)
	{
		return -1;
	}

	//static Uint8 map[256] = {};

	Uint8 *sourceBytes = (Uint8 *)source;
	Uint8 *destBytes = (Uint8 *)dest;
	int index = 0;
	Uint16 destIndex = 2;

	while (index < sourceSize && destIndex < destSize)
	{
		if (sourceBytes[index] == 0x00)
		{
			destBytes[destIndex] = 0x00;
			destIndex++;
			index++;

			Uint8 count = 1;
			while (sourceBytes[index] == 0x00 && index < sourceSize && count < 255)
			{
				count++;
				index++;
			}

			destBytes[destIndex] = count;
			destIndex++;
		}
		else
		{
			destBytes[destIndex] = sourceBytes[index];
			destIndex++;
			index++;
		}
	}

	if (index < sourceSize)
	{
		return -1;
	}

	memcpy(destBytes, &destIndex, sizeof(Uint16));

	return destIndex;
}

int DecompressData(void *compressed, int compressedMaxSize, void *dest, int destSize) 
{
	if (compressedMaxSize < 3 || destSize < compressedMaxSize)
	{
		return -1;
	}

	Uint8 *compBytes = (Uint8 *)compressed;
	Uint8 *destBytes = (Uint8 *)dest;
	int index = 2;
	int destIndex = 0;
	Uint16 size = 0;
	memcpy(&size, compBytes, sizeof(Uint16));

	if (size > compressedMaxSize)
	{
		return -1;
	}

	while (index < size && destIndex < destSize)
	{
		if (compBytes[index] == 0x00)
		{
			index++;

			Uint8 count = compBytes[index];
			while (destIndex < destSize && count > 0)
			{
				destBytes[destIndex] = 0x00;
				count--;
				destIndex++;
			}

			index++;
		}
		else
		{
			destBytes[destIndex] = compBytes[index];
			destIndex++;
			index++;
		}
	}

	if (index < size)
	{
		return -1;
	}

	return destIndex;
}

int CompressedDataSize(void *input)
{
	if (input == NULL)
	{
		return -1;
	}

	Uint16 count = 0;
	memcpy(&count, input, sizeof(Uint16));

	return (int)count;
}


void UpdateNetworking(World *GameWorld, float deltaTime)
{
	if (!LEMON_NETWORKING_ENABLED || Networking.connectMode == OFFLINE)
	{
		return;
	}

	//outgoing = 0;

	if (Networking.connectMode == CLIENT_RESOLVING_ADDRESS || Networking.connectMode == SERVER_RESOLVING_ADDRESS)
	{
		attemptResolveAddress(deltaTime);
	}
	else if (Networking.connectMode == CLIENT_CREATING_SOCKET)
	{
		attemptClientConnect(GameWorld, deltaTime);	
	}
	else if (Networking.connectMode == SERVER_CREATING_SOCKET)
	{
		attemptServerHost(GameWorld);
	}
	else
	{
		Networking.timeElapsed += deltaTime;

		if (Networking.timeElapsed < GetConVarAsFloat("net_updaterate"))
		{
			return;
		}

		Networking.NetworkTick++;

		if (Networking.connectMode == SERVER)
		{
			updateServer(GameWorld);
		}
		else if (Networking.connectMode == CLIENT)
		{
			updateClient(GameWorld);
		}

		Networking.timeElapsed = 0.0;
	}

	//printf("\nOutgoing: %d bytes / %.2f kb", outgoing, (float)outgoing / 1024.0);

	return;
}


void attemptResolveAddress(float deltaTime)
{
	NET_Status status = NET_GetAddressStatus(Networking.serverAddress);

	if (status == NET_SUCCESS)
	{
		if (Networking.connectMode == CLIENT_RESOLVING_ADDRESS)
		{
			Networking.connectMode = CLIENT_CREATING_SOCKET;
		}
		else
		{
			Networking.connectMode = SERVER_CREATING_SOCKET;
		}

		return;
	}

	Networking.timeElapsed += deltaTime;
								 
	if (Networking.timeElapsed > GetConVarAsFloat("net_connectiontimeout") || status == NET_FAILURE)
	{
		if (Networking.connectMode == SERVER)
		{
			CloseServer();
		}
		else
		{
			DisconnectFromServer();
		}
		
		putConsoleError("Failed to find address after %f seconds", Networking.timeElapsed);
	}
	
	return;
}

void attemptServerHost(World *GameWorld)
{
	if (Networking.Server == NULL)
	{
		Networking.Server = NET_CreateServer(Networking.serverAddress, Networking.serverPort, 0);
	}

	if (Networking.Server == NULL)
	{
		CloseServer();
		putConsoleError("Failed to open server on port %d", Networking.serverPort);
		return;
	}

	Networking.online = true;
	Networking.connectMode = SERVER;
	Networking.timeElapsed = 0.0;
	Networking.clientID = SERVER_CLIENT_ID;
	putConsole("Server online!");

	SetConVarNamed("net_password", "\0");
	SetConVarNamed("cheats", "false");

	loadLevel(GameWorld->level, GameWorld);

	OpenedServer(GameWorld);

	return;
}

void attemptClientConnect(World *GameWorld, float deltaTime)
{
	ClientSlot *mySlot = &Networking.Clients[SERVER_CLIENT_SLOT];

	if (mySlot->socket == NULL)
	{
		mySlot->socket = NET_CreateClient(Networking.serverAddress, Networking.serverPort, 0);
		mySlot->Timer = 0.0;

		if (mySlot->socket == NULL)
		{
			// error
			Networking.connectMode = OFFLINE;
			putConsoleError("Failed to create Client!");
		}

		return;
	}
	
	NET_Status status = NET_GetConnectionStatus(mySlot->socket);
	mySlot->Timer += deltaTime;

	if (status == NET_SUCCESS)
	{
		Networking.online = true;
		Networking.connectMode = CLIENT;
		Networking.Clients[SERVER_CLIENT_SLOT].State = CLIENT_STATE_START;
		mySlot->Timer = 0.0;
		Networking.clientID = NO_CLIENT_ID;
		putConsole("Connection established to server");

		NetworkPacket packet = {0};
		packet.type = PACKET_CLIENT_SETUP;
		packet.tickSent = TickNumber();
		CopyString(packet.data.clientSetup.setupString, Networking.setUpString, MAX_LEN);
		packet.data.clientSetup.trackedObjectCapacity = MAX_TRACKED_OBJECTS;
		packet.data.clientSetup.clientCapacity = MAX_CLIENTS;

		WritePacketToSocket(mySlot->socket, &packet);

		return;
	}

	if (status == NET_FAILURE || mySlot->Timer > GetConVarAsFloat("net_connectiontimeout"))
	{
		DisconnectWithMessage("Server not found!");
	}
	
	return;
}

void updateServer(World *GameWorld)
{
	if (Networking.clientCount < MAX_CLIENTS)
	{
		acceptClients(GameWorld);
	}

	int count = Networking.clientCount;
	ClientSlot *Clients = Networking.Clients;

	for (int i = 0; i < MAX_CLIENTS && count > 0; i++)
	{
		if (Clients[i].socket != NULL)
		{
			if (Clients[i].State == CLIENT_STATE_JOINED)
			{
				receiveClientData(i, GameWorld);
			}
			else
			{
				handlePendingClient(i, GameWorld);
			}
		
			count--;
		}
	}

	// calculate new state of server from received inputs

	count = Networking.clientCount;
	for (int i = 0; i < MAX_CLIENTS && count > 0; i++)
	{
		if (Clients[i].State == CLIENT_STATE_JOINED)
		{
			sendGameEventPackets(i);
			sendTrackedObjectPacketsToClient(i, GameWorld);
			count--;
		}
	}

	setTrackedObjectPreviousPositions();

	deleteAllGameEvents(&Networking.NetworkEvents);

	return;
}


void updateClient(World *GameWorld)
{
	receiveServerData(GameWorld);

	sendGameEventPackets(SERVER_CLIENT_SLOT);
	deleteAllGameEvents(&Networking.NetworkEvents);

	sendTrackedObjectPacketsToServer(GameWorld);

	sendCameraPositionToServer(GameWorld);

	return;
}


bool clientPermitted(NET_StreamSocket *inputSocket)
{
	// check if IP is blacklisted

	bool accepted = true;
	NET_Address *IP = NET_GetStreamSocketAddress(inputSocket);

	for (int i = 0; i < MAX_BLOCKED_CLIENTS; i++)
	{
		if (Networking.blockedIPs[i] != NULL && NET_CompareAddresses(IP, Networking.blockedIPs[i]) == 0)
		{
			accepted = false;
		}
	}

	NET_UnrefAddress(IP);

	return accepted;
}

void acceptClients(World *GameWorld)
{
	ClientSlot *Clients = Networking.Clients;
	int client = 0;
	NET_StreamSocket *newSocket = NULL;
	bool result;

	if (Networking.clientCount >= MAX_CLIENTS)
	{
		client = MAX_CLIENTS;
	}

	while (true)
	{
		result = NET_AcceptClient(Networking.Server, &newSocket);

		if (newSocket == NULL || !result)
		{
			// no pending connections or error
			return;
		}

		while (Clients[client].socket != NULL && client < MAX_CLIENTS)
		{
			client++;
		}
		

		if (!clientPermitted(newSocket) || NET_GetConnectionStatus(newSocket) != NET_SUCCESS)
		{
			// no empty slots found?
			NET_DestroyStreamSocket(newSocket);
		}
		else
		{
			//NET_SimulateStreamPacketLoss(newSocket, 50);
			ClearClientSlot(client);
			ClientSlot *newClient = &Networking.Clients[client];
			newClient->socket = newSocket;
			newClient->State = CLIENT_STATE_START;

			Networking.clientCount++;
		}
	}

	return;
}

void SendSetUpPacket(int client)
{
	NET_StreamSocket *socket = Networking.Clients[client].socket;
	if (socket == NULL)
	{
		return;
	}

	NetworkPacket packet = {0};
	
	packet.type = PACKET_SERVER_SETUP;

	strcpy(packet.data.setup.specs.setupString, Networking.setUpString);
	packet.data.setup.specs.trackedObjectCapacity = MAX_TRACKED_OBJECTS;
	packet.data.setup.specs.clientCapacity = MAX_CLIENTS;

	const char *password = GetConVarAsString("net_password");
	packet.data.setup.passwordRequired = (password[0] != '\0');
	
	// p and g are very small, but by using the shared key as a seed for the rng, large keys can be created with a relatively large number pool
	NetworkKey p = {{103567, 0, 0, 0}};
	NetworkKey g = {{3, 0, 0, 0}};	
	randinitTime();
	NetworkKey serverPrivateKey = GetRandomNetworkKey();

	Networking.Clients[client].key = serverPrivateKey;
	Networking.Clients[client].p = p;

	packet.data.setup.generator = g;
	packet.data.setup.modulus = p;
	packet.data.setup.serverPublicKey = ModularPower(g, serverPrivateKey, p);
	
	WritePacketToSocket(socket, &packet);

	return;
}

bool processSetupPacket(NetworkPacket *packet, World *GameWorld)
{
	if (Networking.connectMode != CLIENT || packet == NULL)	// only clients should accept server set-up packets
	{
		return false;
	}

	ServerSetup *setup = &packet->data.setup;

	if (strcmp(setup->specs.setupString, Networking.setUpString))
	{
		// setup is not what we expected, likely incompatible
		DisconnectWithMessage("Incompatible server");

		return false;
	}

	if (setup->specs.trackedObjectCapacity != MAX_TRACKED_OBJECTS || setup->specs.clientCapacity != MAX_CLIENTS)
	{
		// value is not what we expected, likely incompatible
		DisconnectWithMessage("Incompatible server");

		return false;
	}

	// tell server your username (and give password if necessary)
	randinitTime();
	NetworkKey privateKey = GetRandomNetworkKey();

	// shared key
	NetworkKey shared = ModularPower(setup->serverPublicKey, privateKey, setup->modulus);	
	randinit(shared);

	ClientSlot *mySlot = &Networking.Clients[SERVER_CLIENT_SLOT];
	mySlot->key = GetRandomNetworkKey();

	NetworkPacket clientEntrance = {0};
	clientEntrance.type = PACKET_CLIENT_KEY;
	clientEntrance.data.clientPublicKey = ModularPower(setup->generator, privateKey, setup->modulus);

	WritePacketToSocket(Networking.Clients[SERVER_CLIENT_SLOT].socket, &clientEntrance);

	mySlot->State = CLIENT_STATE_SECURED;

	clientEntrance.type = PACKET_CLIENT_ENTRANCE;
	clientEntrance.tickSent = TickNumber();
	strcpy(clientEntrance.data.clientEnter.clientUsername, GetMyUsername());

	const char *passwordAttempt = GetConVarAsString("net_password");
	if (packet->data.setup.passwordRequired)
	{
		CopyString(clientEntrance.data.clientEnter.password, passwordAttempt, MAX_LEN);
	}

	WritePacketToClient(SERVER_CLIENT_SLOT, clientEntrance);

	return true;
}

bool processWelcomePacket(NetworkPacket *packet, World *GameWorld)
{
	ClientWelcome *welcome = &packet->data.welcome;

	if (welcome->assignedClientID < 0 || welcome->assignedClientID >= MAX_CLIENTS)
	{
		DisconnectWithMessage("Invalid ClientID from Server");
		return false;
	}

	// get clientID; server is telling the client which ID they are
	Networking.clientID = welcome->assignedClientID;
	SetUsernameLocally(Networking.clientID, Networking.serverUsername);

	// match tickrate
	Networking.connectMode = OFFLINE;
	setTickRate(welcome->tickRate);
	SetTickNumber(packet->tickSent + 1);
	Networking.connectMode = CLIENT;

	loadLevel(welcome->level, GameWorld);
	JoinedServer(GameWorld);

	Networking.Clients[SERVER_CLIENT_SLOT].State = CLIENT_STATE_JOINED;

	return true;
}

void handlePendingClient(int clientID, World *GameWorld)
{	
	ClientSlot *client = &Networking.Clients[clientID];

	client->Timer += Networking.timeElapsed;

	if (client->Timer > GetConVarAsFloat("net_connectiontimeout") || client->State == CLIENT_STATE_DISCONNECTED)
	{
		ClearClientSlot(clientID);
		Networking.clientCount--;

		return;
	}

	if (client->State == CLIENT_STATE_LEAVING)
	{
		return;
	}

	NetworkPacket packet = {0};
	int bytes = ReadPacketFromClient(clientID, &packet);
	int packetsRead = 0;	// don't let a client throttle the server by sending too many packets at once

	while (bytes == sizeof(NetworkPacket) && packetsRead < MAX_PACKETS_READ)
	{
		packetsRead++;

		if (client->State == CLIENT_STATE_SECURED)
		{
			decryptPacket(&packet, client->key);
		}

		if (packet.type == PACKET_CLIENT_SETUP && client->State == CLIENT_STATE_START)
		{
			if (!processClientSetupPacket(&packet, clientID))
			{
				return;
			}
		}
		else if (packet.type == PACKET_CLIENT_KEY && client->State == CLIENT_STATE_AWAITING_KEY)
		{
			if (!processClientKeyPacket(&packet, clientID))
			{
				return;
			}
		}
		else if (packet.type == PACKET_CLIENT_ENTRANCE && client->State == CLIENT_STATE_SECURED)
		{
			processClientEntrancePacket(&packet, clientID, GameWorld);
			return;
		}
		else
		{
			removeClient(clientID, "Invalid connection");
			return;
		}

		bytes = ReadPacketFromClient(clientID, &packet);
	}

	return;
}

bool processClientSetupPacket(NetworkPacket *packet, int clientID)
{
	NetworkSetup *setup = &packet->data.clientSetup;
	if (!StringEquals(setup->setupString, Networking.setUpString))
	{
		removeClient(clientID, "Invalid game version");
		return false;
	}

	if (setup->trackedObjectCapacity != MAX_TRACKED_OBJECTS || setup->clientCapacity != MAX_CLIENTS)
	{
		removeClient(clientID, "Invalid game instance");
		return false;
	}

	Networking.Clients[clientID].State = CLIENT_STATE_AWAITING_KEY;
	Networking.Clients[clientID].Timer = 0.0;

	SendSetUpPacket(clientID);

	return true;
}

bool processClientKeyPacket(NetworkPacket *packet, int clientID)
{
	ClientSlot *joinedClient = &Networking.Clients[clientID];

	NetworkKey shared = ModularPower(packet->data.clientPublicKey, joinedClient->key, joinedClient->p);

	randinit(shared);
	joinedClient->key = GetRandomNetworkKey();

	joinedClient->State = CLIENT_STATE_SECURED;

	return true;
}

bool processClientEntrancePacket(NetworkPacket *packet, int clientID, World *GameWorld)
{
	ClientSlot *joinedClient = &Networking.Clients[clientID];

	char receivedPass[MAX_LEN];
	memcpy(receivedPass, packet->data.clientEnter.password, MAX_LEN);


	const char *password = GetConVarAsString("net_password");

	if (password[0] != '\0' && !StringEquals(password, receivedPass))
	{
		removeClient(clientID, "Incorrect password");
		return false;
	}
	
	joinedClient->State = CLIENT_STATE_JOINED;
	SetUsernameLocally(clientID, packet->data.clientEnter.clientUsername);
	NewClientJoinedServer(clientID);

	NetworkPacket response = {0};
	response.type = PACKET_CLIENT_WELCOME;
	response.tickSent = TickNumber();
	response.data.welcome.level = GameWorld->level;
	response.data.welcome.tickRate = EngineSettings.GameTicksPerSecond;
	response.data.welcome.assignedClientID = clientID;
	WritePacketToClient(clientID, response);


	// send all currently joined clients
	sendAllJoinedClients(clientID);

	// send all currently tracked objects 
	sendAllTrackedObjects(clientID);

	// send all variables that should be replicated on the client
	sendAllServerConVars(clientID);

	// tell other clients that this client is joining
	response.type = PACKET_CLIENT_JOINED;
	response.data.clientInfo.clientID = clientID;
	strcpy(response.data.clientInfo.clientUsername, GetUsername(clientID));

	SendPacketToAllClientsExcept(response, clientID);

	return true;
}

void sendAllJoinedClients(int clientID)
{
	if (Networking.connectMode != SERVER)
	{
		return;
	}

	NetworkPacket packet = {0};
	packet.tickSent = TickNumber();
	packet.type = PACKET_CLIENT_JOINED;

	packet.data.clientInfo.clientID = SERVER_CLIENT_ID;
	strcpy(packet.data.clientInfo.clientUsername, Networking.serverUsername);
	WritePacketToClient(clientID, packet);

	ClientSlot *Clients = Networking.Clients;

	for (int i = 0; i < MAX_CLIENTS; i++)
	{
		if (Clients[i].State == CLIENT_STATE_JOINED && i != clientID)
		{
			packet.data.clientInfo.clientID = i;
			strcpy(packet.data.clientInfo.clientUsername, Networking.Clients[i].username);
			WritePacketToClient(clientID, packet);
		}
	}

	return;
}

void sendAllTrackedObjects(int clientID)
{
	if (Networking.connectMode != SERVER)
	{
		return;
	}

	NetworkPacket packet = {0};
	packet.tickSent = TickNumber();
	packet.type = PACKET_OBJECT_ADDED;

	TrackedObject *TrackedObjects = Networking.TrackedObjects;

	for (int index = 0; index < MAX_TRACKED_OBJECTS; index++)
	{
		if (TrackedObjects[index].ownerID == NO_CLIENT_ID)
		{
			continue;
		}

		// double check object exists before copying data
		if (ObjectDeleted(TrackedObjects[index].object))
		{
			packet.data.objectData.object.State = EMPTY_OBJECT;
		}
		else
		{
			copyObjectToPacket(GetObject(TrackedObjects[index].object), &packet);
		}

		packet.data.objectData.trackedID = index;
		packet.data.objectData.ownerClientID = TrackedObjects[index].ownerID;
		WritePacketToClient(clientID, packet);
	}

	return;
}

void sendAllServerConVars(int clientID)
{
	if (Networking.connectMode != SERVER)
	{
		return;
	}

	NetworkPacket Packet = {0};
	Packet.type = PACKET_CONSOLE_VARIABLE;
	Packet.tickSent = TickNumber();

	ConsoleVariable *list = DebugSettings.variableList.variables;

	for (int i = 0; i < MAX_CONSOLE_VARIABLES; i++)
	{
		if (list[i].name[0] != '\0' && (list[i].flags & CONFLAG_SERVER_SIDE) != 0)
		{
			strcpy(Packet.data.convar.name, list[i].name);
			ConVarValueToString(&list[i], Packet.data.convar.value);

			WritePacketToClient(clientID, Packet);
		}
	}
	
	return;
}

bool receiveClientData(int index, World *GameWorld)
{
	NetworkPacket received = {0};
	NetworkKey key = Networking.Clients[index].key;

	int bytes = ReadPacketFromClient(index, &received);

	int packetsRead = 0;	// don't let a client throttle the server by sending too many packets at once

	while (bytes == sizeof(NetworkPacket))
	{
		decryptPacket(&received, key);

		switch (received.type)
		{
		case PACKET_CLIENT_DISCONNECTED:
			{
				removeClient(index, received.data.disconnect.reason);

				return false;
			} break;

		case PACKET_GAME_EVENT_CONTD:
		case PACKET_GAME_EVENT:
			{
				GameEvent decoded = {0};
				LargePacketBuffer *eventBuffer = &Networking.streamedData[index];
				if (!DecodeLargeData(&received, eventBuffer, PACKET_GAME_EVENT, &decoded, sizeof(GameEvent)))
				{
					break;
				}

				int permission = eventNetworkingPermission(decoded.EventID);

				if (decoded.clientID != index || permission == LOCAL_CLIENT_ID)
				{
					break;
				}

				RestoreEventObjectReferences(&decoded);

				triggerGameEvent(&decoded, GameWorld);
			} break;

		case PACKET_OBJECT_REQUEST_ADD:
			{
				RespondToTrackObjectRequest(&received, index, GameWorld);
			} break;

		case PACKET_OBJECT_REQUEST_DELETE:
			{
				RespondToDeleteObjectRequest(&received, index, GameWorld);
			} break;

		case PACKET_OBJECT_UPDATE:
			{
				updateTrackedObject(&received, GameWorld);
			} break;

		case PACKET_DISPLAY_UPDATE:
			{
				updateTrackedDisplay(&received, GameWorld);
			} break;

		case PACKET_HEALTH_UPDATE:
			{
				updateTrackedObjectHealth(&received, GameWorld);
			} break;

		case PACKET_CLIENT_NAME:
			{
				if (index == received.data.clientInfo.clientID)
				{
					SetUsername(received.data.clientInfo.clientUsername, index);
				}
				else
				{
					// client tried to change another client's username
					removeClient(index, "Invalid Packet");
					return false;
				}
			} break;	

		case PACKET_CLIENT_CAMPOS:
			{
				ClientSlot *slot = &Networking.Clients[index];
				slot->prevCamPos.x = slot->CamPos.x;
				slot->prevCamPos.y = slot->CamPos.y;
				slot->CamPos.x = received.data.campos.x;
				slot->CamPos.y = received.data.campos.y;
			} break;

		default:
			removeClient(index, "Invalid Packet");
			return false;
		}

		packetsRead++;
		if (packetsRead >= MAX_PACKETS_READ)
		{
			return true;
		}

		bytes = ReadPacketFromClient(index, &received);
	}

	if (bytes < 0)
	{
		removeClient(index, "Connection timed out");

		return false;
	}

	return true;
}


bool receiveServerData(World *GameWorld)
{
	NetworkPacket received = {0};
	NetworkKey key = Networking.Clients[SERVER_CLIENT_SLOT].key;

	int bytes = ReadPacketFromClient(SERVER_CLIENT_SLOT, &received);

	int packetsRead = 0;

	while (bytes == sizeof(NetworkPacket)) 
	{
		if (received.type != PACKET_SERVER_SETUP)
		{
			decryptPacket(&received, key);
		}

		switch (received.type)
		{
		case PACKET_SERVER_SETUP:
			{
				if (!processSetupPacket(&received, GameWorld))
				{
					return false;
				}
			} break;

		case PACKET_CLIENT_WELCOME:
			{
				if (!processWelcomePacket(&received, GameWorld))
				{
					return false;
				}
			} break;
	
		case PACKET_CLIENT_JOINED:
			{
				SetUsernameLocally(received.data.clientInfo.clientID, received.data.clientInfo.clientUsername);
				NewClientJoinedServer(received.data.clientInfo.clientID);
			} break;

		case PACKET_CLIENT_DISCONNECTED:
			{
				if (received.data.disconnect.clientID == Networking.clientID)
				{
					DisconnectWithMessage(received.data.disconnect.reason);
					return false;
				}
				else
				{
					removeClient(received.data.disconnect.clientID, received.data.disconnect.reason);
				}
			} break;

		case PACKET_CLIENT_NAME:
			{
				SetUsernameLocally(received.data.clientInfo.clientID, received.data.clientInfo.clientUsername);
			} break;

		case PACKET_OBJECT_RESPONSE_ADD:
			{
				processTrackedObjectResponse(&received);
			} break;

		case PACKET_OBJECT_ADDED:
			{
				processTrackedObjectAdded(&received, GameWorld);
			} break;

		case PACKET_OBJECT_UPDATE:
			{
				updateTrackedObject(&received, GameWorld);
			} break;

		case PACKET_DISPLAY_UPDATE:
			{
				updateTrackedDisplay(&received, GameWorld);
			} break;

		case PACKET_HEALTH_UPDATE:
			{
				updateTrackedObjectHealth(&received, GameWorld);
			} break;

		case PACKET_OBJECT_OUT_OF_RANGE:
			{	
				int trackedID = received.data.objectData.trackedID;
				int claimedOwnerID = received.data.objectData.ownerClientID;

				if (claimedOwnerID == Networking.clientID)
				{
					break;
				}
				
				TrackedObject *tracked = getTrackedObject(trackedID, claimedOwnerID, GameWorld);

				if (tracked != NULL && !tracked->clientDeleted)
				{
					MarkObjectReferenceForDeletion(tracked->object);
					tracked->clientDeleted = true;
				}
			} break;

		case PACKET_OBJECT_DELETED:
			{
				int deletedID = received.data.deletion.deletedID;

				processTrackedObjectDeleted(deletedID);
			} break;

		case PACKET_OBJECT_IN_RANGE:
		case PACKET_OBJECT_REJECT_DELETE:
			{
				int deletedID = received.data.objectData.trackedID;

				if (!inRange(deletedID, 0, MAX_TRACKED_OBJECTS - 1))
				{
					break;
				}

				int index = Networking.TrackedIDs[deletedID];

				if (index >= 0)
				{
					Networking.TrackedObjects[index].clientDeleted = false;

					updateTrackedObject(&received, GameWorld);
				}
			} break;

		case PACKET_GAME_EVENT_CONTD:
		case PACKET_GAME_EVENT:
			{
				GameEvent decoded = {0};
				LargePacketBuffer *eventBuffer = Networking.streamedData;
				if (!DecodeLargeData(&received, eventBuffer, PACKET_GAME_EVENT, &decoded, sizeof(GameEvent)))
				{
					break;
				}

				int permission = eventNetworkingPermission(decoded.EventID);

				if (permission == LOCAL_CLIENT_ID)
				{
					break;
				}

				// If the server has sent an event with your own ID, then this is a response to an earlier request to trigger this event;
				// the request should not be sent again so in order to ensure it is not sent a second time to the server its ID is changed 
				// to SERVER_CLIENT_ID to pretend it actually belongs to the server (technically it does)
				if (decoded.clientID == Networking.clientID)	
				{
					decoded.clientID = SERVER_CLIENT_ID;
				}

				RestoreEventObjectReferences(&decoded);

				triggerGameEvent(&decoded, GameWorld);
			} break;

		case PACKET_CONSOLE_VARIABLE:
			{
				NetworkVariable *inputVar = &received.data.convar;
				ConsoleVariable *found = GetConsoleVariable(inputVar->name);
				if (found == NULL || (found->flags & CONFLAG_SERVER_SIDE) == 0)
				{
					break;
				}
				found->flags &= ~CONFLAG_SERVER_SIDE;
				SetConsoleVariable(found, inputVar->value);
				found->flags |= CONFLAG_SERVER_SIDE;
			} break;

		case PACKET_CONSOLE_COMMAND:
			{
				NetworkCommand *inputCommand = &received.data.command;
				ConsoleCommand *found = getConsoleCommand(inputCommand->command);

				if (found == NULL ||  (found->flags & CONFLAG_SERVER_SIDE) == 0)
				{
					break;
				}

				LemonFile fakeInput;
				convertTextToFile(&fakeInput, inputCommand->arguments);
				found->function(&fakeInput, GameWorld);
			} break;

		case PACKET_GAME_FLAG:
			{
				if (GetGameFlag(received.data.flag.name) < 0)
				{
					AddGameFlag(received.data.flag.name, received.data.flag.value);
				}
				else
				{
					SetGameFlag(received.data.flag.name, received.data.flag.value);
				}
			} break;

		default:
			DisconnectWithMessage("Invalid Packet from Server");
			return false;
		}

		packetsRead++;
		if (packetsRead >= MAX_PACKETS_READ)
		{
			return true;
		}

		bytes = ReadPacketFromClient(SERVER_CLIENT_SLOT, &received);
	} 

	if (bytes < 0)
	{
		DisconnectWithMessage("Connection dropped");

		return false;
	}

	return true;
}


void updateServerConVar(ConsoleVariable *input)
{
	if (Networking.connectMode != SERVER || input == NULL)
	{
		return;
	}

	if ((input->flags & CONFLAG_SERVER_SIDE) == 0) 
	{
		return;
	}

	NetworkPacket Packet = {0};
	Packet.type = PACKET_CONSOLE_VARIABLE;
	Packet.tickSent = TickNumber();

	strcpy(Packet.data.convar.name, input->name);
	ConVarValueToString(input, Packet.data.convar.value);

	SendPacketToAllClients(Packet);

	return;
}

void sendServerCommand(ConsoleCommand *input, const LemonFile consoleInput)
{
	if (Networking.connectMode != SERVER || input == NULL)
	{
		return;
	}

	// Server-Side commands can be run by the server but clients must be told by the server to run them
	if ((input->flags & CONFLAG_SERVER_SIDE) == 0) 
	{
		return;
	}

	NetworkPacket Packet = {0};
	Packet.type = PACKET_CONSOLE_COMMAND;
	Packet.tickSent = TickNumber();

	CopyString(Packet.data.command.command, input->name, CONSOLE_COMMAND_LEN);
	CopyString(Packet.data.command.arguments, consoleInput.loaded + consoleInput.index, TYPED_INPUT_MAX_LEN);

	SendPacketToAllClients(Packet);

	return;
}

void updateServerFlag(GameFlag *input)
{
	if (Networking.connectMode != SERVER)
	{
		return;
	}

	NetworkPacket Packet = {0};
	Packet.type = PACKET_GAME_FLAG;
	Packet.tickSent = TickNumber();

	strcpy(Packet.data.flag.name, input->name);
	Packet.data.flag.value = input->value;

	SendPacketToAllClients(Packet);

	return;
}


void sendCameraPositionToServer(World *GameWorld)
{
	if (Networking.clientID == NO_CLIENT_ID)
	{
		return;
	}

	NetworkPacket cameraPos = {0};
	cameraPos.tickSent = TickNumber();
	cameraPos.type = PACKET_CLIENT_CAMPOS;
	cameraPos.data.campos.x = GameWorld->MainCamera.CameraX;
	cameraPos.data.campos.y = GameWorld->MainCamera.CameraY;
	WritePacketToClient(SERVER_CLIENT_SLOT, cameraPos);

	return;
}


int TrackObjectOverNetwork(Object *input, World *GameWorld)
{
	if (Networking.connectMode == OFFLINE)
	{
		return ACTION_DISABLED;
	}

	int index = addNewTrackedObject(input, Networking.clientID, GameWorld);

	if (index < 0)
	{
		return LEMON_ERROR;
	}

	NetworkPacket buffer = {0};

	buffer.tickSent = TickNumber();
	copyObjectToPacket(input, &buffer);
	buffer.data.objectData.ownerClientID = Networking.clientID;
	buffer.data.objectData.trackedID = index;

	if (Networking.connectMode == SERVER)
	{
		buffer.type = PACKET_OBJECT_ADDED;

		SendPacketToAllClients(buffer);
	}
	else if (Networking.connectMode == CLIENT)
	{
		buffer.type = PACKET_OBJECT_REQUEST_ADD;
		
		WritePacketToClient(SERVER_CLIENT_SLOT, buffer);
	}
	
	return LEMON_SUCCESS;
}



int addNewTrackedObject(Object *input, int owner, World *GameWorld)
{
	if (Networking.clientID == NO_CLIENT_ID || input == NULL)
	{
		return -1;
	}

	TrackedObject *TrackedObjects = Networking.TrackedObjects;

	int index = 0;
	while (TrackedObjects[index].ownerID != NO_CLIENT_ID && index < MAX_TRACKED_OBJECTS)
	{
		if (ObjectMatchesReference(TrackedObjects[index].object, input))
		{
			// Object is already being tracked
			return -1;
		}

		index++;
	}
		
	if (index >= MAX_TRACKED_OBJECTS)
	{
		return -1;
	}
	
	TrackedObjects[index].ownerID = owner;
	TrackedObjects[index].clientDeleted = false;

	if (Networking.clientID == SERVER_CLIENT_ID)
	{
		TrackedObjects[index].trackedID = index;
		Networking.TrackedIDs[index] = index;
		addObjectNetworking(input, index, GameWorld);
	}
	else
	{
		TrackedObjects[index].trackedID = -1;
	}

	SetObjectReference(&TrackedObjects[index].object, input);
	TrackedObjects[index].OriginWorld = GameWorld;

	Networking.TrackedObjectCount++;

	return index;
}

TrackedObject* getTrackedObject(int trackedID, int claimedOwnerID, World *GameWorld)
{
	if (claimedOwnerID == NO_CLIENT_ID || trackedID < 0 || trackedID >= MAX_TRACKED_OBJECTS)
	{
		return NULL;
	}

	int index;

	if (Networking.connectMode == SERVER)
	{
		index = trackedID;
	}
	else
	{
		index = Networking.TrackedIDs[trackedID];
		if (index < 0)
		{
			return NULL;
		}
	}

	TrackedObject *TrackedObjects = Networking.TrackedObjects;

	if (claimedOwnerID != TrackedObjects[index].ownerID)
	{
		return NULL;
	}


	// check if object has been deleted
	if (ObjectDeleted(TrackedObjects[index].object))
	{
		ClearObjectReference(&TrackedObjects[index].object);
	}

	if (TrackedObjects[index].OriginWorld != GameWorld)
	{
		return NULL;
	}

	return &TrackedObjects[index];
}

void ClearTrackedObject(int index)
{
	TrackedObject *TrackedList = Networking.TrackedObjects;
	if (TrackedList[index].ownerID == NO_CLIENT_ID)
	{
		return;
	}

	TrackedList[index].ownerID = NO_CLIENT_ID;

	MarkObjectReferenceForDeletion(TrackedList[index].object);
	ClearObjectReference(&TrackedList[index].object);
	TrackedList[index].OriginWorld = NULL;

	int trackedID = TrackedList[index].trackedID;
	if (Networking.connectMode == CLIENT && trackedID >= 0)
	{
		Networking.TrackedIDs[trackedID] = -1;
	}

	Networking.TrackedObjectCount--;

	return;
}

int RespondToTrackObjectRequest(NetworkPacket *packet, int clientIndex, World *GameWorld)
{
	if (Networking.connectMode != SERVER || packet == NULL)
	{
		return ACTION_DISABLED;
	}

	// for now, always accept if there is capacity

	// attempt to add newly tracked object
	NetworkObjectData *sentObject = &packet->data.objectData.object;
	Object *newObject = NULL;

	if (sentObject->State != EMPTY_OBJECT)
	{
		newObject = AddNamedObject(GameWorld, sentObject->name, sentObject->ObjectID, 0, 0);
		copyPacketToObject(newObject, packet);
	}

	int trackedID = addNewTrackedObject(newObject, clientIndex, GameWorld);

	// // send response
	NetworkPacket responsePacket = {0};
	responsePacket.type = PACKET_OBJECT_RESPONSE_ADD;
	responsePacket.tickSent = TickNumber();
	responsePacket.data.response.clientTrackedID = packet->data.objectData.trackedID;
	responsePacket.data.response.serverTrackedID = trackedID;	// if trackedID is < 0 it's a rejection, otherwise it's an acceptance

	WritePacketToClient(clientIndex, responsePacket);

	// if trackedID is positive, the object was added successfully and all clients except requesting one should have it added
	if (trackedID < 0)	
	{
		return LEMON_ERROR;
	}

	responsePacket.type = PACKET_OBJECT_ADDED;
	responsePacket.data.objectData.trackedID = trackedID;
	responsePacket.data.objectData.ownerClientID = clientIndex;
	copyObjectToPacket(newObject, &responsePacket);

	SendPacketToAllClientsExcept(responsePacket, clientIndex);

	return LEMON_SUCCESS;
}

void processTrackedObjectResponse(NetworkPacket *packet)
{
	if (packet == NULL)
	{
		return;
	}

	int clientTrackedID = packet->data.response.clientTrackedID;
	int serverTrackedID = packet->data.response.serverTrackedID;

	if (clientTrackedID < 0 || clientTrackedID >= MAX_TRACKED_OBJECTS || serverTrackedID >= MAX_TRACKED_OBJECTS)
	{
		return;
	}

	TrackedObject *TrackedObject = &Networking.TrackedObjects[clientTrackedID];

	if (TrackedObject->ownerID == NO_CLIENT_ID)
	{
		return;
	}

	if (serverTrackedID < 0)
	{
		// rejection

		ClearTrackedObject(clientTrackedID);
	}
	else
	{
		// acceptance

		World *objectWorld = TrackedObject->OriginWorld;

		TrackedObject->trackedID = serverTrackedID;
		Networking.TrackedIDs[serverTrackedID] = clientTrackedID;

		// if object has since been deleted or replaced, set to NULL so that the next update can re-create this object

		if (ObjectDeleted(TrackedObject->object))
		{
			ClearObjectReference(&TrackedObject->object);
		}
		else
		{
			addObjectNetworking(GetObject(TrackedObject->object), serverTrackedID, objectWorld);
		}
	}
}

void processTrackedObjectAdded(NetworkPacket *packet, World *GameWorld)
{
	if (packet == NULL || Networking.connectMode != CLIENT)
	{
		return;
	}

	NetworkObjectData *addedObject = &packet->data.objectData.object;
	int serverTrackedID = packet->data.objectData.trackedID;
	int owner = packet->data.objectData.ownerClientID;

	Object *newObject = AddNamedObject(GameWorld, addedObject->name, addedObject->ObjectID, 0, 0);

	if (newObject == NULL || serverTrackedID < 0 || serverTrackedID >= MAX_TRACKED_OBJECTS)
	{
		return;
	}

	copyPacketToObject(newObject, packet);

	int index = addNewTrackedObject(newObject, owner, GameWorld);

	if (index < 0)
	{
		MarkObjectForDeletion(newObject);
		return;
	}

	Networking.TrackedObjects[index].trackedID = serverTrackedID;
	Networking.TrackedIDs[serverTrackedID] = index;

	return;
}


void RemoveTrackedObject(int deletedID)
{
	if (deletedID < 0 || deletedID >= MAX_TRACKED_OBJECTS || !IsOnline())
	{
		return;
	}

	TrackedObject *TrackedObjects = Networking.TrackedObjects;

	if (Networking.connectMode == CLIENT)
	{
		if (Networking.TrackedIDs[deletedID] < 0)
		{
			// no server-assigned object in this slot
			return;
		}

		// dont repeat yourself if already set as deleted
		int index = Networking.TrackedIDs[deletedID];
		if (TrackedObjects[index].clientDeleted)
		{
			return;
		}

		// send deletion request
		NetworkPacket packet;
		packet.type = PACKET_OBJECT_REQUEST_DELETE;
		packet.tickSent = TickNumber();
		packet.data.objectData.trackedID = deletedID;
		packet.data.objectData.ownerClientID = Networking.clientID;
		WritePacketToClient(SERVER_CLIENT_SLOT, packet);

		TrackedObjects[index].clientDeleted = true;
		ClearObjectReference(&TrackedObjects[index].object);

		return;
	}

	ClearTrackedObject(deletedID);

	NetworkPacket packet;
	packet.type = PACKET_OBJECT_DELETED;
	packet.tickSent = TickNumber();
	packet.data.deletion.deletedID = deletedID;

	SendPacketToAllClients(packet);

	return;
}

int RespondToDeleteObjectRequest(NetworkPacket *packet, int clientIndex, World *GameWorld)
{
	if (Networking.connectMode != SERVER)
	{
		return ACTION_DISABLED;
	}

	// for now, always accept
	TrackedObject *trackedList = Networking.TrackedObjects;
	int trackedID = packet->data.objectData.trackedID;

	if (trackedID < 0 || trackedID >= MAX_TRACKED_OBJECTS || trackedList[trackedID].ownerID == NO_CLIENT_ID)
	{
		return INVALID_DATA;
	}

	// reject if object doesn't belong to client (in future it should evaluate somehow whether the client is correct before deciding)
	// however, accept if belongs to server

	int objectOwner = trackedList[trackedID].ownerID;
	if (objectOwner != clientIndex && objectOwner != SERVER_CLIENT_ID)
	{
		NetworkPacket reponsePacket = {0};
		reponsePacket.type = PACKET_OBJECT_REJECT_DELETE;
		reponsePacket.tickSent = TickNumber();
		reponsePacket.data.objectData.ownerClientID = objectOwner;
		reponsePacket.data.objectData.trackedID = trackedID;
		copyObjectToPacket(GetObject(trackedList[trackedID].object), &reponsePacket);

		WritePacketToClient(clientIndex, reponsePacket);
	}
	else
	{
		RemoveTrackedObject(trackedID);
	}
	
	return LEMON_SUCCESS;
}

void processTrackedObjectDeleted(int deletedID)
{
	if (deletedID < 0 || deletedID >= MAX_TRACKED_OBJECTS || Networking.connectMode != CLIENT)
	{
		return;
	}

	int index = Networking.TrackedIDs[deletedID];

	if (index < 0)
	{
		return;
	}

	ClearTrackedObject(index);

	return;
}

void updateTrackedObject(NetworkPacket *packet, World *GameWorld)
{
	if (packet == NULL)
	{
		return;
	}

	int trackedID = packet->data.objectData.trackedID;
	int claimedOwnerID = packet->data.objectData.ownerClientID;

	TrackedObject *tracked = getTrackedObject(trackedID, claimedOwnerID, GameWorld);

	if (tracked == NULL || tracked->clientDeleted)
	{
		return;
	}

	if (ObjectDeleted(tracked->object))
	{
		if (Networking.connectMode == SERVER)
		{
			return;
		}

		NetworkObjectData *packetObject = &packet->data.objectData.object;
		Object *newObject = AddNamedObject(GameWorld, packetObject->name, packetObject->ObjectID, 0, 0);

		if (newObject == NULL)
		{
			return;
		}

		SetObjectReference(&tracked->object, newObject);
		addObjectNetworking(newObject, trackedID, GameWorld);
	}

	copyPacketToObject(GetObject(tracked->object), packet);

	return;
}

void updateTrackedDisplay(NetworkPacket *packet, World *GameWorld)
{
	int trackedID = packet->data.displayUpdate.trackedID;
	int claimedOwnerID = packet->data.displayUpdate.ownerClientID;
	
	TrackedObject *tracked = getTrackedObject(trackedID, claimedOwnerID, GameWorld);

	if (tracked == NULL || tracked->clientDeleted || ObjectDeleted(tracked->object))
	{
		return;
	}

	copyPacketToDisplay(GetObject(tracked->object), packet);

	return;
}

void updateTrackedObjectHealth(NetworkPacket *packet, World *GameWorld)
{
	int trackedID = packet->data.healthData.trackedID;
	int claimedOwnerID = packet->data.healthData.ownerClientID;
	
	TrackedObject *tracked = getTrackedObject(trackedID, claimedOwnerID, GameWorld);

	if (tracked == NULL)
	{
		return;
	}

	Object *obj = GetObject(tracked->object);

	ObjectHealth *health = getObjectHealth(obj, GameWorld);

	if (health == NULL)
	{
		return;
	}

	//memcpy(health, &packet->data.componentData.data.ObjectHealth, sizeof(ObjectHealth));

	health->health = packet->data.healthData.ObjectHealth;

	return;
}

void sendTrackedObjectPacketsToServer(World *GameWorld)
{
	if (Networking.clientID == NO_CLIENT_ID)	
	{
		// if client hasn't received its clientID yet, it should not send packets
		return;
	}

	TrackedObject *List = Networking.TrackedObjects;
	int count = Networking.TrackedObjectCount;

	Sint16 *indexes = Networking.TrackedIDs;
	int index;

	for (int i = 0; i < MAX_TRACKED_OBJECTS && count > 0; i++)
	{
		index = (int)indexes[i];
		if (index < 0)
		{
			continue;
		}

		count--;

		if (!List[index].clientDeleted && List[index].ownerID == Networking.clientID)
		{
			sendTrackedObjectPacket(index, SERVER_CLIENT_SLOT);
		}
	}
	

	return;
}


void sendTrackedObjectPacketsToClient(int recipientID, World *GameWorld)
{
	if (recipientID < 0)
	{
		return;
	}

	NET_StreamSocket *socket = Networking.Clients[recipientID].socket;

	if (socket == NULL)
	{
		return;
	}
	
	TrackedObject *List = Networking.TrackedObjects;
	int count = Networking.TrackedObjectCount;


	for (int i = 0; i < MAX_TRACKED_OBJECTS && count > 0; i++)
	{
		if (List[i].ownerID == NO_CLIENT_ID)
		{
			continue;
		}

		count--;
		
		if (List[i].ownerID != recipientID && !ClientOutOfRange(recipientID, &List[i]))
		{
			sendTrackedObjectPacket(i, recipientID);
		}
	}

	return;
}

bool ClientOutOfRange(int clientID, TrackedObject *Tracked)
{
	if (clientID < 0)
	{
		return false;
	}

	Object *object = GetObject(Tracked->object);
	Position2D CamPos = Networking.Clients[clientID].CamPos;
	Position2D prevCamPos = Networking.Clients[clientID].prevCamPos;
	float distanceNow = DistanceToPoint(object, CamPos.x, CamPos.y);
	float distanceLastTick = DistanceBetweenPoints(Tracked->prevXPos, Tracked->prevYPos, prevCamPos.x, prevCamPos.y);

	// if within view distance and has been since last tick, then just return false
	if (distanceLastTick <= CLIENT_VIEW_DISTANCE && distanceNow <= CLIENT_VIEW_DISTANCE)
	{
		return false;
	}

	if (distanceNow > CLIENT_VIEW_DISTANCE)
	{
		// if beyond view distance, and last tick it wasn't, then tell client to hide this object from view
		if (distanceLastTick <= CLIENT_VIEW_DISTANCE)	
		{
			NetworkPacket packet = {0};
			packet.type = PACKET_OBJECT_OUT_OF_RANGE;
			packet.data.objectData.trackedID = Tracked->trackedID;
			packet.data.objectData.ownerClientID = Tracked->ownerID;
			WritePacketToClient(clientID, packet);
		}	
	}
	else
	{
		// if object is in view distance but wasn't last tick, then tell client to re-instate the object
		NetworkPacket packet = {0};
		packet.tickSent = TickNumber();

		packet.type = PACKET_OBJECT_IN_RANGE;
		packet.data.objectData.trackedID = Tracked->trackedID;
		packet.data.objectData.ownerClientID = Tracked->ownerID;
		copyObjectToPacket(object, &packet);
		WritePacketToClient(clientID, packet);

		// return true here to skip sending packet(s) with object info already being sent here (saves one packet)
	}

	return true;
}

void sendTrackedObjectPacket(int index, int clientID)
{
	TrackedObject *Tracked = &Networking.TrackedObjects[index];
	World *objectWorld = Tracked->OriginWorld;

	if (ObjectDeleted(Tracked->object))
	{
		RemoveTrackedObject(Tracked->trackedID);
		return;
	}

	NetworkPacket packet = {0};
	packet.tickSent = TickNumber();
	

	int broadcastTick = (index % TRACKED_OBJECT_RATE);
	int currentTiming = Networking.NetworkTick % TRACKED_OBJECT_RATE;	// reduce bandwidth by sending display updates every other network update

	Object *object = GetObject(Tracked->object);


	if (object->State != STATIC_STATE)
	{
		packet.type = PACKET_OBJECT_UPDATE;
		copyObjectToPacket(object, &packet);
		packet.data.objectData.trackedID = Tracked->trackedID;
		packet.data.objectData.ownerClientID = Tracked->ownerID;
		WritePacketToClient(clientID, packet);

		if (currentTiming == broadcastTick)
		{
			packet.type = PACKET_DISPLAY_UPDATE;
			copyDisplayToPacket(object, &packet);
			packet.data.displayUpdate.trackedID = Tracked->trackedID;
			packet.data.displayUpdate.ownerClientID = Tracked->ownerID;
			WritePacketToClient(clientID, packet);
		}
	}

	ObjectHealth *health = getObjectHealth(object, objectWorld);

	if (health != NULL)
	{
		packet.type = PACKET_HEALTH_UPDATE;
		packet.data.healthData.ObjectHealth = health->health;
		packet.data.healthData.trackedID = Tracked->trackedID;
		packet.data.healthData.ownerClientID = Tracked->ownerID;
		WritePacketToClient(clientID, packet);
	}
	
	return;
}


void copyObjectToPacket(Object *input, NetworkPacket *packet)
{
	if (input == NULL || packet == NULL)
	{
		return;
	}

	NetworkObjectData *packetObject = &packet->data.objectData.object;

	packetObject->ObjectID = input->ObjectID;
	strcpy(packetObject->name, input->name);
	packetObject->State = input->State;
	packetObject->Action = input->Action;
	packetObject->ParentLink = input->ParentLink;
	packetObject->reserved = input->reserved;
	packetObject->arg1 = input->arg1;
	packetObject->arg2 = input->arg2;
	packetObject->arg3 = input->arg3;
	packetObject->arg4 = input->arg4;

	PhysicsBox *packetBox = &packet->data.objectData.box;

	memcpy(packetBox, &input->ObjectBox, sizeof(PhysicsBox));

	return;
}

void copyDisplayToPacket(Object *input, NetworkPacket *packet)
{
	if (input == NULL || packet == NULL)
	{
		return;
	}

	DisplayData *packetDisplay = &packet->data.displayUpdate.display;
	DisplayData *display = &input->ObjectDisplay;

	memcpy(packetDisplay, display, sizeof(DisplayData));

	// clear pointers
	packetDisplay->spriteBuffer = NULL;
	packetDisplay->frameBuffer = NULL;
	packetDisplay->animationBuffer = NULL;
	packetDisplay->spriteSet = NULL;

	return;
}

void copyPacketToObject(Object *input, NetworkPacket *packet)
{
	if (input == NULL || packet == NULL)
	{
		return;
	}

	NetworkObjectData *packetObject = &packet->data.objectData.object;

	if (packetObject->State == EMPTY_OBJECT)
	{
		return;
	}

	input->ObjectID = packetObject->ObjectID;
	strcpy(input->name, packetObject->name);
	input->State = packetObject->State;
	input->Action = packetObject->Action;
	input->ParentLink = packetObject->ParentLink;
	input->reserved = packetObject->reserved;
	
	input->arg1 = packetObject->arg1;
	input->arg2 = packetObject->arg2;
	input->arg3 = packetObject->arg3;
	input->arg4 = packetObject->arg4;

	PhysicsBox *packetBox = &packet->data.objectData.box;
	
	memcpy(&input->ObjectBox, packetBox, sizeof(PhysicsBox));

	if (EngineSettings.Interp)
	{
		input->ObjectBox.prevXPos = input->ObjectBox.xPos;
		input->ObjectBox.prevYPos = input->ObjectBox.yPos;
	}

	return;
}

void copyPacketToDisplay(Object *input, NetworkPacket *packet)
{
	if (input == NULL || packet == NULL)
	{
		return;
	}

	DisplayData *packetDisplay = &packet->data.displayUpdate.display;
	DisplayData *display = &input->ObjectDisplay;

	SpriteSet *prevSource = display->spriteSet;
	memcpy(display, packetDisplay, sizeof(DisplayData));
	display->spriteSet = prevSource;
	display->spriteBuffer = NULL;
	display->frameBuffer = NULL;
	display->animationBuffer = NULL;

	UpdateObjectDisplay(input, 0.0, NULL);

	if (display->currentSprite < 0)
	{
		display->spriteBuffer = EngineSettings.DefaultTexture;
	}

	return;
}

void sendPlayerPacket(World *GameWorld)
{
	if (Networking.connectMode != CLIENT || GameWorld == NULL)
	{
		return;
	}
	
	NetworkPacket packet = {0};
	packet.type = PACKET_PLAYER_UPDATE;
	packet.tickSent = TickNumber();
	packet.data.playerData = GameWorld->Player;
	ClearObjectReference(&packet.data.playerData.PlayerRef);

	WritePacketToClient(SERVER_CLIENT_SLOT, packet);

	return;
}

void sendGameEventPackets(int client)
{
	if (Networking.clientID == NO_CLIENT_ID)	
	{
		// if client hasn't received its clientID yet, it should not send packets
		return;
	}

	GameEvent *events = Networking.NetworkEvents.Events;

	if (events[0].EventID == NO_EVENT)
	{
		return;
	}

	for (int i = 0; i < MAX_QUEUED_GAME_EVENTS; i++)  
	{
		if (events[i].EventID == NO_EVENT)
		{
			break;
		}

		TransmitLargeData(client, &events[i], sizeof(GameEvent), PACKET_GAME_EVENT, PACKET_GAME_EVENT_CONTD);
	}

	return;
}

void saveEventForNetworkTransmission(const GameEvent *input, World *GameWorld)
{
	if (Networking.clientID != SERVER_CLIENT_ID && input->clientID != Networking.clientID)	// if we are not the server, don't send events you don't own
	{
		return;
	}

	if (input->clientID == LOCAL_CLIENT_ID)	 // don't send if it is a local event
	{
		return;
	}

	GameEvent *eventPtr = getEventSlot(&Networking.NetworkEvents);

	// copy the data over to be sent in the next network transmission
	memcpy(eventPtr, input, sizeof(GameEvent));

	GameEventArg *args = eventPtr->args;
	
	for (int i = 0; i < EVENT_VAR_COUNT; i++)	// if this event contains an object reference, dont send this event
	{
		if (args[i].type == ARG_OBJECT)
		{
			int trackedID = getObjectTrackedID(GetObject(args[i].data.object), GameWorld);
			if (trackedID < 0)
			{
				eventPtr->EventID = NO_EVENT;
				return;
			}
			else
			{
				ClearObjectReference(&args[i].data.object);
				args[i].data.iNumber = trackedID;
			}
		}
	}

	return;
}

void RestoreEventObjectReferences(GameEvent *input)
{
	TrackedObject *list = Networking.TrackedObjects;
	GameEventArg *args = input->args;
	for (int i = 0; i < EVENT_VAR_COUNT; i++)
	{
		if (args[i].type == ARG_OBJECT)
		{
			int trackedID = args[i].data.iNumber;

			if (Networking.connectMode == CLIENT && trackedID >= 0 && trackedID < MAX_TRACKED_OBJECTS)
			{
				trackedID = Networking.TrackedIDs[trackedID];
			}

			if (trackedID < 0 || trackedID >= MAX_TRACKED_OBJECTS)
			{
				input->EventID = NO_EVENT;
				return;
			}

			SetObjectReference(&args[i].data.object, GetObject(list[trackedID].object));
		}
	}

	return;
}

void sendCommandToClients(const char command[], World *GameWorld)
{
	if (Networking.connectMode != SERVER)
	{
		return;
	}

	GameEvent event = {0};
	event.EventID = EVENT_CONSOLE_COMMAND;
	event.clientID = SERVER_CLIENT_ID;

	addGameEventString(&event, "command", command);

	saveEventForNetworkTransmission(&event, GameWorld);

	return;
}

// NetworkKey operations: not terribly efficient, but they are only used once per connection so they shouldn't affect much
NetworkKey NetworkKeyAddConst(NetworkKey key, Uint64 addition)
{
	if (SDL_MAX_UINT64 - key.chunk[0] < addition)
	{
		key.chunk[1]++;
	}

	key.chunk[0] += addition;

	return key;
}

NetworkKey NetworkKeySubtractConst(NetworkKey key, Uint64 subtraction)
{
	if (key.chunk[0] < subtraction)
	{
		key.chunk[1]--;
	}

	key.chunk[0] -= subtraction;

	return key;
}

NetworkKey NetworkKeySubtract(NetworkKey key, NetworkKey subtraction)
{
	Uint64 carry = 0;
	for (int i = 0; i < NETWORK_KEY_SIZE; i++)
	{
		Uint64 value = subtraction.chunk[i] - carry;

		if (key.chunk[i] < value)
		{
			carry = 1;
		}
		else
		{
			carry = 0;
		}

		key.chunk[i] -= value;
	}

	return key;
}

NetworkKey NetworkKeyBitShiftRight(NetworkKey key, int shift)
{
	if (shift < 1 || shift > 63)
	{
		return key;
	}

	Uint64 carry = 0;

	for (int i = NETWORK_KEY_SIZE - 1; i >= 0; i--)
	{
		Uint64 carried = carry;
		carry = key.chunk[i] << (64 - shift);
		key.chunk[i] = key.chunk[i] >> shift;
		key.chunk[i] |= carried;
	}

	return key;
}

NetworkKey NetworkKeyBitShiftLeft(NetworkKey key, int shift)
{
	if (shift < 1 || shift > 63)
	{
		return key;
	}

	Uint64 carry = 0;

	for (int i = 0; i < NETWORK_KEY_SIZE; i++)
	{
		Uint64 carried = carry;
		carry = key.chunk[i] >> (64 - shift);
		key.chunk[i] = key.chunk[i] << shift;
		key.chunk[i] |= carried;
	}

	return key;
}

NetworkKey NetworkKeyMultiply(NetworkKey left, NetworkKey right)
{
	Uint64 result[NETWORK_KEY_SIZE * 2] = {0};

	const int size = NETWORK_KEY_SIZE * 2;

	Uint64 splitLeft[size];
	Uint64 splitRight[size];

	for (int i = 0; i < NETWORK_KEY_SIZE; i++)
	{
		splitLeft[i * 2] = left.chunk[i] & SDL_MAX_UINT32;
		splitLeft[(i * 2) + 1] = left.chunk[i] >> 32;

		splitRight[i * 2] = right.chunk[i] & SDL_MAX_UINT32;
		splitRight[(i * 2) + 1] = right.chunk[i] >> 32;
	}
	
	for (int l = 0; l < size; l++)
	{
		for (int r = 0; r < size; r++)
		{
			int pos1 = (l + r);

			if (pos1 >= size)
			{
				continue;
			}

			// calculate new values
			Uint64 temp = splitLeft[l] * splitRight[r];
			Uint64 lower = temp & SDL_MAX_UINT32;
			Uint64 higher = temp >> 32;

			// check for overflow
			bool overflow = (SDL_MAX_UINT32 - result[pos1] < lower);

			// add value to pos1
			result[pos1] += lower;
			result[pos1] &= SDL_MAX_UINT32;

			// if there was an overflow, propogate the carry
			if (overflow)
			{
				int next = pos1 + 1;

				// if the next chunk is 1 away from wrapping, carry it as well
				while (result[next] == SDL_MAX_UINT32 && next < size - 1)
				{
					result[next]++;
					next++;
				}	

				result[next]++;
			}

			// repeat for higher chunk
			int pos2 = (l + r + 1);

			if (pos2 >= size)
			{
				continue;
			}

			overflow = (SDL_MAX_UINT32 - result[pos2] < higher);

			result[pos2] += higher;
			result[pos2] &= SDL_MAX_UINT32;

			if (overflow)
			{
				int next = pos2 + 1;

				while (result[next] == SDL_MAX_UINT32 && next < size - 1)
				{
					result[next]++;
					next++;
				}	

				result[next]++;
			}	
		}
	}

	NetworkKey output;

	for (int i = 0; i < NETWORK_KEY_SIZE; i++)
	{
		output.chunk[i] = (result[(i * 2) + 1] << 32) | result[i * 2];
	}

	return output;
}

NetworkKey NetworkKeyModulo(NetworkKey key, NetworkKey mod)
{
	NetworkKey ans[2] = {0};
	NetworkKeyDivide(key, mod, ans);

	return ans[1];
}

bool NetworkKeySmallerThan(NetworkKey left, NetworkKey right)
{
	for (int i = NETWORK_KEY_SIZE - 1; i >= 0; i--)
	{
		if (left.chunk[i] < right.chunk[i])
		{
			return true;
		}
	}

	return false;
}

bool NetworkKeyIsZero(NetworkKey input)
{
	for (int i = 0; i < NETWORK_KEY_SIZE; i++)
	{
		if (input.chunk[i] != 0)
		{
			return false;
		}
	}

	return true;
}

void NetworkKeyDivide(NetworkKey a, NetworkKey b, NetworkKey results[2])
{
    if (NetworkKeyIsZero(a))
    {
        memset(results, 0, 2 * sizeof(NetworkKey)); 
    }
    else
    {
    	// (a / 2) / b, quo *= 2, rem *= 2
        NetworkKeyDivide(NetworkKeyBitShiftRight(a, 1), b, results);
        results[0] = NetworkKeyBitShiftLeft(results[0], 1);
        results[1] = NetworkKeyBitShiftLeft(results[1], 1);

        // if a is odd, rem += 1
        if ((a.chunk[0] & 1) != 0) 
        {
            results[1] = NetworkKeyAddConst(results[1], 1);
        }
        
        // if rem >= b, quo += 1, rem -= b
        if (!NetworkKeySmallerThan(results[1], b))
        {
            results[0] = NetworkKeyAddConst(results[0], 1);
            results[1] = NetworkKeySubtract(results[1], b);
        }
    }

    return;
}

// This function does not seed itself, use randInitTime() to generate random keys and use randInit(key) to generate a specific sequence (i.e: for encryption)
NetworkKey GetRandomNetworkKey(void)
{
	NetworkKey key;
	for (int i = 0; i < NETWORK_KEY_SIZE; i++)
	{
		key.chunk[i] = rand64();
	}

	return key;
}

// modularPower, isPrime, GeneratePrimeNumber and GeneratePrimitiveRoot were all created with the assistance of online resources such as GeeksForGeeks and StackOverflow
NetworkKey ModularPower(NetworkKey base, NetworkKey power, NetworkKey modulus)
{
    NetworkKey ans = {0};
    ans.chunk[0] = 1; 
    base = NetworkKeyModulo(base, modulus);  
    
    if (NetworkKeyIsZero(base)) 
    {
        return ans; 
    }

    NetworkKey intermediate;

    while (!NetworkKeyIsZero(power)) 
    {
        if ((power.chunk[0] & 1) != 0) 
        {
        	intermediate = NetworkKeyMultiply(NetworkKeyModulo(ans, modulus), NetworkKeyModulo(base, modulus));
           	ans = NetworkKeyModulo(intermediate, modulus);
        }

        power = NetworkKeyBitShiftRight(power, 1);
        intermediate = NetworkKeyModulo(base, modulus);

        base = NetworkKeyModulo(NetworkKeyMultiply(intermediate, intermediate), modulus);
    }

    return ans;
}

/*
bool isPrime(Uint64 input)
{
   	if (input <= 1)
    {
    	return false;
    }
    else if (input == 2 || input == 3)
    {
        return true;
    }
    else if (input % 2 == 0 || input % 3 == 0)
    {
        return false;
    }
    else 
    {
        for (int i = 5; i * i <= input; i += 6) 
        {
            if (input % i == 0 || input % (i + 2) == 0) 
            {
                return false;
            }
        }
    }

    return true;
}

Uint64 GeneratePrimeNumber(void)
{
	Uint64 rand = rand64();

	while (!isPrime(rand))
	{
		rand += 2;
	}

    return rand;
}

Uint64 gcd(Uint64 a, Uint64 b)
{
    // Find Minimum of a and b
    Uint64 result = ((a < b) ? a : b);
    while (result > 0) 
    {
        // Check if both a and b are divisible by result
        if (a % result == 0 && b % result == 0) 
        {
            break;
        }

        result--;
    }
    // return gcd of a nd b
    return result;
}

Uint64 GeneratePrimitiveRoot(Uint64 prime) 
{
	int size = 512;
	int index = 0;
	Uint64 *list = malloc(size * sizeof(Uint64));
	if (list == NULL)
	{
		return 0;
	}

    for (int i = 10000; i < prime; i++)
    {
    	if (gcd(i, prime) == 1)
        {
        	if (index >= size)
        	{
        		Uint64 *newlist = realloc(list, size * 2 * sizeof(Uint64));
        		if (newlist == NULL)
        		{
        			free(list);
        			return 0;
        		}

        		list = newlist;
        	}

            list[index] = i;
            index++; 
        }
    }
        
    int rand = rand64() % index;
    Uint64 result = list[rand];
    free(list);

    return result;
}
*/



/*
------------------------------------------------------------------------------
isaac64.c: My random number generator for 64-bit machines.
By Bob Jenkins, 1996.  Public Domain.
------------------------------------------------------------------------------
*/

#define UB8MAXVAL 0xffffffffffffffffLL
#define UB8BITS 64
#define SB8MAXVAL 0x7fffffffffffffffLL
#define UB4MAXVAL 0xffffffff
#define UB4BITS 32
#define SB4MAXVAL 0x7fffffff
#define UB2MAXVAL 0xffff
#define UB2BITS 16
#define SB2MAXVAL 0x7fff
#define UB1MAXVAL 0xff
#define UB1BITS 8
#define SB1MAXVAL 0x7f
typedef int word;  /* fastest type available */

#define bis(target,mask)  ((target) |=  (mask))
#define bic(target,mask)  ((target) &= ~(mask))
#define bit(target,mask)  ((target) &   (mask))
#ifndef isaacMin
# define isaacMin(a,b) (((a)<(b)) ? (a) : (b))
#endif /* min */
#ifndef isaacMax
# define isaacMax(a,b) (((a)<(b)) ? (b) : (a))
#endif /* max */
#ifndef align
# define align(a) (((Uint32)a+(sizeof(void *)-1))&(~(sizeof(void *)-1)))
#endif /* align */
#ifndef abs
# define isaacAbs(a)   (((a)>0) ? (a) : -(a))
#endif
#define TRUE  1
#define FALSE 0
#define SUCCESS 0  /* 1 on VAX */

#define RANDSIZL   (8)
#define RANDSIZ    (1<<RANDSIZL)

static Uint64 randrsl[RANDSIZ], randcnt;
static Uint64 mm[RANDSIZ];
static Uint64 aa=0, bb=0, cc=0;

#define ind(mm,x)  (*(Uint64 *)((Uint8 *)(mm) + ((x) & ((RANDSIZ-1) << 3))))
#define rngstep(mix,a,b,mm,m,m2,r,x) \
{ \
  x = *m;  \
  a = (mix) + *(m2++); \
  *(m++) = y = ind(mm,x) + a + b; \
  *(r++) = b = ind(mm,y>>RANDSIZL) + x; \
}

void isaac64()
{
  register Uint64 a,b,x,y,*m,*m2,*r,*mend;
  m=mm; r=randrsl;
  a = aa; b = bb + (++cc);
  for (m = mm, mend = m2 = m+(RANDSIZ/2); m<mend; )
  {
    rngstep(~(a^(a<<21)), a, b, mm, m, m2, r, x);
    rngstep(  a^(a>>5)  , a, b, mm, m, m2, r, x);
    rngstep(  a^(a<<12) , a, b, mm, m, m2, r, x);
    rngstep(  a^(a>>33) , a, b, mm, m, m2, r, x);
  }
  for (m2 = mm; m2<mend; )
  {
    rngstep(~(a^(a<<21)), a, b, mm, m, m2, r, x);
    rngstep(  a^(a>>5)  , a, b, mm, m, m2, r, x);
    rngstep(  a^(a<<12) , a, b, mm, m, m2, r, x);
    rngstep(  a^(a>>33) , a, b, mm, m, m2, r, x);
  }
  bb = b; aa = a;
}

#define mix(a,b,c,d,e,f,g,h) \
{ \
   a-=e; f^=h>>9;  h+=a; \
   b-=f; g^=a<<9;  a+=b; \
   c-=g; h^=b>>23; b+=c; \
   d-=h; a^=c<<15; c+=d; \
   e-=a; b^=d>>14; d+=e; \
   f-=b; c^=e<<20; e+=f; \
   g-=c; d^=f>>17; f+=g; \
   h-=d; e^=g<<14; g+=h; \
}

void randinitTime(void)
{
	NetworkKey key = {0};
	key.chunk[0] = SDL_GetTicksNS();
	randinit(key);

	return;
}

void randinit(NetworkKey seed)
{
	memset(randrsl, 0, RANDSIZ * sizeof(Uint64));
	memcpy(randrsl, &seed, sizeof(NetworkKey));

   word i;
   Uint64 a,b,c,d,e,f,g,h;
   aa=bb=cc=(Uint64)0;
   a=b=c=d=e=f=g=h=0x9e3779b97f4a7c13LL;  /* the golden ratio */

   for (i=0; i<4; ++i)                    /* scramble it */
   {
     mix(a,b,c,d,e,f,g,h);
   }

   for (i=0; i<RANDSIZ; i+=8)   /* fill in mm[] with messy stuff */
   {
     
       a+=randrsl[i  ]; b+=randrsl[i+1]; c+=randrsl[i+2]; d+=randrsl[i+3];
       e+=randrsl[i+4]; f+=randrsl[i+5]; g+=randrsl[i+6]; h+=randrsl[i+7];
     
     mix(a,b,c,d,e,f,g,h);
     mm[i  ]=a; mm[i+1]=b; mm[i+2]=c; mm[i+3]=d;
     mm[i+4]=e; mm[i+5]=f; mm[i+6]=g; mm[i+7]=h;
   }

          /* do a second pass to make all of the seed affect all of mm */
     for (i=0; i<RANDSIZ; i+=8)
     {
       a+=mm[i  ]; b+=mm[i+1]; c+=mm[i+2]; d+=mm[i+3];
       e+=mm[i+4]; f+=mm[i+5]; g+=mm[i+6]; h+=mm[i+7];
       mix(a,b,c,d,e,f,g,h);
       mm[i  ]=a; mm[i+1]=b; mm[i+2]=c; mm[i+3]=d;
       mm[i+4]=e; mm[i+5]=f; mm[i+6]=g; mm[i+7]=h;
     }
   

   isaac64();          /* fill in the first set of results */
   randcnt=RANDSIZ;    /* prepare to use the first set of results */
}

Uint64 rand64(void)
{
	return (!randcnt-- ? (isaac64(), randcnt = RANDSIZ - 1, randrsl[randcnt]) : randrsl[randcnt]);
}