EXPORT FuncResult RunLemonEngine(void);

EXPORT FuncResult StartUpLemonEngine(void);

EXPORT FuncResult CloseGame(RenderFrame *ScreenData);


EXPORT FuncResult CheckResourceData(void);

EXPORT FuncResult InitialiseScreen(RenderFrame *ScreenData, int width, int height, bool Fullscreen);

EXPORT FuncResult CleanUpSDLRenderer(RenderFrame *ScreenData);

EXPORT bool SetWindowIcon(const char fileName[]);

EXPORT bool SetWindowTitle(const char newTitle[]);

EXPORT FuncResult setVsync(bool enabled);


EXPORT World* InitialiseWorld(void);

EXPORT void DestroyWorld(World *GameWorld);

EXPORT FuncResult InitialiseBackGround(BackgroundData *input);


void EngineTiming(void);

EXPORT FuncResult GameTick(World *GameWorld);

EXPORT FuncResult GameFrame(World *GameWorld);

EXPORT FuncResult Render(World *GameWorld, RenderFrame *ScreenData);

EXPORT void RenderEngine(Camera renderCamera, World *GameWorld, SDL_Renderer *Screen);


EXPORT Uint64 TickNumber(void);

EXPORT void SetTickNumber(Uint64 input);

EXPORT Uint64 GetTimeMS(void);

EXPORT float DeltaTime(void);

EXPORT void FPSCounter(World *GameWorld);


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


EXPORT FuncResult ResetCamera(Camera *inputCam);

EXPORT FuncResult SetCameraToHUD(Camera *inputCam);

EXPORT FuncResult setCameraPos(Camera *input, float xPos, float yPos);


EXPORT FuncResult setTickRate(int desiredTickRate);

EXPORT FuncResult setRenderRefreshRate(int desiredRenderRate);

void InitialiseEngineSettings(void);

void InitialiseRenderSettings(void);

void InitialiseTextSettings(void);

void InitialiseDebugSettings(void);


EXPORT FuncResult SetGravity(World *GameWorld, float force, float directionDegrees);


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

EXPORT int CopyString(char dest[], const char source[], int capacity);

EXPORT int StringCat(char dest[], const char attach[], int capacity);

EXPORT void RemoveChar(char string[], char remove, int capacity);

EXPORT bool InvalidCharcter(char input);

EXPORT int CopyStringSafe(char dest[], const char source[], int capacity);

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
