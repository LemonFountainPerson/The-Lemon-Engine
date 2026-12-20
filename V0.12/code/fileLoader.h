bool openFile(const char path[], LemonFileType type, LemonFile *output);

void closeFile(LemonFile *file);

bool convertTextToFile(LemonFile *file, const char text[]);

int checkFileHeader(LemonFile *file, const char FileType[]);

char swapNybbles(Uint8 input);

void printByte(Uint8 input);

void encodeLEMFileAndSave(const char name[PATH_MAX_LEN]);

void decodeLEMFileAndSave(const char name[PATH_MAX_LEN]);

void decodeLEMFile(char *input, int size);

bool pathHasExtension(const char path[], int length);

bool RemoveInvalidData(char **input, int *sizePtr, bool reallocate);

int logLevel(World *GameWorld);



int loadLevel(int level, World *GameWorld);

int loadPartition(int partID, World *GameWorld);

int loadLevelData(World *GameWorld, LemonFile *file, bool closeFileOnExit);

int saveGame(int saveFile, World *GameWorld);

int saveSettings(int saveFile, World *GameWorld);

int loadSave(int saveFile, World *GameWorld);

int loadSettings(int settingsFile, World *GameWorld);

void writeBooleanPhraseToFile(FILE *fPtr, const char name[], bool trueValue);

void writeConVarsToFile(FILE *fPtr);

bool readConVarFromFile(LemonFile *file);

void writeBindingsToFile(FILE *fPtr);

bool readCustomBindFromFile(LemonFile *file);

void writeGameFlagsToFile(FILE *fPtr);

bool readGameFlagFromFile(LemonFile *file);

int loadSaveData(const char *fileName, World *GameWorld);



EXPORT int ClearLevelData(World *GameWorld);


int loadObject(World *GameWorld, LemonFile *file, int xOffset, int yOffset);

int ReadObjectLoadCommands(LemonFile *file, Object *inputObject, World *GameWorld);

int ApplyObjectLoadCommand(LemonFile *file, char command[MAX_LEN], Object *inputObject, World *GameWorld);

int loadRepeatingObjectLegacy(World *GameWorld, LemonFile *file);

int loadObjectRepeated(World *GameWorld, LemonFile *file);

int loadLevelFlag(char keyword[MAX_LEN], World *GameWorld, LemonFile *file);

Object* loadLogicRelay(World *GameWorld, LemonFile *file);

bool ConditionIsTrue(ConditionalStatement *input, World *GameWorld);

int LoadConditionalStatement(LemonFile *file, ConditionalStatement *input);

bool EvaluateConditionFromFile(World *GameWorld, LemonFile *file);

int loadLevelDataUnderCondition(World *GameWorld, LemonFile *file);

int loadLevelDataBranched(World *GameWorld, LemonFile *file, bool conditionMet);


int WriteStringToFile(char input[], int capacity, FILE *fPtr);

void WriteKeyValueStringToFile(int key, char value[], int valueCapacity, FILE *fPtr);


int copyFileData(void *dest, int bytes, LemonFile *file);

char getNextFileChar(LemonFile *file);

char getFileChar(LemonFile *file);

bool hasNextArgNumber(LemonFile *file);

bool NextArgStartsWith(LemonFile *file, char check);

FuncResult getNextArg(LemonFile *file, char buffer[], int capacity);

int getNextArgInt(LemonFile *file);

bool getNextArgBool(LemonFile *file);

float getNextArgFloat(LemonFile *file);

FuncResult getNextArgCommand(LemonFile *file, char dest[], int capacity);

FuncResult getNextArgGameFlag(LemonFile *file);

bool getNextArgGameEvent(LemonFile *file, GameEvent *newEvent);

Object* getNextArgObject(LemonFile *file, World *GameWorld);

int readIntArgs(LemonFile *file, int argsDest[], int number);

int convertStrToInt(const char str[], int size);


bool EndOfFile(LemonFile *file);

bool AtEndOfLine(LemonFile *file);

int getCurrentLineNumber(LemonFile *file);

int skipCommentInFile(LemonFile *file);

int ConsumeStatementUntil(LemonFile *file, char stopCharacter);

int CopyStatementUntil(LemonFile *file, char dest[], char stopCharacter, int capacity);

int SkipBracketedStatement(LemonFile *file, char start, char end);

int SkipRemainingCondition(LemonFile *file);

int ConsumeStatementUntilNot(LemonFile *file, char goCharacter);

int CountCharsFromFile(LemonFile *file, char input);