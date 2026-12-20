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

bool WritePacketToClient(int client, NetworkPacket packet);

void encryptPacket(NetworkPacket *input, NetworkKey key);

void decryptPacket(NetworkPacket *input, NetworkKey key);

void SendPacketToAllClients(NetworkPacket packet);

void SendPacketToAllClientsExcept(NetworkPacket packet, int exception);

int ReadPacketFromClient(int client, NetworkPacket *dest);

bool TransmitLargeData(int client, void *input, int sizeBytes, PacketType header, PacketType trailing);

bool DecodeLargeData(NetworkPacket *input, LargePacketBuffer *inputBuffer, PacketType header, void *dest, int destSize);

int CompressData(void *source, int sourceSize, void *dest, int destSize);

int DecompressData(void *compressed, int compressedMaxSize, void *dest, int destSize);

int CompressedDataSize(void *input);


void UpdateNetworking(World *GameWorld, float deltaTime);

void attemptResolveAddress(float deltaTime);

void attemptServerHost(World *GameWorld);

void updateServer(World *GameWorld);

void acceptClients(World *GameWorld);

void SendSetUpPacket(int client);

bool processSetupPacket(NetworkPacket *packet, World *GameWorld);

bool processWelcomePacket(NetworkPacket *packet, World *GameWorld);

void handlePendingClient(int clientID, World *GameWorld);

bool processClientSetupPacket(NetworkPacket *packet, int clientID);

bool processClientKeyPacket(NetworkPacket *packet, int clientID);

bool processClientEntrancePacket(NetworkPacket *packet, int clientID, World *GameWorld);

void sendAllJoinedClients(int clientID);

void sendAllTrackedObjects(int clientID);

void sendAllServerConVars(int clientID);

bool receiveClientData(int index, World *GameWorld);


void attemptClientConnect(World *GameWorld, float deltaTime);

void updateClient(World *GameWorld);

bool receiveServerData(World *GameWorld);

void sendCameraPositionToServer(World *GameWorld);


void updateServerSettings(void);

void updateServerConVar(ConsoleVariable *input);

void sendServerCommand(ConsoleCommand *input, const LemonFile consoleInput);

void updateServerFlag(GameFlag *input);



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

bool ClientOutOfRange(int clientID, TrackedObject *Tracked);

void sendTrackedObjectPacket(int index, int clientID);

void copyObjectToPacket(Object *input, NetworkPacket *packet);
void copyPhysicsBoxToPacket(Object *input, NetworkPacket *packet);
void copyDisplayToPacket(Object *input, NetworkPacket *packet);

void copyPacketToObject(Object *input, NetworkPacket *packet);
void copyPacketToPhysicsBox(Object *input, NetworkPacket *packet);
void copyPacketToDisplay(Object *input, NetworkPacket *packet);


void sendGameEventPackets(int client);

void saveEventForNetworkTransmission(const GameEvent *input, World *GameWorld);

void RestoreEventObjectReferences(GameEvent *input);

void sendCommandToClients(const char command[], World *GameWorld);

NetworkKey NetworkKeyAddConst(NetworkKey key, Uint64 addition);

NetworkKey NetworkKeySubtractConst(NetworkKey key, Uint64 subtraction);

NetworkKey NetworkKeySubtract(NetworkKey key, NetworkKey subtraction);

NetworkKey NetworkKeyBitShiftRight(NetworkKey key, int shift);

NetworkKey NetworkKeyBitShiftLeft(NetworkKey key, int shift);

NetworkKey NetworkKeyMultiply(NetworkKey left, NetworkKey right);

void NetworkKeyDivide(NetworkKey a, NetworkKey b, NetworkKey results[2]);

bool NetworkKeyIsZero(NetworkKey input);

NetworkKey NetworkKeyModulo(NetworkKey key, NetworkKey mod);

NetworkKey GetRandomNetworkKey(void);

NetworkKey ModularPower(NetworkKey base, NetworkKey power, NetworkKey modulus);


void randinitTime(void);

void randinit(NetworkKey seed);

void isaac64(void);

Uint64 rand64(void);

