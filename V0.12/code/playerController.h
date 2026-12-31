// Initialises an instance of the Player
PlayerData* InitialisePlayerData(PlayerData *Player);


int InitialisePlayerObject(Object *Player, World *GameWorld);

Object* GetPlayer(World *GameWorld);


int LoadPlayerSprites(SpriteSet *inputSet);


int ResetPlayer(PlayerData *Player);


int PlayerObjectAboutToBeDeleted(PlayerData *Player);


// Main Player update script
FuncResult UpdatePlayer(World *GameWorld);


void playerNoclip(PlayerData *Player, World *GameWorld);


int PlayerPlatformerPhysics(PlayerData *Player, World *GameWorld);


int PlayerTopDownPhysics(PlayerData *Player, World *GameWorld);


int PlayerJump(PlayerData *Player, bool jump, World *GameWorld);


int HandlePlayerInteract(PlayerData *Player, World *GameWorld);


bool PlayerInteractingWithBox(PhysicsBox *inputBox, World *GameWorld);



int animatePlayer(PlayerData *Player, World *GameWorld);
