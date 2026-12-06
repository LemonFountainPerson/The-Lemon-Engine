void InitialiseConsole(void);


void InitialiseCustomBindings(CustomBindings *input);

void DeleteCustomBindings(CustomBindings *input);

bool AddCustomBinding(LemonKey key, const char command[], CustomBindings *set);

bool DeleteCustomBinding(LemonKey key, CustomBindings *set);

bool ExecuteCustomBinding(LemonKey key, CustomBindings *set, World *GameWorld);


EXPORT void UpdateConsole(SDL_Window *window, TypedInput *input, World *GameWorld);

void renderConsole(World *GameWorld, SDL_Renderer *Screen);

ConsoleCommand* getConsoleCommand(const char name[]);

ConsoleVariable* GetConsoleVariable(const char name[]);

ConsoleVariable* NewConsoleVariable(const char name[], const char helpString[], ConsoleVariableType valueType, const char value[], ConsoleFlag flags);

int hashConVar(const char name[]);

void SetConsoleVariable(ConsoleVariable *variable, const char value[]);

void SetConVarNamed(const char *name, const char *value);

int ConVarAsInt(ConsoleVariable *variable);

int GetConVarAsInt(const char input[]);

float ConVarAsFloat(ConsoleVariable *variable);

float GetConVarAsFloat(const char input[]);

bool ConVarAsBool(ConsoleVariable *variable);

bool GetConVarAsBool(const char input[]);

const char* ConVarAsString(ConsoleVariable *variable);

const char* GetConVarAsString(const char input[]);

const char* ConVarValueToString(ConsoleVariable *variable, char result[CONVAR_VALUE_LEN]);


void consoleInput(const char inputSource[], World *GameWorld);

void executeCommand(LemonFile input, World *GameWorld);

bool commandIsAllowed(ConsoleFlag input);

void InitialiseConsoleVariables(ConsoleVariableList *list);

void createConsoleCommands(ConsoleCommand commandList[MAX_CONSOLE_COMMANDS]);


void displayObjectInfoConsole(Object *input);



