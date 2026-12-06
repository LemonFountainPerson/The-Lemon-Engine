EXPORT int RunLemonEngine(void);

EXPORT int StartUpLemonEngine(void);

EXPORT int CloseGame(World *GameWorld, RenderFrame *ScreenData);


EXPORT FuncResult CheckResourceData(void);

EXPORT int InitialiseScreen(RenderFrame *ScreenData, int width, int height, bool Fullscreen);

EXPORT World* InitialiseWorld(void);

EXPORT int InitialiseBackGround(BackgroundData *input);

EXPORT void DestroyWorld(World *GameWorld);


EXPORT int GameTick(World *GameWorld);

EXPORT int GameFrame(World *GameWorld);

EXPORT int Render(World *GameWorld, RenderFrame *ScreenData);

EXPORT void RenderEngine(Camera renderCamera, World *GameWorld, SDL_Renderer *Screen);


EXPORT Uint64 TickNumber(void);

EXPORT void SetTickNumber(Uint64 input);

EXPORT int FPSCounter(World *GameWorld);


EXPORT void InitialiseCameraViews(CameraViewList *list);

EXPORT CameraView* addCameraViewToList(float camX, float camY, int camWidth, int camHeight, float viewPosX, float viewPosY, float width, float height, bool useMain, CameraViewList *list);

EXPORT CameraView* addCameraView(float camX, float camY, int camWidth, int camHeight, float viewX, float viewY, float viewWidth, float viewHeight, World *GameWorld);

EXPORT CameraView* addMainCameraView(float viewX, float viewY, float width, float height, World *GameWorld);

EXPORT void attachCameraViewToObject(CameraView *input, Object *attach);

EXPORT CameraView* getCameraView(World *GameWorld, int id);

EXPORT void printCameraViewInfo(CameraViewList *list);

EXPORT void removeCameraView(CameraView *input);

EXPORT void removeAllCameraViewsFromList(CameraViewList *list);

EXPORT void removeAllCameraViews(World *GameWorld);

EXPORT void renderCameraViews(Camera mainCam, World *GameWorld, SDL_Renderer *Screen, Layer drawLayer);


EXPORT void AddGameFlag(const char name[], int startValue);

EXPORT int CheckGameFlag(const char name[]);

EXPORT int GetGameFlag(const char name[]);

EXPORT void SetGameFlag(const char name[], int newValue);

EXPORT void ChangeGameFlagBy(const char name[], int value);


EXPORT void putConsole(const char input[], ...);

EXPORT void putConsoleTS(const char input[], ...);

EXPORT void putConsoleError(const char input[], ...);


EXPORT void InitialiseMessageLog(MessageLog *input, int linesToDisplay);

EXPORT ChatMessage* AddMessageToLog(const char msg[], int ID, MessageLog *history);

EXPORT void SetMessageTickSent(ChatMessage *input, Uint64 tickSent);

EXPORT bool ScrollUpMessageLog(MessageLog *history);

EXPORT bool ScrollDownMessageLog(MessageLog *history);

EXPORT char* SelectNextMessageLog(MessageLog *history);

EXPORT char* SelectPreviousMessageLog(MessageLog *history);

EXPORT char* GetLatestMessageFromLog(MessageLog *history);

EXPORT void DrawMessageLogToText(MessageLog *log, Text *renderText);

EXPORT void AddMessageToChat(const char msg[], int ID, Uint64 tickSent);


EXPORT int ResetCamera(Camera *inputCam);

int SetCameraToHUD(Camera *inputCam);

EXPORT int setCameraPos(Camera *input, float xPos, float yPos);

void InitialiseEngineSettings(void);

void InitialiseRenderSettings(void);

void InitialiseTextSettings(void);

void InitialiseDebugSettings(void);


EXPORT int setTickRate(int desiredTickRate);

EXPORT int setRenderRefreshRate(int desiredRenderRate);

EXPORT int SetGravity(World *GameWorld, float force, float directionDegrees);


EXPORT bool SetWindowIcon(const char fileName[]);

EXPORT bool SetWindowTitle(const char newTitle[]);

EXPORT int setVsync(bool enabled);

EXPORT int cleanUpSDLRenderer(RenderFrame *ScreenData);


EXPORT int clamp(int input, int lowerBound, int upperBound);

EXPORT double dClamp(double input, double lowerBound, double upperBound);

EXPORT float fClamp(float input, float lowerBound, float upperBound);

EXPORT bool inRange(int input, int low, int high);

EXPORT bool inRangeExclusive(int input, int low, int high);

EXPORT int max(int left, int right);

EXPORT int min(int left, int right);

EXPORT int modulo(int x, int N);

EXPORT float fModulo(float x, float N);


EXPORT void StringToUpper(char input[], int capacity);

EXPORT void StringToLower(char input[], int capacity);

EXPORT int LemonStrncpy(char dest[], const char source[], int capacity);

EXPORT int LemonStrcat(char dest[], const char attach[], int capacity);

EXPORT void RemoveChar(char string[], char remove, int capacity);

EXPORT bool StringEquals(const char *first, const char *second);

EXPORT bool StringContains(const char string[], char input);

EXPORT int StringLineCount(const char *input, int capacity);

EXPORT void CopyStringLines(const char *source, char *dest, int lineCount, int capacity);

EXPORT void CopyStringLinesFromEnd(const char *source, char *dest, int lineCount, int capacity);

EXPORT int CopyStringUntil(const char source[], char dest[], char stopPoint, int capacity);

EXPORT void SwapStrings(char *first, char *second, int capacity);


EXPORT int PickRandomIntBetween(int low, int high);

EXPORT float PickRandomFloatBetween(float low, float high);


EXPORT int stackAdd(int input, StackArray *List);

EXPORT int stackPop(StackArray *List);

EXPORT int stackRemove(int input, StackArray *List);

int stackGet(StackArray *List);
