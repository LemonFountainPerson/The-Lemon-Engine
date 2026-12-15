#include "LemonEngine.h"

static int outgoing = 0;

void InitialiseNetworkData(void)
{
	Networking.connectMode = OFFLINE;
	Networking.connectionStatus = CONNECT_STATE_DISCONNECTED;
	Networking.NetworkTick = 0;

	InitialiseMessageLog(&Networking.Chat, 20);

	Networking.serverPort = 0;
	Networking.serverAddress = NULL;
	Networking.clientID = NO_CLIENT_ID;

	Networking.timeElapsed = 0.0;
	NewConsoleVariable("net_updaterate", "time between updates", CONVAR_FLOAT, "0.033", 0);
	NewConsoleVariable("net_connectiontimeout", "max time allowed before a connection is considered lost", CONVAR_FLOAT, "16.0", 0);
	NewConsoleVariable("net_password", "password required to join server", CONVAR_STRING, "", CONFLAG_PROTECTED);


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

	Networking.myClient = NULL;

	strcpy(Networking.serverUsername, "Unnamed");
	
	memset(&Networking.NetworkEvents, 0, sizeof(GameEventManager));
	resetTrackedObjects();

	strcpy(Networking.setUpString, LEMON_VERSION);
	if (DEBUG_MODE)
	{
		strcat(Networking.setUpString, "_DebugMode");
	}

	if (LEMON_NETWORKING_ENABLED)
	{
		randinit(time(NULL));
	}

	return;
}


bool openServer(const char ip[], Uint16 portNumber, World *GameWorld)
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
		Networking.connectionStatus = CONNECT_STATE_CREATING_SOCKET;
	}
	else
	{
		Networking.serverAddress = NET_ResolveHostname(ip);
		Networking.connectionStatus = CONNECT_STATE_RESOLVING_ADDRESS;
	}

	Networking.connectMode = SERVER;
	Networking.serverPort = portNumber;
	Networking.timeElapsed = 0.0;

	SetConVarNamed("net_password", "");
	SetConVarNamed("cheats", "false");

	return true;
}

void closeServer(void)
{
	if (Networking.connectMode != SERVER)
	{
		return;
	}

	Networking.connectMode = OFFLINE;
	Networking.connectionStatus = CONNECT_STATE_DISCONNECTED;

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

bool connect(const char ip[], Uint16 portNumber)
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
		disconnect();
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

	SetConVarNamed("net_password", "");
	Networking.connectMode = CLIENT;
	Networking.connectionStatus = CONNECT_STATE_RESOLVING_ADDRESS;
	Networking.serverPort = portNumber;
	Networking.timeElapsed = 0.0;

	return true;
}

void disconnect(void)
{
	if (Networking.connectMode != CLIENT)
	{
		return;
	}

	Networking.connectMode = OFFLINE;
	Networking.connectionStatus = CONNECT_STATE_DISCONNECTED;
	LemonStrncpy(Networking.serverUsername, getUsername(Networking.clientID), MAX_LEN);
	Networking.clientID = NO_CLIENT_ID;

	if (Networking.serverAddress != NULL)
	{
		NET_UnrefAddress(Networking.serverAddress);
		Networking.serverAddress = NULL;
	}

	if (Networking.myClient != NULL)
	{
		NET_DestroyStreamSocket(Networking.myClient);
		Networking.myClient = NULL;
	}

	if (Networking.streamedData != NULL)
	{
		free(Networking.streamedData);
		Networking.streamedData = NULL;
	}

	ClearClientSlot(0);

	CleanUpUnownedTrackedObjects();
	resetTrackedObjects();

	return;
}

void disconnectWithMessage(const char message[])
{
	if (message != NULL)
	{
		putConsole("Disconnecting... (%s)", message);
	}
	else
	{
		putConsole("Disconnecting...");
	}

	disconnect();

	return;
}

void CleanUpNetworkData(void)
{
	if (Networking.connectMode == SERVER)
	{
		closeServer();
	}
	else if (Networking.connectMode == CLIENT)
	{
		disconnect();
	}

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
	if (Networking.connectionStatus == CONNECT_STATE_CONNECTED)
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
	if (!inRange(index, 0, MAX_CLIENTS - 1) || Networking.connectMode == OFFLINE)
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

		SendPacketToAllClients(&packet);

		deleteTrackedObjectsOwnedBy(index);
	}

	const char *name = getUsername(index);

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
	putConsole("%s joined the game", getUsername(clientID));
	
	return;
}

void JoinedServer(World *GameWorld)
{

	return;
}

const char* getUsername(int clientID)
{
	if (clientID == SERVER_CLIENT_ID || clientID == NO_CLIENT_ID)
	{
		return Networking.serverUsername;
	}

	if (clientID < 0)
	{
		return NULL;
	}

	return Networking.Clients[clientID].username;
}

const char* getMyUsername(void)
{
	return getUsername(Networking.clientID);
}

void setUsernameLocally(int clientID, const char username[])
{
	if (clientID >= 0)
	{
		LemonStrncpy(Networking.Clients[clientID].username, username, MAX_LEN);
	}
	else
	{
		LemonStrncpy(Networking.serverUsername, username, MAX_LEN);
	}

	return;
}

void setMyUsername(const char newUsername[])
{
	setUsername(newUsername, Networking.clientID);
}

void setUsername(const char newUsername[], int clientID)
{
	if (Networking.connectMode != SERVER && clientID != Networking.clientID)
	{
		return;
	}

	setUsernameLocally(clientID, newUsername);

	if (Networking.connectMode == OFFLINE)
	{
		return;
	}
	
	NetworkPacket packet;
	packet.type = PACKET_CLIENT_NAME;
	packet.tickSent = TickNumber();
	packet.data.clientInfo.clientID = Networking.clientID;
	strcpy(packet.data.clientInfo.clientUsername, getUsername(Networking.clientID));

	if (Networking.connectMode == CLIENT)
	{
		WritePacketToSocket(Networking.myClient, &packet);
	}
	else if (Networking.connectMode == SERVER)
	{
		SendPacketToAllClientsExcept(&packet, clientID);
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

		NET_StreamSocket *socket = Networking.Clients[ClientID].socket;
		WritePacketToSocket(socket, &packet);

		// save IP to block it from reconnecting
		// Networking.blockedIndex = abs(Networking.blockedIndex) % MAX_BLOCKED_CLIENTS; 
		// Networking.blockedIPs[Networking.blockedIndex] = NET_GetStreamSocketAddress(socket);
		// Networking.blockedIndex = (Networking.blockedIndex + 1) % MAX_BLOCKED_CLIENTS;

		removeClient(ClientID, "Kicked");

		return true;
	}
	
	return false;
}

bool WritePacketToSocket(NET_StreamSocket *socket, NetworkPacket *packet)
{
	outgoing += sizeof(NetworkPacket);
	return NET_WriteToStreamSocket(socket, packet, sizeof(NetworkPacket));
}

void SendPacketToAllClients(NetworkPacket *packet)
{
	int count = Networking.clientCount;
	ClientSlot *Clients = Networking.Clients;
	for (int i = 0; i < MAX_CLIENTS && count > 0; i++)
	{
		if (Clients[i].socket != NULL)
		{
			WritePacketToSocket(Clients[i].socket, packet);
			count--;
		}
	}

	return;
}

void SendPacketToAllClientsExcept(NetworkPacket *packet, int exception)
{
	ClientSlot *Clients = Networking.Clients;
	int count = Networking.clientCount;
	for (int i = 0; i < MAX_CLIENTS && count > 1; i++)
	{
		if (i != exception && Clients[i].socket != NULL)
		{
			WritePacketToSocket(Clients[i].socket, packet);
			count--;
		}
	}

	return;
}

int ReadPacketFromSocket(NET_StreamSocket *socket, PacketBuffer *buffer, NetworkPacket *dest)
{
	// previous network update had an incomplete packet read, continue it here
	if (buffer->bytesRead > 0)
	{
		int remainingBytes = sizeof(NetworkPacket) - buffer->bytesRead;
		Uint8 *packet = (Uint8 *)&buffer->packet;
		buffer->bytesRead += NET_ReadFromStreamSocket(socket, packet + buffer->bytesRead, remainingBytes);

		if (buffer->bytesRead < sizeof(NetworkPacket))
		{
			return 0;
		}

		buffer->bytesRead = 0;
		memcpy(dest, &buffer->packet, sizeof(NetworkPacket));
		return sizeof(NetworkPacket);
	}
	else
	{
		return NET_ReadFromStreamSocket(socket, dest, sizeof(NetworkPacket));
	}
}


// splits big data chunks into smaller pieces to transmit as individual packets
// If data is compressed small enough, only 1 packet may be sent
bool TransmitLargeData(NET_StreamSocket *socket, void *input, int sizeBytes, PacketType header, PacketType trailing)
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

	//printf("\n sending %d bytes", newSize);

	int bytePos = 0;
	while (newSize - bytePos > sizeof(PacketData))
	{
		memcpy(&packet.data, compressed + bytePos, sizeof(PacketData));
		bytePos += sizeof(PacketData);
		WritePacketToSocket(socket, &packet);

		packet.type = trailing;
	}

	memcpy(&packet.data, compressed + bytePos, newSize - bytePos);
	WritePacketToSocket(socket, &packet);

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

//	printf("\nCompressed %d bytes to %d bytes of a maximum of %d bytes", sourceSize, destIndex, destSize);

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

	outgoing = 0;

	if (Networking.connectionStatus == CONNECT_STATE_RESOLVING_ADDRESS)
	{
		attemptResolveAddress(deltaTime);
	}
	
	if (Networking.connectionStatus == CONNECT_STATE_CREATING_SOCKET)
	{
		if (Networking.connectMode == SERVER)
		{
			attemptServerHost(GameWorld);
		}
		else if (Networking.connectMode == CLIENT)
		{
			attemptClientConnect(GameWorld, deltaTime);	
		}
	}

	if (Networking.connectionStatus == CONNECT_STATE_CONNECTED)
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
		Networking.connectionStatus = CONNECT_STATE_CREATING_SOCKET;
		return;
	}

	Networking.timeElapsed += deltaTime;
								 
	if (Networking.timeElapsed > GetConVarAsFloat("net_connectiontimeout") || status == NET_FAILURE)
	{
		if (Networking.connectMode == SERVER)
		{
			closeServer();
		}
		else
		{
			disconnect();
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
		closeServer();
		putConsoleError("Failed to open server on port %d", Networking.serverPort);
		return;
	}

	Networking.connectionStatus = CONNECT_STATE_CONNECTED;
	Networking.timeElapsed = 0.0;
	Networking.clientID = SERVER_CLIENT_ID;
	putConsole("Server online!");

	loadLevel(GameWorld->level, GameWorld);

	OpenedServer(GameWorld);

	return;
}

void attemptClientConnect(World *GameWorld, float deltaTime)
{
	ClientSlot *mySlot = &Networking.Clients[0];

	if (Networking.myClient == NULL)
	{
		Networking.myClient = NET_CreateClient(Networking.serverAddress, Networking.serverPort, 0);
		mySlot->Timer = 0.0;

		return;
	}
	
	NET_Status status = NET_GetConnectionStatus(Networking.myClient);
	mySlot->Timer += deltaTime;

	if (status == NET_SUCCESS)
	{
		Networking.connectionStatus = CONNECT_STATE_CONNECTED;
		mySlot->Timer = 0.0;
		Networking.clientID = AWAITING_CLIENT_ID;
		putConsole("Connection established to server");

		return;
	}

	if (status == NET_FAILURE || mySlot->Timer > GetConVarAsFloat("net_connectiontimeout"))
	{
		disconnect();
		putConsoleError("Server not found!");	
	}
	
	return;
}

void sendServerPassword(const char password[])
{
	if (Networking.connectMode != CLIENT)
	{
		return;
	}

	if (Networking.myClient == NULL)
	{
		SetConVarNamed("net_password", password);
		return;
	}

	NetworkPacket clientEntrance = {0};
	clientEntrance.type = PACKET_CLIENT_ENTRANCE;
	clientEntrance.tickSent = TickNumber();
	strcpy(clientEntrance.data.clientInfo.clientUsername, getUsername(Networking.clientID));
	LemonStrncpy(clientEntrance.data.clientInfo.password, password, MAX_LEN);

	WritePacketToSocket(Networking.myClient, &clientEntrance);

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
			sendGameEventPackets(Clients[i].socket);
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
	sendGameEventPackets(Networking.myClient);
	deleteAllGameEvents(&Networking.NetworkEvents);

	sendTrackedObjectPacketsToServer(GameWorld);

	sendCameraPositionToServer(GameWorld);


	receiveServerData(GameWorld);

	// adjust result to match server

	return;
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

	if (client->State != CLIENT_STATE_PENDING)
	{
		return;
	}

	NetworkPacket packet = {0};
	NET_StreamSocket *socket = client->socket;
	int bytes = NET_ReadFromStreamSocket(socket, &packet, sizeof(NetworkPacket));
	int packetsRead = 0;	// don't let a client throttle the server by sending too many packets at once

	while (bytes > 0 && packetsRead < MAX_PACKETS_READ)
	{
		packetsRead++;

		if (packet.type == PACKET_CLIENT_ENTRANCE)
		{
			processClientEntrancePacket(&packet, clientID, GameWorld);

			return;
		}
		else
		{
			removeClient(clientID, "Invalid connection");
			return;
		}

		bytes = NET_ReadFromStreamSocket(socket, &packet, sizeof(NetworkPacket));
	}

	return;
}


void encrypt(char *input, int bytes)
{
	// Uint64 privateKey = Networking.privateKey;
	// Uint64 publicKey = Networking.publicKey;

	// for (int i = 0; i < bytes; i++)
	// {
	// 	input[i] += privateKey;
	// 	privateKey += privateKey * publicKey;
	// 	publicKey++;
	// }

	return;
} 

void decrypt(char *input, int bytes)
{
	// Uint64 privateKey = Networking.privateKey;
	// Uint64 publicKey = Networking.publicKey;

	// for (int i = 0; i < bytes; i++)
	// {
	// 	input[i] -= privateKey;
	// 	privateKey += privateKey * publicKey;
	// 	publicKey++;
	// }

	return;
}



void processClientEntrancePacket(NetworkPacket *packet, int clientID, World *GameWorld)
{
	NET_StreamSocket *socket = Networking.Clients[clientID].socket;

	char receivedPass[MAX_LEN];
	memcpy(receivedPass, packet->data.clientInfo.password, MAX_LEN);
	decrypt(receivedPass, MAX_LEN);

	const char *password = GetConVarAsString("net_password");

	if (password[0] != '\0' && !StringEquals(password, receivedPass))
	{
		removeClient(clientID, "Incorrect password");
	}
	else
	{
		ClientSlot *joinedClient = &Networking.Clients[clientID];
		joinedClient->State = CLIENT_STATE_JOINED;
		setUsernameLocally(clientID, packet->data.clientInfo.clientUsername);
		NewClientJoinedServer(clientID);

		NetworkPacket response = {0};
		response.type = PACKET_CLIENT_WELCOME;
		response.tickSent = TickNumber();
		response.data.welcome.level = GameWorld->level;
		WritePacketToSocket(socket, &response);


		// send all currently joined clients
		sendAllJoinedClients(socket);

		// send all currently tracked objects 
		sendAllTrackedObjects(socket);

		// send all variables that should be replicated on the client
		sendAllServerConVars(socket);

		// tell other clients that this client is joining
		response.type = PACKET_CLIENT_JOINED;
		response.data.clientInfo.clientID = clientID;
		strcpy(response.data.clientInfo.clientUsername, getUsername(clientID));

		SendPacketToAllClientsExcept(&response, clientID);
	}

	return;
}

void sendAllJoinedClients(NET_StreamSocket *socket)
{
	if (Networking.connectMode != SERVER || socket == NULL)
	{
		return;
	}

	NetworkPacket packet = {0};
	packet.tickSent = TickNumber();
	packet.type = PACKET_CLIENT_JOINED;

	packet.data.clientInfo.clientID = SERVER_CLIENT_ID;
	strcpy(packet.data.clientInfo.clientUsername, Networking.serverUsername);
	WritePacketToSocket(socket, &packet);

	ClientSlot *Clients = Networking.Clients;

	for (int i = 0; i < MAX_CLIENTS; i++)
	{
		if (Clients[i].State == CLIENT_STATE_JOINED && Clients[i].socket != socket)
		{
			packet.data.clientInfo.clientID = i;
			strcpy(packet.data.clientInfo.clientUsername, Networking.Clients[i].username);
			WritePacketToSocket(socket, &packet);
		}
	}

	return;
}

void sendAllTrackedObjects(NET_StreamSocket *socket)
{
	if (Networking.connectMode != SERVER || socket == NULL)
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
		WritePacketToSocket(socket, &packet);
	}

	return;
}

void sendAllServerConVars(NET_StreamSocket *socket)
{
	if (Networking.connectMode != SERVER || socket == NULL)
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

			WritePacketToSocket(socket, &Packet);
		}
	}
	
	return;
}

bool receiveClientData(int index, World *GameWorld)
{
	NET_StreamSocket *socket = Networking.Clients[index].socket;
	NetworkPacket received = {0};
	PacketBuffer *buffer = &Networking.Clients[index].packetBuffer;

	int bytes = ReadPacketFromSocket(socket, buffer, &received);

	int packetsRead = 0;	// don't let a client throttle the server by sending too many packets at once

	while (bytes > 0)
	{
		if (bytes < sizeof(NetworkPacket))
		{
			// incomplete read, save data read so far and move on
			buffer->bytesRead = bytes;
			memcpy(&buffer->packet, &received, bytes);

			return true;
		}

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
				setUsername(received.data.clientInfo.clientUsername, index);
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

		bytes = NET_ReadFromStreamSocket(socket, &received, sizeof(NetworkPacket));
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
	NET_StreamSocket *socket = Networking.myClient;
	NetworkPacket received = {0};
	PacketBuffer *buffer = &Networking.Clients[0].packetBuffer;

	int bytes = ReadPacketFromSocket(socket, buffer, &received);

	int packetsRead = 0;

	while (bytes > 0) 
	{
		if (bytes < sizeof(NetworkPacket))
		{
			// incomplete read, save data read so far and move on
			buffer->bytesRead = bytes;
			memcpy(&buffer->packet, &received, bytes);

			return true;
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
				loadLevel(received.data.welcome.level, GameWorld);
				JoinedServer(GameWorld);
			} break;
	
		case PACKET_CLIENT_JOINED:
			{
				setUsernameLocally(received.data.clientInfo.clientID, received.data.clientInfo.clientUsername);
				NewClientJoinedServer(received.data.clientInfo.clientID);
			} break;

		case PACKET_CLIENT_DISCONNECTED:
			{
				if (received.data.disconnect.clientID == Networking.clientID)
				{
					disconnectWithMessage(received.data.disconnect.reason);
					return false;
				}
				else
				{
					removeClient(received.data.disconnect.clientID, received.data.disconnect.reason);
				}
			} break;

		case PACKET_CLIENT_NAME:
			{
				setUsernameLocally(received.data.clientInfo.clientID, received.data.clientInfo.clientUsername);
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
			disconnectWithMessage("Invalid Packet from Server");
			return false;
		}

		packetsRead++;
		if (packetsRead >= MAX_PACKETS_READ)
		{
			return true;
		}

		bytes = NET_ReadFromStreamSocket(Networking.myClient, &received, sizeof(NetworkPacket));
	} 

	if (bytes < 0)
	{
		disconnectWithMessage("Connection dropped");

		return false;
	}

	return true;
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
			ClientSlot *newClient = &Networking.Clients[client];
			ClearClientSlot(client);
			newClient->socket = newSocket;
			newClient->State = CLIENT_STATE_PENDING;

			Networking.clientCount++;

			SendClientSetUpPacket(client);
		}
	}

	return;
}

void SendClientSetUpPacket(int client)
{
	NET_StreamSocket *socket = Networking.Clients[client].socket;
	if (socket == NULL)
	{
		return;
	}

	NetworkPacket packet = {0};

	packet.type = PACKET_SERVER_SETUP;
	packet.tickSent = TickNumber();

	strcpy(packet.data.setup.setupString, Networking.setUpString);

	packet.data.setup.assignedClientID = client;
	packet.data.setup.tickRate = EngineSettings.GameTicksPerSecond;
	packet.data.setup.trackedObjectCapacity = MAX_TRACKED_OBJECTS;

	const char *password = GetConVarAsString("net_password");
	packet.data.setup.passwordRequired = (password[0] != '\0');
	// packet.data.setup.publicKey = Networking.publicKey;
	
	WritePacketToSocket(socket, &packet);

	return;
}

bool processSetupPacket(NetworkPacket *packet, World *GameWorld)
{
	if (Networking.connectMode != CLIENT || packet == NULL)	// only clients should accept set-up packets
	{
		return false;
	}

	ServerSetup *setup = &packet->data.setup;

	if (strcmp(setup->setupString, Networking.setUpString))
	{
		// setup is not what we expected, likely incompatible
		disconnectWithMessage("Incompatible server");

		return false;
	}

	processSettingsPacket(packet);

	const char *passwordAttempt = GetConVarAsString("net_password");
	if (packet->data.setup.passwordRequired && passwordAttempt[0] != '\0')
	{
		putConsole("Server waiting for password...");
		return true;
	}

	// putConsole("Have public: %llu  private: %llu", Networking.publicKey, Networking.privateKey);


	// tell server your username (and give password if necessary)
	NetworkPacket clientEntrance = {0};
	clientEntrance.type = PACKET_CLIENT_ENTRANCE;
	clientEntrance.tickSent = TickNumber();
	strcpy(clientEntrance.data.clientInfo.clientUsername, getUsername(Networking.clientID));
	LemonStrncpy(clientEntrance.data.clientInfo.password, passwordAttempt, MAX_LEN);

	encrypt(clientEntrance.data.clientInfo.password, MAX_LEN);

	WritePacketToSocket(Networking.myClient, &clientEntrance);

	return true;
}


void processSettingsPacket(NetworkPacket *packet)
{
	if (Networking.connectMode != CLIENT || packet == NULL)	// only clients should accept set-up packets
	{
		return;
	}

	ServerSetup *setup = &packet->data.setup;

	if (setup->trackedObjectCapacity != MAX_TRACKED_OBJECTS)
	{
		// value is not what we expected, likely incompatible
		disconnectWithMessage("Incompatible server");

		return;
	}

	// match tickrate
	Networking.connectMode = OFFLINE;
	setTickRate(setup->tickRate);
	SetTickNumber(packet->tickSent + 1);
	Networking.connectMode = CLIENT;

	// get clientID; server is telling the client which ID they are
	Networking.clientID = setup->assignedClientID;
	setUsernameLocally(Networking.clientID, Networking.serverUsername);

	// Networking.publicKey = setup->publicKey;

	return;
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

	SendPacketToAllClients(&Packet);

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

	LemonStrncpy(Packet.data.command.command, input->name, MAX_LEN);
	LemonStrncpy(Packet.data.command.arguments, consoleInput.loaded + consoleInput.index, TYPED_INPUT_MAX_LEN);

	SendPacketToAllClients(&Packet);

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

	SendPacketToAllClients(&Packet);

	return;
}


void sendCameraPositionToServer(World *GameWorld)
{
	if (Networking.myClient == NULL || Networking.clientID == AWAITING_CLIENT_ID)
	{
		return;
	}

	NetworkPacket cameraPos = {0};
	cameraPos.tickSent = TickNumber();
	cameraPos.type = PACKET_CLIENT_CAMPOS;
	cameraPos.data.campos.x = GameWorld->MainCamera.CameraX;
	cameraPos.data.campos.y = GameWorld->MainCamera.CameraY;
	WritePacketToSocket(Networking.myClient, &cameraPos);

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

		SendPacketToAllClients(&buffer);
	}
	else if (Networking.connectMode == CLIENT)
	{
		buffer.type = PACKET_OBJECT_REQUEST_ADD;
		
		WritePacketToSocket(Networking.myClient, &buffer);
	}
	
	return LEMON_SUCCESS;
}



int addNewTrackedObject(Object *input, int owner, World *GameWorld)
{
	if (Networking.clientID == AWAITING_CLIENT_ID || Networking.clientID == NO_CLIENT_ID || input == NULL)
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
	if (Networking.connectMode != SERVER)
	{
		return ACTION_DISABLED;
	}

	NET_StreamSocket *ownerSocket = Networking.Clients[clientIndex].socket;
	if (ownerSocket == NULL || packet == NULL)
	{
		return MISSING_DATA;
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

	WritePacketToSocket(ownerSocket, &responsePacket);

	// if trackedID is positive, the object was added successfully and all clients except requesting one should have it added
	if (trackedID < 0)	
	{
		return LEMON_ERROR;
	}

	responsePacket.type = PACKET_OBJECT_ADDED;
	responsePacket.data.objectData.trackedID = trackedID;
	responsePacket.data.objectData.ownerClientID = clientIndex;
	copyObjectToPacket(newObject, &responsePacket);

	SendPacketToAllClientsExcept(&responsePacket, clientIndex);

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
	if (deletedID < 0 || deletedID >= MAX_TRACKED_OBJECTS || Networking.connectMode == OFFLINE)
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
		WritePacketToSocket(Networking.myClient, &packet);

		TrackedObjects[index].clientDeleted = true;
		ClearObjectReference(&TrackedObjects[index].object);

		return;
	}

	ClearTrackedObject(deletedID);

	if (Networking.connectionStatus != CONNECT_STATE_CONNECTED)
	{
		return;
	}

	NetworkPacket packet;
	packet.type = PACKET_OBJECT_DELETED;
	packet.tickSent = TickNumber();
	packet.data.deletion.deletedID = deletedID;

	SendPacketToAllClients(&packet);

	return;
}

int RespondToDeleteObjectRequest(NetworkPacket *packet, int clientIndex, World *GameWorld)
{
	if (Networking.connectMode != SERVER)
	{
		return ACTION_DISABLED;
	}

	NET_StreamSocket *ownerSocket = Networking.Clients[clientIndex].socket;
	if (ownerSocket == NULL || packet == NULL)
	{
		return MISSING_DATA;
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

		WritePacketToSocket(ownerSocket, &reponsePacket);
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
	if (Networking.clientID == AWAITING_CLIENT_ID || Networking.clientID == NO_CLIENT_ID)	
	{
		// if client hasn't received its clientID yet, it should not send packets
		return;
	}

	NET_StreamSocket *socket = Networking.myClient;

	if (socket == NULL)
	{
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
			sendTrackedObjectPacket(index, SERVER_CLIENT_ID, socket);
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
		
		if (List[i].ownerID != recipientID && !ClientOutOfRange(recipientID, &List[i], socket))
		{
			sendTrackedObjectPacket(i, recipientID, socket);
		}
	}

	return;
}

bool ClientOutOfRange(int clientID, TrackedObject *Tracked, NET_StreamSocket *socket)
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
			WritePacketToSocket(socket, &packet);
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
		WritePacketToSocket(socket, &packet);

		// return true here to skip sending packet(s) with object info already being sent here (saves one packet)
	}

	return true;
}

void sendTrackedObjectPacket(int index, int clientID, NET_StreamSocket *socket)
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
		WritePacketToSocket(socket, &packet);

		if (currentTiming == broadcastTick)
		{
			packet.type = PACKET_DISPLAY_UPDATE;
			copyDisplayToPacket(object, &packet);
			packet.data.displayUpdate.trackedID = Tracked->trackedID;
			packet.data.displayUpdate.ownerClientID = Tracked->ownerID;
			WritePacketToSocket(socket, &packet);
		}
	}

	ObjectHealth *health = getObjectHealth(object, objectWorld);

	if (health != NULL)
	{
		packet.type = PACKET_HEALTH_UPDATE;
		packet.data.healthData.ObjectHealth = health->health;
		packet.data.healthData.trackedID = Tracked->trackedID;
		packet.data.healthData.ownerClientID = Tracked->ownerID;
		WritePacketToSocket(socket, &packet);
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
	if (Networking.myClient == NULL || Networking.connectMode != CLIENT || GameWorld == NULL)
	{
		return;
	}
	
	NetworkPacket packet = {0};
	packet.type = PACKET_PLAYER_UPDATE;
	packet.tickSent = TickNumber();
	packet.data.playerData = GameWorld->Player;
	packet.data.playerData.PlayerPtr = NULL;

	WritePacketToSocket(Networking.myClient, &packet);

	return;
}

void sendGameEventPackets(NET_StreamSocket *socket)
{
	if (Networking.clientID == AWAITING_CLIENT_ID || Networking.clientID == NO_CLIENT_ID)	
	{
		// if client hasn't received its clientID yet, it should not send packets
		return;
	}

	if (socket == NULL)
	{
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

		TransmitLargeData(socket, &events[i], sizeof(GameEvent), PACKET_GAME_EVENT, PACKET_GAME_EVENT_CONTD);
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

void randinit(flag)
word flag;
{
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
     if (flag)                  /* use all the information in the seed */
     {
       a+=randrsl[i  ]; b+=randrsl[i+1]; c+=randrsl[i+2]; d+=randrsl[i+3];
       e+=randrsl[i+4]; f+=randrsl[i+5]; g+=randrsl[i+6]; h+=randrsl[i+7];
     }
     mix(a,b,c,d,e,f,g,h);
     mm[i  ]=a; mm[i+1]=b; mm[i+2]=c; mm[i+3]=d;
     mm[i+4]=e; mm[i+5]=f; mm[i+6]=g; mm[i+7]=h;
   }

   if (flag) 
   {        /* do a second pass to make all of the seed affect all of mm */
     for (i=0; i<RANDSIZ; i+=8)
     {
       a+=mm[i  ]; b+=mm[i+1]; c+=mm[i+2]; d+=mm[i+3];
       e+=mm[i+4]; f+=mm[i+5]; g+=mm[i+6]; h+=mm[i+7];
       mix(a,b,c,d,e,f,g,h);
       mm[i  ]=a; mm[i+1]=b; mm[i+2]=c; mm[i+3]=d;
       mm[i+4]=e; mm[i+5]=f; mm[i+6]=g; mm[i+7]=h;
     }
   }

   isaac64();          /* fill in the first set of results */
   randcnt=RANDSIZ;    /* prepare to use the first set of results */
}

Uint64 rand64(void)
{
	return (!randcnt-- ? (isaac64(), randcnt = RANDSIZ - 1, randrsl[randcnt]) : randrsl[randcnt]);
}