void InitialiseNetworkData(void);

bool openServer(const char ip[], Uint16 portNumber, World *GameWorld);

void closeServer(void);

bool connect(const char ip[], Uint16 portNumber);

void disconnect(void);

void disconnectWithMessage(const char message[]);

void CleanUpNetworkData(void);

void ClearClientSlot(int index);

void ClearPacketBuffer(PacketBuffer *input);

void resetTrackedObjects(void);

void CleanUpUnownedTrackedObjects(void);

void CleanUpTrackedObjectsFromWorld(World *GameWorld);

void removeClient(int index, const char reason[]);


void OpenedServer(World *GameWorld);

void NewClientJoinedServer(int clientID);

void JoinedServer(World *GameWorld);

const char* getUsername(int clientID);

const char* getMyUsername(void);

void setUsernameLocally(int clientID, const char username[]);

void setMyUsername(const char username[]);

void setUsername(const char username[], int clientID);

void KickClient(const char username[]);

bool KickClientID(int ClientID);


bool WritePacketToSocket(NET_StreamSocket *socket, NetworkPacket *packet);

void SendPacketToAllClients(NetworkPacket *packet);

void SendPacketToAllClientsExcept(NetworkPacket *packet, int exception);

int ReadPacketFromSocket(NET_StreamSocket *socket, PacketBuffer *buffer, NetworkPacket *dest);

bool TransmitLargeData(NET_StreamSocket *socket, void *input, int sizeBytes, PacketType header, PacketType trailing);

bool DecodeLargeData(NetworkPacket *input, LargePacketBuffer *inputBuffer, PacketType header, void *dest, int destSize);

int CompressData(void *source, int sourceSize, void *dest, int destSize);

int DecompressData(void *compressed, int compressedMaxSize, void *dest, int destSize);

int CompressedDataSize(void *input);


void UpdateNetworking(World *GameWorld, float deltaTime);

void attemptResolveAddress(float deltaTime);

void attemptServerHost(World *GameWorld);

void updateServer(World *GameWorld);

bool receiveClientData(int index, World *GameWorld);

void acceptClients(World *GameWorld);


void attemptClientConnect(World *GameWorld, float deltaTime);

void sendServerPassword(const char password[]);

void updateClient(World *GameWorld);

void handlePendingClient(int clientID, World *GameWorld);

void processClientEntrancePacket(NetworkPacket *packet, int clientID, World *GameWorld);

void sendAllJoinedClients(NET_StreamSocket *socket);

void sendAllTrackedObjects(NET_StreamSocket *socket);

void sendAllServerConVars(NET_StreamSocket *socket);

Uint64 getRandom64Bits();

bool receiveServerData(World *GameWorld);


void SendClientSetUpPacket(int client);

bool processSetupPacket(NetworkPacket *packet, World *GameWorld);

void processSettingsPacket(NetworkPacket *packet);

void updateServerSettings(void);

void updateServerConVar(ConsoleVariable *input);

void sendServerCommand(ConsoleCommand *input, const LemonFile consoleInput);

void updateServerFlag(GameFlag *input);


void sendCameraPositionToServer(World *GameWorld);


int TrackObjectOverNetwork(Object *input, World *GameWorld);

int RespondToTrackObjectRequest(NetworkPacket *packet, int index, World *GameWorld);

int RespondToDeleteObjectRequest(NetworkPacket *packet, int clientIndex, World *GameWorld);

int addNewTrackedObject(Object *input, int owner, World *GameWorld);

TrackedObject* getTrackedObject(int trackedID, int claimedOwnerID, World *GameWorld);

void ClearTrackedObject(int index);

void processTrackedObjectResponse(NetworkPacket *packet);

void processTrackedObjectAdded(NetworkPacket *packet, World *GameWorld);

void RemoveTrackedObject(int deletedID);

void tellClientsToRemoveTrackedObject(int deletedID);

void processTrackedObjectDeleted(int deletedID);

void updateTrackedObject(NetworkPacket *packet, World *GameWorld);

void updateTrackedPhysicsBox(NetworkPacket *packet, World *GameWorld);

void updateTrackedDisplay(NetworkPacket *packet, World *GameWorld);

void updateTrackedObjectHealth(NetworkPacket *packet, World *GameWorld);

void sendTrackedObjectPacketsToServer(World *GameWorld);

void sendTrackedObjectPacketsToClient(int recipientID, World *GameWorld);

bool ClientOutOfRange(int clientID, TrackedObject *Tracked, NET_StreamSocket *socket);

void sendTrackedObjectPacket(int index, int clientID, NET_StreamSocket *socket);

void copyObjectToPacket(Object *input, NetworkPacket *packet);
void copyPhysicsBoxToPacket(Object *input, NetworkPacket *packet);
void copyDisplayToPacket(Object *input, NetworkPacket *packet);

void copyPacketToObject(Object *input, NetworkPacket *packet);
void copyPacketToPhysicsBox(Object *input, NetworkPacket *packet);
void copyPacketToDisplay(Object *input, NetworkPacket *packet);


void sendGameEventPackets(NET_StreamSocket *socket);

void saveEventForNetworkTransmission(const GameEvent *input, World *GameWorld);

void RestoreEventObjectReferences(GameEvent *input);

void sendCommandToClients(const char command[], World *GameWorld);


/*
------------------------------------------------------------------------------
 If (flag==TRUE), then use the contents of randrsl[0..255] as the seed.
------------------------------------------------------------------------------
*/
void randinit(/*_ word flag _*/);

void isaac64(void);

Uint64 rand64(void);

