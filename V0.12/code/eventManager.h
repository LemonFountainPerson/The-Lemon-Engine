EXPORT FuncResult StartGame(World *GameWorld);

int PauseGame(World *GameWorld);

int ResumeGame(World *GameWorld);



int HandleGameEvents(World *GameWorld, RenderFrame *ScreenData);

int ExecuteGameEvent(GameEvent *inputEvent, World *GameWorld, RenderFrame *ScreenData);

int triggerAnimationEvent(Object *caller, GameEvent *input, World *GameWorld);


int deleteAllGameEvents(GameEventManager *manager);

int clearGameEvents(GameEventManager *manager);

GameEvent* getEventSlot(GameEventManager *Manager);

int eventNetworkingPermission(GameEventID input);

GameEvent* addNewGameEvent(GameEventID eventID, World *GameWorld);

GameEvent* triggerGameEvent(GameEvent *inputEvent, World *GameWorld);

void removeEventToTriggerLater(GameEvent *inputEvent, GameEvent *storage, World *GameWorld);

void cancelEvent(GameEvent *input, World *GameWorld);


GameEvent* SwitchLevel(int level, World *GameWorld);

GameEvent* SwitchLevelAndSetPos(int level, float xPos, float yPos, World *GameWorld);

GameEvent* PlayCutscene(const char name[], World *GameWorld);

GameEvent* Message(char msg[], int speakerID, World *GameWorld);

GameEvent* Event_MovePlayer(float xPos, float yPos, World *GameWorld);

GameEvent* Event_MoveObject(Object *input, float xPos, float yPos, World *GameWorld);

GameEvent* Event_TeleportPlayerToExitDoor(Object *dest, World *GameWorld);

GameEvent* Event_Freeze(float seconds, World *GameWorld);

GameEvent* Event_SetScreenBrightness(float brightness, World *GameWorld);

GameEvent* streamPartition(int partID, World *GameWorld);

GameEvent* changeScreenSizeScaled(int newWidth, int newHeight, World *GameWorld);

GameEvent* changeScreenSize(int newWidth, int newHeight, World *GameWorld);

GameEvent* setScreenAndRendererSize(int newWidth, int newHeight, World *GameWorld);

GameEvent* enableFullscreen(World *GameWorld);

GameEvent* enableFullscreenScaled(World *GameWorld);

GameEvent* disableFullscreen(World *GameWorld);


int applyScreenSize(int newWidth, int newHeight, RenderFrame *ScreenData, World *GameWorld);

int applyScreenSizeScale(int newWidth, int newHeight, Camera *inputCamera, RenderFrame *ScreenData, World *GameWorld);

int applyEnableFullscreen(RenderFrame *ScreenData, World *GameWorld);

int applyEnableFullscreenScaled(RenderFrame *ScreenData, Camera *inputCamera);

int applyDisableFullscreen(RenderFrame *ScreenData, Camera *inputCamera, World *GameWorld);

int validateScreenDimensions(RenderFrame *ScreenData);


void addGameEventInt(GameEvent *input, const char name[], int val);

int getGameEventInt(GameEvent *input, const char name[]);

int getGameEventIntOrElse(GameEvent *input, const char name[], int defaultValue);

void addGameEventFloat(GameEvent *input, const char name[], float val);

float getGameEventFloat(GameEvent *input, const char name[]);

float getGameEventFloatOrElse(GameEvent *input, const char name[], float defaultValue);

void addGameEventString(GameEvent *input, const char name[], const char val[]);

const char* getGameEventString(GameEvent *input, const char name[]);

void addGameEventTick(GameEvent *input, const char name[], Uint64 val);

Uint64 getGameEventTick(GameEvent *input, const char name[]);

void addGameEventObject(GameEvent *input, const char name[], Object *obj);

Object* getGameEventObject(GameEvent *input, const char name[]);

void setGameEventObject(GameEvent *input, const char name[], Object *inputObject);

void addGameEventPosition(GameEvent *input, const char name[], const Position2D pos);

Position2D getGameEventPosition(GameEvent *input, const char name[]);

void addGameEventRectangle(GameEvent *input, const char name[], const Rectangle2D box);

Rectangle2D getGameEventRectangle(GameEvent *input, const char name[]);

bool hasGameEventArg(GameEvent *input, const char name[]);

int CountGameEventArgs(GameEvent *input);



int InitialiseLevelFlag(Object *inputObject, ObjectManager *ObjectList);

bool detectPlayer(Object* inputObject, PlayerData *Player);

bool detectCamera(Object* inputObject, Camera inputCamera);


int UpdateFlagObject(Object* inputObject, World *GameWorld);

bool UpdateLogicRelay(Object *relay, World *GameWorld);

void ExecuteLevelFlagEvent(Object *flag, World *GameWorld);