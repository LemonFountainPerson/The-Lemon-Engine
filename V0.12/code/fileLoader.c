#include "LemonEngine.h"


static char fileTypeHeaders[FILE_TYPE_COUNT][FILE_HEADER_LENGTH] = { 
	[LEVELDATA_FILE] = "--LEVEL_DATA--",
	[ANIMATION_FILE] = "--ANIMATION--",
	[SAVEDATA_FILE] = "--SAVE_DATA--",
	[CUTSCENE_FILE] = "--CUTSCENE_DATA--",
	[TILESET_FILE] = "--TILESET_DATA--"
};

static char fileTypeRoots[FILE_TYPE_COUNT][32] = { 
	[LEVELDATA_FILE] = LEVELDATA_ROOT,
	[ANIMATION_FILE] = ANIMATION_ROOT,
	[SAVEDATA_FILE] = SAVEDATA_ROOT,
	[CUTSCENE_FILE] = CUTSCENE_ROOT,
	[TILESET_FILE] = ANIMATION_ROOT
};

bool openFile(const char path[], LemonFileType type, LemonFile *output)
{
	if (path == NULL || type >= FILE_TYPE_COUNT || output == NULL)
	{
		return false;
	}

	if (type == FAKE_FILE)
	{
		return convertTextToFile(output, path);
	}

	char searchPath[PATH_MAX_LEN];
	int pathLength = CopyString (searchPath, fileTypeRoots[type], PATH_MAX_LEN);
	pathLength += CopyString (searchPath + pathLength, path, PATH_MAX_LEN - pathLength);

	if (pathLength < PATH_MAX_LEN - 4 && !pathHasExtension(searchPath, pathLength))
	{
		strcpy(searchPath + pathLength, ".lem");
	}

	FILE *fPtr = fopen(searchPath, "rb");

	if (fPtr == NULL)
	{
		putConsoleError("Could not find file '%s' from path: '%s'", path, searchPath);
		return false;
	}

	fseek(fPtr, 0, SEEK_END);
	long filePos = ftell(fPtr);

	if (filePos > LEMON_FILE_MAX_SIZE)
	{
		fclose(fPtr);
		return false;
	}

	char *buffer = calloc(filePos, sizeof(char));
	if (buffer == NULL)
	{
		fclose(fPtr);
		return false;
	}

	
	// decrypt data
	fseek(fPtr, 0, SEEK_SET);
	int size = fread(buffer, sizeof(char), filePos, fPtr);
	fclose(fPtr);

	if (buffer[0] != LEMON_SCRIPT_VERSION[0] && buffer[0] != LEMON_VERSION[0])
	{
		decodeLEMFile(buffer, size);
	}

	RemoveInvalidData(&buffer, &size, true);

	// assign buffer/size here as decoding and remove comments may modify the contents and length of the read data
	output->type = type;
	output->index = 0;
	output->size = size;
	output->loaded = buffer;

	if (checkFileHeader(output, fileTypeHeaders[type]) != LEMON_SUCCESS)
	{
		closeFile(output);
		return false;
	}

	return true;
}

void closeFile(LemonFile *file)
{
    if (file->loaded != NULL)
    {
    	free(file->loaded);
    }

    file->loaded = NULL;
    file->size = 0;
    file->index = 0;

    return;
}

bool convertTextToFile(LemonFile *file, const char text[])
{
	if (file == NULL || file->loaded != NULL || text == NULL)
	{
		return false;
	}

	file->type = FAKE_FILE;

	file->size = strlen(text);

	file->loaded = malloc(file->size * sizeof(char));
	if (file->loaded == NULL)
	{
		return false;
	}

	memcpy(file->loaded, text, file->size);

	file->index = 0;

	return true;
}

int checkFileHeader(LemonFile *file, const char FileType[])
{
	if (file == NULL)
	{
		return MISSING_DATA;
	}

	size_t readData = 0;
	char charBuffer[32] = {0};

	if (DEBUG_MODE)
	{
		getNextArg(file, charBuffer, 32);
		return LEMON_SUCCESS;
	}

	// Read version number
	int LemVerLength = strlen(LEMON_VERSION);
	readData = copyFileData(charBuffer, LemVerLength, file);
	if (readData < LemVerLength)
	{
		return MISSING_DATA;
	}

	charBuffer[LemVerLength] = 0;

	// If header cites the engine version, check that it matches, otherwise it must have the correct LemonScript version
	if (charBuffer[0] == LEMON_VERSION[0])
	{
		if (!StringEquals(charBuffer, LEMON_VERSION))
		{
			putConsole("\nFile load failed: Incompatible version number! Got: %s", charBuffer);
			return INVALID_DATA;
		}
	}
	else
	{
		file->index = 0;

		int FileVerLength = strlen(LEMON_SCRIPT_VERSION);
		readData = copyFileData(charBuffer, FileVerLength, file);
		if (readData < FileVerLength)
		{
			return MISSING_DATA;
		}

		if (!StringEquals(charBuffer, LEMON_VERSION))
		{
			putConsole("\nFile load failed: Incompatible version number! Got: %s", charBuffer);
			return INVALID_DATA;
		}
	}


	// Read data type
	getNextArg(file, charBuffer, FILE_HEADER_LENGTH);

	if (!StringEquals(charBuffer, FileType))
	{
		putConsole("\nFile load failed: This file does not contain expected data type!");
		return INVALID_DATA;
	}

	return LEMON_SUCCESS;
}

char swapNybbles(Uint8 input)
{
	char first = input >> 4;
	char second = input << 4;
	return first | second;
}

void printByte(Uint8 input)
{
	for (int i = 7; i >= 0; i--)
	{
		if ((input >> i) & 0x01)
		{
			printf("1");
		}
		else
		{
			printf("0");
		}
	}

	return;
}

void encodeLEMFileAndSave(const char name[PATH_MAX_LEN])
{
	FILE *file = fopen(name, "rb");
	if (file == NULL)
	{
		return;
	}

	fseek(file, 0, SEEK_END);
	long size = ftell(file);

	fclose(file);
	file = fopen(name, "rb+");

	if (file == NULL)
	{
		return;
	}

	int readData = 0;
	Uint8 data[8];
	Uint8 prev = 0;
	long pos;

	while(size > 0)
	{
		pos = ftell(file);
		fseek(file, pos, SEEK_SET);		// prevents bug where fread reads from same place despite file cursor moving
		readData = fread(data, 1, 8, file);
		if (readData < 1)
		{
			fclose(file);
			return;
		}

		for (int i = 0; i < readData; i++)
		{
			data[i] = swapNybbles(data[i] + prev) ^ 0x80;
			prev = data[i] + 3;
		}

		fseek(file, pos, SEEK_SET);
		fwrite(data, 1, readData, file);
		size -= readData;
	}

	fclose(file);

	return;
}


void decodeLEMFileAndSave(const char name[PATH_MAX_LEN])
{
	FILE *file = fopen(name, "rb");
	if (file == NULL)
	{
		return;
	}

	fseek(file, 0, SEEK_END);
	long size = ftell(file);

	fclose(file);
	file = fopen(name, "rb+");

	if (file == NULL)
	{
		return;
	}

	int readData = 0;
	Uint8 data[8];
	long pos;
	Uint8 prev = 0;

	while(size > 0)
	{
		pos = ftell(file);
		fseek(file, pos, SEEK_SET);		// prevents bug where fread reads from same place despite file cursor moving
		readData = fread(data, 1, 8, file);
		if (readData < 1)
		{
			fclose(file);
			return;
		}

		for (int i = 0; i < readData; i++)
		{
			Uint8 prevTemp = data[i];
			data[i] = swapNybbles(data[i] ^ 0x80) - prev;
			prev = prevTemp + 3;
		}

		fseek(file, pos, SEEK_SET);
		fwrite(data, 1, readData, file);
		size -= readData;
	}

	fclose(file);

	return;
}

void decodeLEMFile(char *input, int size)
{
	if (input == NULL || size < 1)
	{
		return;
	}

	int pos = 0;
	char prev = 0;

	while(pos < size)
	{
		char prevTemp = input[pos];
		input[pos] = swapNybbles(input[pos] ^ 0x80) - prev;
		prev = prevTemp + 3;
		pos++;
	}

	return;
}

bool pathHasExtension(const char path[], int length)
{
	int i = 1;
	while (length - i > 0 && i < EXTENSION_LENGTH)
	{
		if (path[length - i] == '.')
		{
			return true;
		}
		i++;
	}

	return false;
}

bool RemoveInvalidData(char **inputPtr, int *sizePtr, bool reallocate)
{
	if (inputPtr == NULL || *inputPtr == NULL || sizePtr == NULL || *sizePtr < 1)
	{
		return false;
	}

	int oldIndex = 0;
	int newIndex = 0;
	int size = *sizePtr;
	char *input = *inputPtr;

	// skip first line as it contains the header
	while (oldIndex < size && input[oldIndex] != '\n')
	{
		oldIndex++;
		newIndex++;
	}

	while (oldIndex < size)
	{
		if (input[oldIndex] == '#')
		{
			while (oldIndex < size && input[oldIndex] != '\n')
			{
				oldIndex++;
			}
		}

		if (InvalidCharcter(input[oldIndex]))	// replace any invalid characters with space
		{
			input[newIndex] = ' ';
		}
		else
		{
			input[newIndex] = input[oldIndex];
		}
		
		newIndex++;
		oldIndex++;
	}

	*sizePtr = newIndex;

	if (reallocate)
	{
		char *reallocated = realloc(input, newIndex * sizeof(char));

		if (reallocated != NULL)
		{
			*inputPtr = reallocated;
		}
	}

	return true;
}

int logLevel(World *GameWorld)
{
	char path[PATH_MAX_LEN];
	snprintf(path, PATH_MAX_LEN, "%sLevel%dLOG.txt", LEVELDATA_ROOT, GameWorld->level);

	FILE *fPtr = fopen(path, "wb");

	if (fPtr == NULL)
	{
		putConsole("\nCould not save level %d", GameWorld->level);
		return LEMON_ERROR;
	}

	char Header[32];
	snprintf(Header, 32, "%s--LOG_DATA--\n", LEMON_VERSION);

	fwrite(Header, sizeof(char), strlen(Header), fPtr);


	Object *currentObject = GameWorld->ObjectList.firstObject;
	PhysicsBox *currentBox;

	while (currentObject != NULL)
	{
		switch(currentObject->ObjectID)
		{
			case LEVEL_FLAG_OBJ:
				fwrite("LVFLAG: ", sizeof(char), 8, fPtr);
				break;

			default:
				fwrite("OBJECT: ", sizeof(char), 8, fPtr);
				break;
		}

		char buffer[MAX_LEN] = {0};

		snprintf(buffer, MAX_LEN, "%s, ", getObjectIDName(currentObject->ObjectID));
		fwrite(buffer, sizeof(char), strlen(buffer), fPtr);

		currentBox = getBox(currentObject);
		snprintf(buffer, MAX_LEN, "%.2f, %.2f", currentBox->xPos, currentBox->yPos);
		fwrite(buffer, sizeof(char), strlen(buffer), fPtr);

		if (currentObject->name[0] != '\0')
		{
			snprintf(buffer, MAX_LEN, "    { SetName: %s }", currentObject->name);
			fwrite(buffer, sizeof(char), strlen(buffer), fPtr);
		}
	
		snprintf(buffer, MAX_LEN, "    # Size: %.2f %.2f", currentBox->xSize, currentBox->ySize);
		fwrite(buffer, sizeof(char), strlen(buffer), fPtr);

		snprintf(buffer, MAX_LEN, "    Args: %d %d %d %d", currentObject->arg1, currentObject->arg2, currentObject->arg3, currentObject->arg4);
		fwrite(buffer, sizeof(char), strlen(buffer), fPtr);

		fwrite("\n\n", sizeof(char), 2, fPtr);

		currentObject = currentObject->nextObject;
	}

	fwrite("ENDFILE", sizeof(char), 8, fPtr);

	fclose(fPtr);

	return LEMON_SUCCESS;
}



int loadLevel(int level, World *GameWorld)
{
	if (GameWorld == NULL || level < 0)
	{
		return MISSING_DATA;
	}

	// load file
	char fileName[20] = {0};
	snprintf(fileName, 20, "Level%d", level);

	LemonFile levelFile;
	bool success = openFile(fileName, LEVELDATA_FILE, &levelFile);

	if (!success)
	{
		putConsoleError("Couldn't find file for Level %d", level);
		return INVALID_DATA;
	}

	// Erase existing data
	GameWorld->GameState = LOADING;
	ClearLevelData(GameWorld);
    GameWorld->level = level;

	// load data
	if (loadLevelData(GameWorld, &levelFile, true) == INVALID_DATA)
	{
		putConsoleError("\nFailed to load level %d", level);
        GameWorld->GameState = ENCOUNTERED_FATAL_ERROR;
		return LEMON_ERROR;
	}

	GameWorld->GameState = GAMEPLAY;

	return LEMON_SUCCESS;
}


int loadPartition(int partID, World *GameWorld)
{
	if (GameWorld == NULL)
	{
		return MISSING_DATA;
	}

	if (partID < 0)
	{
		return INVALID_DATA;
	}


	// load file
	char fileName[MAX_LEN] = {0};
	snprintf(fileName, MAX_LEN, "Level%d_Part%d", GameWorld->level, partID);

	LemonFile file;
	bool success = openFile(fileName, LEVELDATA_FILE, &file);

	if (!success)
	{
		return INVALID_DATA;
	}

	// load data
	if (loadLevelData(GameWorld, &file, true) == INVALID_DATA)
	{
		return LEMON_ERROR;
	}

	return LEMON_SUCCESS;
}


int loadLevelData(World *GameWorld, LemonFile *file, bool closeFileOnExit)
{
	char buffer[MAX_LEN] = {0};
	int i = 2000;
	int returnMsg = LEMON_SUCCESS;

	while (i > 0 && !EndOfFile(file) && returnMsg == LEMON_SUCCESS)
	{
		returnMsg = getNextArg(file, buffer, MAX_LEN);
		StringToLower(buffer, MAX_LEN);

		if (strcmp(buffer, "{") == 0)
		{
			i++;			// i is decremented as this is not an instruction, only a start of another block, so 
		}
		else if (strcmp(buffer, "}") == 0)
		{
			i = 0;
		}
		else if (strcmp(buffer, "repeat:") == 0)
		{
			loadObjectRepeated(GameWorld, file);
		}
		else if (strcmp(buffer, "object:") == 0)
		{
			loadObject(GameWorld, file, 0, 0);
		}	
		else if (strcmp(buffer, "loadif:") == 0 || strcmp(buffer, "if:") == 0)
		{
			loadLevelDataUnderCondition(GameWorld, file);
		}
		else if (!strcmp(buffer, "preset:"))
		{
			getNextArg(file, buffer, MAX_LEN);
			LemonFile preset;
			if (openFile(buffer, LEVELDATA_FILE, &preset))
			{
				loadLevelData(GameWorld, &preset, true);
			}
		}
		else
		{
			if (loadLevelFlag(buffer, GameWorld, file) != LEMON_SUCCESS)
			{
				i = 0;
			}
		}
		
		i--;
	}

	if (closeFileOnExit)
	{
		closeFile(file);
	}

	updateObjectsState(&GameWorld->ObjectList, GameWorld);

	return returnMsg;
}


int saveGame(int saveFile, World *GameWorld)
{
	char path[PATH_MAX_LEN] = {0};
	snprintf(path, PATH_MAX_LEN, "%sSaveFile%d.lem", SAVEDATA_ROOT, saveFile);
	FILE *fPtr = fopen(path, "wb+");

	if (fPtr == NULL)
	{
		return INVALID_DATA;
	}

	// write header
	fwrite(LEMON_VERSION, sizeof(char), strlen(LEMON_VERSION), fPtr);

	char *header = fileTypeHeaders[SAVEDATA_FILE];
	fwrite(header, sizeof(char), strlen(header), fPtr);

	char buffer[MAX_LEN] = {0};

	snprintf(buffer, MAX_LEN, "\nLevel: %d\n", GameWorld->level);
	fwrite(buffer, sizeof(char), strlen(buffer), fPtr);

	writeGameFlagsToFile(fPtr);

	fwrite("ENDFILE", sizeof(char), 7, fPtr);

	fclose(fPtr);

	return LEMON_SUCCESS;
}

int saveSettings(int saveFile, World *GameWorld)
{
	char path[PATH_MAX_LEN] = {0};
	snprintf(path, PATH_MAX_LEN, "%sSettingsFile%d.lem", SAVEDATA_ROOT, saveFile);
	FILE *fPtr = fopen(path, "wb+");

	if (fPtr == NULL)
	{
		return INVALID_DATA;
	}

	// write header
	fwrite(LEMON_VERSION, sizeof(char), strlen(LEMON_VERSION), fPtr);

	char *header = fileTypeHeaders[SAVEDATA_FILE];
	fwrite(header, sizeof(char), strlen(header), fPtr);

	char buffer[200] = {0};

	snprintf(buffer, 200, "\nUserName: \"%s\"\n", getMyUsername());
	fwrite(buffer, sizeof(char), strlen(buffer), fPtr);

	snprintf(buffer, 200, "Resolution: %d %d\n", ScreenData.screenWidth, ScreenData.screenHeight);
	fwrite(buffer, sizeof(char), strlen(buffer), fPtr);

	writeBooleanPhraseToFile(fPtr, "Fullscreen", ScreenData.Fullscreen);

	fwrite("RenderSettings: {", sizeof(char), 17, fPtr);
	fwrite(&RenderSettings, sizeof(RenderConfig), 1, fPtr);
	fwrite("}\n", sizeof(char), 2, fPtr);

	snprintf(buffer, 200, "DefaultTextSize: %f\n", TextSettings.defaultTextPointSize);
	fwrite(buffer, sizeof(char), strlen(buffer), fPtr);

	snprintf(buffer, 200, "DefaultFont: \"%s\"\n", TextSettings.defaultFont);
	fwrite(buffer, sizeof(char), strlen(buffer), fPtr);

	writeConVarsToFile(fPtr);

	writeBindingsToFile(fPtr);

	fwrite("ENDFILE", sizeof(char), 8, fPtr);

	fclose(fPtr);

	return LEMON_SUCCESS;
}

int loadSave(int saveFile, World *GameWorld)
{
	if (GameWorld == NULL)
	{
		return MISSING_DATA;
	}

	char fileName[MAX_LEN] = {0};
	snprintf(fileName, MAX_LEN, "SaveFile%d", saveFile);

	return loadSaveData(fileName, GameWorld);
}

int loadSettings(int settingsFile, World *GameWorld)
{
	if (GameWorld == NULL)
	{
		return MISSING_DATA;
	}

	char fileName[MAX_LEN] = {0};
	snprintf(fileName, MAX_LEN, "SettingsFile%d", settingsFile);

	return loadSaveData(fileName, GameWorld);
}


void writeBooleanPhraseToFile(FILE *fPtr, const char name[], bool trueValue)
{
	char buffer[MAX_LEN] = {0};

	if (trueValue)
	{
		snprintf(buffer, MAX_LEN, "%s: true\n", name);
	}
	else
	{
		snprintf(buffer, MAX_LEN, "%s: false\n", name);
	}
	
	fwrite(buffer, sizeof(char), strlen(buffer), fPtr);

	return;
}

void writeConVarsToFile(FILE *fPtr)
{
	fwrite("\nConsoleVariables \n{\n", sizeof(char), 21, fPtr);

	ConsoleVariable *list = DebugSettings.variableList.variables;
	int *indices = DebugSettings.variableList.indices;

	char string[CONVAR_VALUE_LEN + MAX_LEN + 4] = {0};
	char varValue[CONVAR_VALUE_LEN] = {0};

	for (int i = 0; i < MAX_CONSOLE_VARIABLES && indices[i] >= 0; i++)
	{
		int varIndex = indices[i];
		if ((list[varIndex].flags & CONFLAG_PROTECTED) == 0)
		{
			ConVarValueToString(&list[varIndex], varValue);
			snprintf(string, CONVAR_VALUE_LEN + MAX_LEN + 4, "	%s: %s\n", list[varIndex].name, varValue);
			fwrite(string, sizeof(char), strlen(string), fPtr);
		}
	}

	fwrite("}\n\n", sizeof(char), 3, fPtr);

	return;
}

bool readConVarFromFile(LemonFile *file)
{
	char varName[MAX_LEN] = {0};
	char conValue[CONVAR_VALUE_LEN] = {0};

	getNextArg(file, varName, MAX_LEN);

	if (!NextArgStartsWith(file, ':'))
	{
		return false;
	}

	ConsumeStatementUntil(file, ':');

	getNextArg(file, conValue, CONVAR_VALUE_LEN);

	SetConVarNamed(varName, conValue);

	return true;
}


void writeBindingsToFile(FILE *fPtr)
{
	if (DebugSettings.bindings.count < 1)
	{
		return;
	}

	fwrite("\nCustomBindings \n{\n", sizeof(char), 19, fPtr);

	CustomBinding *bind = DebugSettings.bindings.first;
	while(bind != NULL)
	{
		WriteKeyValueStringToFile(bind->key, bind->command, MESSAGE_LENGTH, fPtr);

		bind = bind->next;
	}

	fwrite("}\n\n", sizeof(char), 3, fPtr);

	return;
}

bool readCustomBindFromFile(LemonFile *file)
{
	char command[MESSAGE_LENGTH] = {0};

	int key = getNextArgInt(file);

	if (!NextArgStartsWith(file, ':'))
	{
		return false;
	}

	ConsumeStatementUntil(file, ':');
	getNextArgCommand(file, command, MESSAGE_LENGTH);

	AddCustomBinding(key, command, &DebugSettings.bindings);

	return true;
}

void writeGameFlagsToFile(FILE *fPtr)
{
	fwrite("\nGameFlags \n{\n", sizeof(char), 14, fPtr);
	char string[MAX_LEN * 2] = {0};
	char value[MAX_LEN] = {0};
	for (int i = 0; i < GAME_FLAG_COUNT; i++)
	{
		if (GameFlags[i].name[0] != '\0')
		{
			strcpy(string, "	\"");
			StringCat(string, GameFlags[i].name, MAX_LEN * 2);
			StringCat(string, "\": ", MAX_LEN * 2);
			snprintf(value, MAX_LEN, "%d\n", GameFlags[i].value);
			int length = StringCat(string, value, MAX_LEN * 2);
			fwrite(string, sizeof(char), length, fPtr);
		}
	}
	fwrite("}\n\n", sizeof(char), 3, fPtr);

	return;
}

bool readGameFlagFromFile(LemonFile *file)
{
	char flagName[MAX_LEN] = {0};
	getNextArg(file, flagName, MAX_LEN);
	int index = GetGameFlag(flagName);

	if (!NextArgStartsWith(file, ':'))
	{
		return false;
	}

	ConsumeStatementUntil(file, ':');

	if (!hasNextArgNumber(file))
	{
		return false;
	}

	int flagValue = getNextArgInt(file);
	if (index >= 0)
	{
		GameFlags[index].value = flagValue;
	}
	else
	{
		AddGameFlag(flagName, flagValue);
	}

	return true;
}

int loadSaveData(const char *fileName, World *GameWorld)
{
	if (Networking.connectMode != OFFLINE)
	{
		putConsoleError("Cannot load save data while online!");
		return LEMON_ERROR;
	}

	LemonFile file;
	bool success = openFile(fileName, SAVEDATA_FILE, &file);

	if (!success)
	{
		return INVALID_DATA;
	}

	char readPhrase[MAX_LEN] = {0};
	while (!EndOfFile(&file))
	{
		getNextArg(&file, readPhrase, MAX_LEN);

		if (!strcmp(readPhrase, "Fullscreen:"))
		{
			getNextArg(&file, readPhrase, MAX_LEN);
			StringToUpper(readPhrase, MAX_LEN);

			if (!strcmp(readPhrase, "TRUE") || !strcmp(readPhrase, "YES"))
			{
				enableFullscreen(GameWorld);
			}
			else if (!strcmp(readPhrase, "EXPAND") || !strcmp(readPhrase, "TRUE/EXPAND"))
			{
				enableFullscreenScaled(GameWorld);
			}
			else if (!strcmp(readPhrase, "FALSE") || !strcmp(readPhrase, "NO"))
			{
				disableFullscreen(GameWorld);
			}
		}
		else if (!strcmp(readPhrase, "Resolution:"))
		{
			int width = getNextArgInt(&file);
			int height = getNextArgInt(&file);

			changeScreenSize(width, height, GameWorld);
		}
		else if (StringEquals(readPhrase, "RenderSettings:"))
		{
			ConsumeStatementUntil(&file, '{');
			copyFileData(&RenderSettings, sizeof(RenderConfig), &file);
			ConsumeStatementUntil(&file, '}');

			if (RenderSettings.RenderDelta > NS_PER_SECOND)	// most likely garbage data
			{
				InitialiseRenderSettings();

				putConsoleError("Save data contains corrupted data!");
				closeFile(&file);
				return LEMON_ERROR;
			}
		}
		else if (!strcmp(readPhrase, "GameFlags") && NextArgStartsWith(&file, '{'))
		{
			ConsumeStatementUntil(&file, '{');

			int i = 0;
			while (!NextArgStartsWith(&file, '}') && i < GAME_FLAG_COUNT && !EndOfFile(&file))
			{
				i++;
				readGameFlagFromFile(&file);
			}

			ConsumeStatementUntil(&file, '}');
		}
		else if (!strcmp(readPhrase, "ConsoleVariables") && NextArgStartsWith(&file, '{'))
		{
			ConsumeStatementUntil(&file, '{');

			while (!NextArgStartsWith(&file, '}') && !EndOfFile(&file))
			{
				readConVarFromFile(&file);
			}

			ConsumeStatementUntil(&file, '}');
		}
		else if (!strcmp(readPhrase, "CustomBindings") && NextArgStartsWith(&file, '{'))
		{
			ConsumeStatementUntil(&file, '{');

			while (!NextArgStartsWith(&file, '}') && !EndOfFile(&file))
			{
				readCustomBindFromFile(&file);
			}

			ConsumeStatementUntil(&file, '}');
		}
		else if (!strcmp(readPhrase, "Level:"))
		{
			SwitchLevel(getNextArgInt(&file), GameWorld);
		}	
		else if (!strcmp(readPhrase, "DefaultTextSize:"))
		{
			TextSettings.defaultTextPointSize = getNextArgFloat(&file);
			if (TextSettings.defaultTextPointSize < 1.0)
			{
				TextSettings.defaultTextPointSize = 44.0;
			}
		}
		else if (!strcmp(readPhrase, "DefaultFont:"))
		{
			getNextArg(&file, TextSettings.defaultFont, FONT_FILE_NAME_MAX);
		}
		else if (StringEquals(readPhrase, "UserName:"))
		{
			getNextArg(&file, readPhrase, MAX_LEN);
			setMyUsername(readPhrase);
		}
		else
		{
			putConsoleError("Unrecognised SaveData instruction: %s", readPhrase);
			closeFile(&file);

			return INVALID_DATA;
		}
	}

	closeFile(&file);

	return LEMON_SUCCESS;
} 


void LoadConditionValue(ConditionValue *input, LemonFile *file)
{
	if (hasNextArgNumber(file))
	{
		input->type = CONDITION_NUMBER;
		char number[NUMBER_MAX_LEN] = {0};
		getNextArg(file, number, NUMBER_MAX_LEN);

		if (StringContains(number, '.'))
		{	
			input->dataType = COND_DATA_FLOAT;
			input->argument.fNumber = atof(number);
		}
		else
		{
			input->dataType = COND_DATA_INT;
			input->argument.iNumber = atoi(number);
		}
	}
	else
	{
		input->dataType = COND_DATA_NONE;

		char keyword[MAX_LEN] = {0};
		getNextArg(file, keyword, MAX_LEN);

		if (!NextArgStartsWith(file, '('))
		{
			return;
		}

		ConsumeStatementUntil(file, '(');

		ConditionArg *arg = &input->argument;
		ClearObjectReference(&arg->objectRef.cache);
		
		if (StringEquals(keyword, "GameFlag"))
		{
			getNextArg(file, arg->gameFlag, MAX_LEN);
			input->type = CONDITION_GAMEFLAG;
			input->dataType = COND_DATA_INT;
		}
		else if (StringEquals(keyword, "CurrentLevel"))
		{
			input->type = CONDITION_CURRENT_LEVEL;
			input->dataType = COND_DATA_INT;
		}
		else if (StringEquals(keyword, "GameFlag.Exists"))
		{
			getNextArg(file, arg->gameFlag, MAX_LEN);
			input->type = CONDITION_GAMEFLAG_EXISTS;
			input->dataType = COND_DATA_INT;
		}
		else if (StringEquals(keyword, "Object.Health"))
		{
			getNextArg(file, arg->objectRef.name, OBJECT_NAME_LENGTH);
			input->type = CONDITION_OBJECT_HEALTH;
			input->dataType = COND_DATA_INT;
		}
		else if (StringEquals(keyword, "Object.XPos"))
		{
			getNextArg(file, arg->objectRef.name, OBJECT_NAME_LENGTH);
			input->type = CONDITION_OBJECT_XPOS;
			input->dataType = COND_DATA_FLOAT;
		}
		else if (StringEquals(keyword, "Object.YPos"))
		{
			getNextArg(file, arg->objectRef.name, OBJECT_NAME_LENGTH);
			input->type = CONDITION_OBJECT_YPOS;
			input->dataType = COND_DATA_FLOAT;
		}
		else if (StringEquals(keyword, "Object.Exists"))
		{
			getNextArg(file, arg->objectRef.name, OBJECT_NAME_LENGTH);
			input->type = CONDITION_OBJECT_EXISTS;
			input->dataType = COND_DATA_INT;
		}
		else if (StringEquals(keyword, "Object.DoesntExist"))
		{
			getNextArg(file, arg->objectRef.name, OBJECT_NAME_LENGTH);
			input->type = CONDITION_OBJECT_DOESNT_EXIST;
			input->dataType = COND_DATA_INT;
		}
		else if (StringEquals(keyword, "CurrentTick"))
		{
			input->type = CONDITION_CURRENT_TICK;
			input->dataType = COND_DATA_INT;
		}

		file->index--;
		ConsumeStatementUntil(file, ')');
	}

	return;
}

Object* FindObjectFromConditionValue(ConditionValue *input, World *GameWorld)
{
	return FindObjectWithCache(&input->argument.objectRef, GameWorld);
}

int getIntConditionValue(ConditionValue *input, World *GameWorld)
{
	switch (input->type)
	{
	case CONDITION_GAMEFLAG:
		{
			return CheckGameFlag(input->argument.gameFlag);
		} break;

	case CONDITION_GAMEFLAG_EXISTS:
		{
			if (GetGameFlag(input->argument.gameFlag) != -1)
			{
				return 1;
			}
			else
			{
				return 0;
			}
		} break;

	case CONDITION_CURRENT_LEVEL:
		{
			return GameWorld->level;
		} break;

	case CONDITION_OBJECT_EXISTS:
		{
			if (FindObjectFromConditionValue(input, GameWorld) != NULL)
			{
				return 1;
			}
			else
			{
				return 0;
			}
		} break;

	case CONDITION_OBJECT_DOESNT_EXIST:
		{
			if (FindObjectFromConditionValue(input, GameWorld) != NULL)
			{
				return 0;
			}
			else
			{
				return 1;
			}
		} break;

	case CONDITION_OBJECT_HEALTH:
		{
			Object *obj = FindObjectFromConditionValue(input, GameWorld);

			if (obj != NULL)
			{
				return GetCurrentHealth(obj, GameWorld);
			}
		} break;

	case CONDITION_CURRENT_TICK:
		return (int)TickNumber();	// truncation may cause issues
	
	// assume CONDITION_NUMBER
	default:
		return input->argument.iNumber;
	}

	return 0;
}


float getFloatConditionValue(ConditionValue *input, World *GameWorld)
{
	switch (input->type)
	{
	case CONDITION_OBJECT_XPOS:
		{
			Object *obj = FindObjectFromConditionValue(input, GameWorld);

			if (obj != NULL)
			{
				return obj->ObjectBox.xPos;
			}
		} break;

	case CONDITION_OBJECT_YPOS:
		{
			Object *obj = FindObjectFromConditionValue(input, GameWorld);

			if (obj != NULL)
			{
				return obj->ObjectBox.yPos;
			}
		} break;

		// assume CONDITION_NUMBER
	default:
		return input->argument.fNumber;
	}

	return 0.0;
}

bool CompareIntConditionValues(int leftValue, int rightValue, ComparisonType expression)
{
	if (expression == COMPARE_EQUALS)
	{
		return (leftValue == rightValue);
	}
	else if (expression == COMPARE_GREATER_THAN)
	{
		return (leftValue > rightValue);
	}
	else if (expression == COMPARE_GREATER_THAN_EQUALS)
	{
		return (leftValue >= rightValue);
	}
	else if (expression == COMPARE_LESS_THAN)
	{
		return (leftValue < rightValue);
	}
	else if (expression == COMPARE_LESS_THAN_EQUALS)
	{
		return (leftValue <= rightValue);
	}
	else if (expression == COMPARE_NOT_EQUALS)
	{
		return (leftValue != rightValue);
	}

	return false;
}

bool CompareFloatConditionValues(float leftValue, float rightValue, ComparisonType expression)
{
	if (expression == COMPARE_EQUALS)
	{
		return (leftValue == rightValue);
	}
	else if (expression == COMPARE_GREATER_THAN)
	{
		return (leftValue > rightValue);
	}
	else if (expression == COMPARE_GREATER_THAN_EQUALS)
	{
		return (leftValue >= rightValue);
	}
	else if (expression == COMPARE_LESS_THAN)
	{
		return (leftValue < rightValue);
	}
	else if (expression == COMPARE_LESS_THAN_EQUALS)
	{
		return (leftValue <= rightValue);
	}
	else if (expression == COMPARE_NOT_EQUALS)
	{
		return (leftValue != rightValue);
	}

	return false;
}

bool ConditionIsTrue(ConditionalStatement *input, World *GameWorld)
{
	if (input == NULL)
	{
		return false;
	}

	ConditionDataType leftDataType = input->leftSide.dataType;
	ConditionDataType rightDataType = input->rightSide.dataType;

	if (leftDataType == COND_DATA_NONE) // failed to load/create condition
	{
		return false;
	}

	if (rightDataType == COND_DATA_NONE)
	{
		// this is a singleton boolean
		return (getIntConditionValue(&input->leftSide, GameWorld) != 0);
	}

	if (leftDataType == COND_DATA_INT && rightDataType == COND_DATA_INT)
	{
		int left = getIntConditionValue(&input->leftSide, GameWorld);
		int right = getIntConditionValue(&input->rightSide, GameWorld);

		return CompareIntConditionValues(left, right, input->expression);
	}

	float left, right;

	if (leftDataType == COND_DATA_INT)
	{
		left = (float)getIntConditionValue(&input->leftSide, GameWorld);
		right = getFloatConditionValue(&input->rightSide, GameWorld);
	}
	else if (rightDataType == COND_DATA_INT)
	{
		left = getFloatConditionValue(&input->leftSide, GameWorld);
		right = (float)getIntConditionValue(&input->rightSide, GameWorld);
	}
	else
	{
		left = getFloatConditionValue(&input->leftSide, GameWorld);
		right = getFloatConditionValue(&input->rightSide, GameWorld);
	}

	return CompareFloatConditionValues(left, right, input->expression);	
}

int LoadConditionalStatement(LemonFile *file, ConditionalStatement *input)
{
	char expression[3] = {0};
	getNextArg(file, expression, 3);
	if (expression[0] != '(')
	{
		return INVALID_DATA;
	}

	LoadConditionValue(&input->leftSide, file);

	getNextArg(file, expression, 3);

	// initialise right side arg; if condition has one argument then it is a simple boolean
	if (expression[0] == ')')
	{
		// single argument condition
		input->rightSide.dataType = COND_DATA_NONE;

		return LEMON_SUCCESS;
	}

	if (StringEquals(expression, "!="))
	{
		input->expression = COMPARE_NOT_EQUALS;
	}
	else if (StringEquals(expression, ">"))
	{
		input->expression = COMPARE_GREATER_THAN;
	}
	else if (StringEquals(expression, ">="))
	{
		input->expression = COMPARE_GREATER_THAN_EQUALS;
	}
	else if (StringEquals(expression, "<"))
	{
		input->expression = COMPARE_LESS_THAN;
	}
	else if (StringEquals(expression, "<="))
	{
		input->expression = COMPARE_LESS_THAN_EQUALS;
	}
	else if (expression[0] == '=')
	{
		input->expression = COMPARE_EQUALS;
	}
	else
	{
		input->expression = COMPARE_UNDEFINED;
	}

	LoadConditionValue(&input->rightSide, file);

	getNextArg(file, expression, 3);
	if (expression[0] != ')')
	{
		file->index--;
		return INVALID_DATA;
	}

	return LEMON_SUCCESS;
}

bool EvaluateConditionFromFile(World *GameWorld, LemonFile *file)
{
	int braceCount = CountCharsFromFile(file, '(');

	bool condition;												// (true or true) and (false or true)
	if (braceCount > 1)
	{
		// indented statement
		ConsumeStatementUntil(file, '(');
		condition = EvaluateConditionFromFile(GameWorld, file);
		ConsumeStatementUntil(file, ')');
	}
	else
	{
		ConditionalStatement Statement = {0};
		LoadConditionalStatement(file, &Statement);
		condition = ConditionIsTrue(&Statement, GameWorld);
	}

	char expression[MAX_LEN];
	int filePos = file->index;
	getNextArg(file, expression, MAX_LEN);
	
	if (expression[0] == '{' || expression[0] == ')' || expression[0] == '\0')
	{
		file->index = filePos;
		return condition;
	}

	if (StringEquals(expression, "and"))
	{
		if (!condition)
		{
			SkipRemainingCondition(file);
			return false;
		}
		else
		{
			return EvaluateConditionFromFile(GameWorld, file);
		}
	}
	else if (StringEquals(expression, "or"))
	{
		if (condition)
		{
			SkipRemainingCondition(file);
			return true;
		}
		else
		{
			return EvaluateConditionFromFile(GameWorld, file);
		}
	}
	else
	{
		SkipBracketedStatement(file, '{', '}');
		putConsoleError("Line %d: Unknown expression after conditional Statement", getCurrentLineNumber(file));
	}

	return false;
}

int loadLevelDataUnderCondition(World *GameWorld, LemonFile *file)
{
	bool condition = EvaluateConditionFromFile(GameWorld, file);

	loadLevelDataBranched(GameWorld, file, condition);

	return LEMON_SUCCESS;
}

int loadLevelDataBranched(World *GameWorld, LemonFile *file, bool conditionMet)
{
	if (conditionMet)
	{
		ConsumeStatementUntil(file, '{');
		loadLevelData(GameWorld, file, false);
	}
	else
	{
		SkipBracketedStatement(file, '{', '}');
	}

	// check for else branch
	int filePosition = file->index;
	char nextString[MAX_LEN] = {0};
	getNextArg(file, nextString, MAX_LEN);
	StringToUpper(nextString, MAX_LEN);

	if (!StringEquals(nextString, "ELSE"))
	{
		file->index = filePosition;
		return LEMON_SUCCESS;
	}

	if (!NextArgStartsWith(file, '{'))
	{
		return LEMON_SUCCESS;
	}

	if (!conditionMet)
	{
		ConsumeStatementUntil(file, '{');
		loadLevelData(GameWorld, file, false);
	}
	else
	{
		ConsumeStatementUntil(file, '}');
	}
	
	return LEMON_SUCCESS;
}



int ClearLevelData(World *GameWorld)
{
	if (GameWorld == NULL)
	{
		return MISSING_DATA;
	}

	if (GameWorld->GamePaused == 1)
	{
		ResumeGame(GameWorld);
	}

	GameWorld->GameState = LOADING;

	EndCutscene(GameWorld);

	ClearBSPTree(&GameWorld->ObjectList.staticGeometry);
	deleteLevelObjects(&GameWorld->ObjectList);

	ClearObjectRenderQueue(&GameWorld->ObjectList);
	deleteExcessSpriteSets(&GameWorld->ObjectList, EngineSettings.PreservedSpriteSets);

	ResetCamera(&GameWorld->MainCamera);

	GameWorld->GameState = GAMEPLAY;

	return LEMON_SUCCESS;
}


Object* loadGameEventTrigger(LemonFile *file, World *GameWorld)
{
	Object *trigger = AddObject(GameWorld, LEVEL_FLAG_OBJ, 0, 0, GAME_EVENT_TRIGGER, 0, 0);

	if (trigger == NULL)
	{
		return NULL;
	}
	
	GameEvent *objectEvent = addObjectEvent(trigger, GameWorld);

	if (objectEvent == NULL)
	{
		MarkObjectForDeletion(trigger);
		return NULL;
	}

	bool triggerOnce = getNextArgGameEvent(file, objectEvent);	// returns whether the event is triggerOnce or not
	ObjectEventTriggerOnce(trigger, triggerOnce, GameWorld);

	ReadObjectLoadCommands(file, trigger, GameWorld);

	int filePos = file->index;
	char arrowCheck[3] = {0};
	getNextArg(file, arrowCheck, 3);

	if (StringEquals(arrowCheck, "->"))
	{
		trigger->Parent = loadGameEventTrigger(file, GameWorld);

		if (trigger->Parent != NULL)
		{
			trigger->Parent->State = STATIC_STATE;
		}
	}
	else
	{
		file->index = filePos;
	}

	return trigger;
}

int loadLevelFlag(char keyword[MAX_LEN], World *GameWorld, LemonFile *file)
{
	char buffer[MAX_LEN] = {0};

	if (StringEquals(keyword, "lvflag:"))	// for backwards compatibility (may be removed)
	{
		getNextArg(file, keyword, MAX_LEN);
		StringToLower(keyword, MAX_LEN);
	}
	else
	{
		RemoveChar(keyword, ':', MAX_LEN);
	}

	// Flag Decoded
	if (strcmp(keyword, "setbg") == 0)
	{
		int args[3] = {0};

		readIntArgs(file, args, 2);
	
		SwitchBackGroundSprite(args[0], args[1], &GameWorld->WorldBackground);
	}
	else if (strcmp(keyword, "setbgtrigger") == 0)
	{
		float xPos = getNextArgFloat(file);
		float yPos = getNextArgFloat(file);
		int args[4] = {0};

		readIntArgs(file, args, 4);

		Object *trigger = AddObject(GameWorld, LEVEL_FLAG_OBJ, xPos, yPos, SET_BACKGROUND_TRIGGER, args[2], args[3]);
		SetSize(trigger, args[0], args[1]);
	}
	else if (strcmp(keyword, "startcutscene") == 0)
	{
		getNextArg(file, buffer, MAX_LEN);
		PlayCutscene(buffer, GameWorld);
	}
	else if (strcmp(keyword, "cutscenetrigger") == 0)
	{
		float xPos = getNextArgFloat(file);
		float yPos = getNextArgFloat(file);

		int xSize = getNextArgInt(file);
		int ySize = getNextArgInt(file);

		getNextArg(file, buffer, MAX_LEN);
		Object *trigger = AddObject(GameWorld, LEVEL_FLAG_OBJ, xPos, yPos, GAME_EVENT_TRIGGER, 0, 0);

		GameEvent *objectEvent = addObjectEvent(trigger, GameWorld);
		
		if (objectEvent == NULL)
		{
			MarkObjectForDeletion(trigger);
			return LEMON_ERROR;
		}

		objectEvent->EventID = EVENT_PLAY_CUTSCENE;
		addGameEventString(objectEvent, "cutscene", buffer);
		
		SetSize(trigger, xSize, ySize);
	}
	else if (strcmp(keyword, "leveltrigger") == 0)
	{
		float xPos = getNextArgFloat(file);
		float yPos = getNextArgFloat(file);
		int args[3] = {0};

		readIntArgs(file, args, 3);
	
		Object *trigger = AddObject(GameWorld, LEVEL_FLAG_OBJ, xPos, yPos, LEVEL_TRIGGER, args[2], 0);
		SetSize(trigger, args[0], args[1]);
	}
	else if (strcmp(keyword, "leveltriggerseamless") == 0)
	{
		float xPos = getNextArgFloat(file);
		float yPos = getNextArgFloat(file);
		int args[3] = {0};

		readIntArgs(file, args, 3);
		
		Object *trigger = AddObject(GameWorld, LEVEL_FLAG_OBJ, xPos, yPos, LEVEL_TRIGGER_SEAMLESS, args[2], 0);
		SetSize(trigger, args[0], args[1]);
	}
	else if (strcmp(keyword, "gameeventtrigger") == 0)
	{
		float xPos = getNextArgFloat(file);
		float yPos = getNextArgFloat(file);
		float xSize = getNextArgFloat(file);
		float ySize = getNextArgFloat(file);
		
		Object *trigger = loadGameEventTrigger(file, GameWorld);
		if (trigger == NULL)
		{
			return LEMON_ERROR;
		}

		SetSize(trigger, xSize, ySize);
		GoTo(trigger, xPos, yPos);		
	}
	else if (strcmp(keyword, "gameevent") == 0)
	{
		GameEvent newEvent = {0};
		getNextArgGameEvent(file, &newEvent);

		triggerGameEvent(&newEvent, GameWorld);		
	}
	else if (strcmp(buffer, "deleteobjecttrigger") == 0)
	{
		float xPos = getNextArgFloat(file);
		float yPos = getNextArgFloat(file);
		int args[3] = {0};

		readIntArgs(file, args, 3);
		
		Object *trigger = AddObject(GameWorld, LEVEL_FLAG_OBJ, xPos, yPos, DELETE_OBJECT_TRIGGER, args[2], 0);
		SetSize(trigger, args[0], args[1]);
	}
	else if (strcmp(keyword, "deletebodytrigger") == 0)
	{
		float xPos = getNextArgFloat(file);
		float yPos = getNextArgFloat(file);
		int args[2] = {0};

		readIntArgs(file, args, 2);
	
		Object *trigger = AddObject(GameWorld, LEVEL_FLAG_OBJ, xPos, yPos, DELETE_BODY_TRIGGER, 0, 0);
		SetSize(trigger, args[0], args[1]);
	}
	else if (strcmp(keyword, "setcambox") == 0)
	{
		int args[4] = {0};

		readIntArgs(file, args, 4);

		GameWorld->MainCamera.minCameraX = args[0];
		GameWorld->MainCamera.maxCameraX = args[1];
		GameWorld->MainCamera.minCameraY = args[2];
		GameWorld->MainCamera.maxCameraY = args[3];
	}
	else if (strcmp(keyword, "campos") == 0 || strcmp(keyword, "startcampos") == 0)
	{
		int args[2] = {0};

		readIntArgs(file, args, 2);

		GameWorld->MainCamera.CameraX = args[0];
		GameWorld->MainCamera.CameraY = args[1];
	}
	else if (strcmp(keyword, "cammode") == 0  || strcmp(keyword, "startcammode") == 0)
	{
		int mode = getNextArgInt(file);

		GameWorld->MainCamera.CameraMode = mode;
	}
	else if (strcmp(keyword, "playerposition") == 0)
	{
		float x = getNextArgFloat(file);
		float y = getNextArgFloat(file);

		if (GameWorld->Player.PlayerPtr == NULL)
		{
			return MISSING_DATA;
		}

		PhysicsBox *playerBox = getBox(GameWorld->Player.PlayerPtr);
		
		if (playerBox->xPos != playerBox->prevXPos || playerBox->prevYPos != playerBox->yPos)
		{
			return EXECUTION_UNNECESSARY;
		}

		playerBox->xPos = x;
		playerBox->yPos = y;
		GameWorld->MainCamera.CameraX = playerBox->xPos;
		GameWorld->MainCamera.CameraY = playerBox->yPos;
	}
	else if (strcmp(keyword, "playsoundloop") == 0)
	{
		char nameBuffer[MAX_LEN] = {0};

		getNextArg(file, nameBuffer, MAX_LEN);

		float volume = getNextArgFloat(file);

		int loops = getNextArgInt(file);
		if (loops < 1)
		{
			loops = -1;
		}

		if (getSoundInstance(nameBuffer, MUSIC_CHANNEL) == NULL)
		{
			PlaySoundRepeat(nameBuffer, MUSIC_CHANNEL, volume, loops);
		}
	}
	else if (strcmp(keyword, "playsound") == 0)
	{
		char nameBuffer[MAX_LEN] = {0};

		getNextArg(file, nameBuffer, MAX_LEN);

		float volume = getNextArgFloat(file);

		PlaySound(nameBuffer, MUSIC_CHANNEL, volume);
	}
	else if (strcmp(keyword, "loadparttrigger") == 0)
	{
		float xPos = getNextArgFloat(file);
		float yPos = getNextArgFloat(file);
		int args[3] = {0};

		readIntArgs(file, args, 3);

		Object *trigger = AddObject(GameWorld, LEVEL_FLAG_OBJ, xPos, yPos, LOAD_PART_TRIGGER, args[2], 0);

		SetSize(trigger, args[0], args[1]);
	}
	else if (strcmp(keyword, "loadpart") == 0)
	{
		int partID = getNextArgInt(file);

		loadPartition(partID, GameWorld);
	}
	else if (strcmp(keyword, "cambound") == 0 || strcmp(keyword, "cameraboundary") == 0)
	{
		float xPos = getNextArgFloat(file);
		float xSize = (getNextArgFloat(file) - xPos);

		float yPos = getNextArgFloat(file);
		float ySize = (getNextArgFloat(file) - yPos);

		SetSize(AddObject(GameWorld, LEVEL_FLAG_OBJ, xPos, yPos, CAMERA_BOUNDARY, 0, 0), xSize, ySize);
	}
	else if (strcmp(keyword, "falsecambound") == 0 || strcmp(keyword, "falsecameraboundary") == 0)
	{
		float xPos = getNextArgFloat(file);
		float xSize = (getNextArgFloat(file) - xPos);

		float yPos = getNextArgFloat(file);
		float ySize = (getNextArgFloat(file) - yPos);

		SetSize(AddObject(GameWorld, LEVEL_FLAG_OBJ, xPos, yPos, FALSE_CAMERA_BOUNDARY, 0, 0), xSize, ySize);
	}
	else if (strcmp(keyword, "setgameflag") == 0)
	{
		char name[MAX_LEN] = {0};
		getNextArg(file, name, MAX_LEN);

		int val = getNextArgInt(file);

		if (GetGameFlag(name) < 0)
		{
			AddGameFlag(name, val);
		}
		else
		{
			SetGameFlag(name, val);
		}
	}
	else if (strcmp(keyword, "incrementgameflag") == 0 || strcmp(buffer, "incgameflag") == 0)	
	{
		char name[MAX_LEN] = {0};
		getNextArg(file, name, MAX_LEN);

		SetGameFlag(name, CheckGameFlag(name) + 1);
	}
	else if (strcmp(keyword, "decrementgameflag") == 0  || strcmp(buffer, "decgameflag") == 0)
	{
		char name[MAX_LEN] = {0};
		getNextArg(file, name, MAX_LEN);

		SetGameFlag(name, CheckGameFlag(name) - 1);
	}
	else if (strcmp(keyword, "changegameflag") == 0)	
	{
		char name[MAX_LEN] = {0};
		getNextArg(file, name, MAX_LEN);

		int value = getNextArgInt(file);

		SetGameFlag(name, CheckGameFlag(name) + value);
	}
	else if (strcmp(keyword, "logicrelay") == 0)	
	{
		// assign name if given
		char name[OBJECT_NAME_LENGTH] = {0};
		if (!NextArgStartsWith(file, '('))
		{
			getNextArg(file, name, OBJECT_NAME_LENGTH);
		}

		Object *relay = loadLogicRelay(GameWorld, file);
		if (relay != NULL)
		{
			SetObjectName(relay, name);
		}
	}	
	else
	{
		int lineCount = getCurrentLineNumber(file);
		putConsole("\nLevelData load failed. Unrecognised data found at Line: %d", lineCount);
		if (DEBUG_MODE)
		{
			putConsole("\nRead: %s", keyword);
		}

		return INVALID_DATA;
	}

	return LEMON_SUCCESS;
}


Object* loadLogicRelay(World *GameWorld, LemonFile *file)
{
	char buffer[MAX_LEN] = {0};

	// count indentation, then load conditional statement    
	int startBraces = ConsumeStatementUntilNot(file, '(') - 1;
	if (startBraces < 0)	
	{
		SkipBracketedStatement(file, '{', '}');
		return NULL;
	}

	file->index--;

	Object *relay = AddObject(GameWorld, LEVEL_FLAG_OBJ, 0, 0, LOGIC_RELAY, 0, 0);

	if (relay == NULL)
	{
		SkipBracketedStatement(file, '{', '}');
		return NULL;
	}

	ConditionalStatement *condition = addObjectCondition(relay, GameWorld);
	if (condition == NULL)
	{
		SkipBracketedStatement(file, '{', '}');
		MarkObjectForDeletion(relay);
		return NULL;
	}

	LoadConditionalStatement(file, condition);

	ConsumeStatementUntilNot(file, ')');
	getNextArg(file, buffer, MAX_LEN);

	bool beforeCondition = NextArgStartsWith(file, '(');
	bool orStatement = StringEquals(buffer, "or");

	if (beforeCondition && (StringEquals(buffer, "and") || orStatement))
	{
		int relaysToSkip = 1;
		
		int filePos = file->index;
		int starts = startBraces;
		buffer[0] = '\0';
		bool readAnOr = false;

		while (buffer[0] != '{' && starts >= 0 && !readAnOr)
		{
			getNextArg(file, buffer, MAX_LEN);
			readAnOr = StringEquals(buffer, "or");

			if (StringEquals(buffer, "and") || (readAnOr && (starts > 0 || orStatement)))
			{
				readAnOr = false;
				relaysToSkip++;
			}
			else if (buffer[0] == '(')
			{
				starts++;
			}
			else if (buffer[0] == ')')
			{
				starts--;
			}
		}

		file->index = filePos;
		ConsumeStatementUntilNot(file, ')');
	
		if (orStatement)
		{
			relay->arg2 = relaysToSkip;
			relay->arg3 = 0;
		}
		else
		{
			relay->arg2 = 0;
			relay->arg3 = relaysToSkip;
		}

		relay->Parent = loadLogicRelay(GameWorld, file);
	}
	else if (buffer[0] == '{')
	{
		getNextArg(file, buffer, MAX_LEN);	
		StringToLower(buffer, MAX_LEN);

		if (StringEquals(buffer, "gameevent:") || StringEquals(buffer, "gameeventtrigger:"))
		{
			relay->Parent = loadGameEventTrigger(file, GameWorld);
		}

		SkipBracketedStatement(file, '{', '}');
	}
	else
	{
		// unexpected statement
		SkipBracketedStatement(file, '{', '}');
		MarkObjectForDeletion(relay);

		return NULL;
	}


	if (relay->Parent == NULL)
	{
		MarkObjectForDeletion(relay);
		return NULL;
	}
	
	relay->Parent->State = STATIC_STATE;

	return relay;
}


int loadObjectRepeated(World *GameWorld, LemonFile *file)
{
	int args[4] = {1, 0, 1, 0};

	char string[16] = {0};

	for (int i = 0; i < 4; i++)
	{
		getNextArg(file, string, 16);
		if (string[0] == '{')
		{
			break;
		}

		ConsumeStatementUntil(file, '=');
		args[i] = getNextArgInt(file);	
	}
	
	if (string[0] != '{')
	{
		ConsumeStatementUntil(file, '{');
	}

	int filePos = file->index;
	
	int yVal = 0;
	int xChange = args[1];
	int yTimes = args[2];
	int yChange = args[3];

	while (yTimes > 0)
	{
		yTimes--;
		int xTimes = args[0];
		int xVal = 0;

		while (xTimes > 0)
		{
			xTimes--;

			file->index = filePos;

			loadObject(GameWorld, file, xVal, yVal);

			xVal += xChange;
		}

		yVal += yChange;
	}

	ConsumeStatementUntil(file, '}');

	return LEMON_SUCCESS;
}

int ReadObjectLoadCommands(LemonFile *file, Object *inputObject, World *GameWorld)
{
	if (inputObject == NULL || file == NULL)
	{
		return MISSING_DATA;
	}

	if (!NextArgStartsWith(file, '{'))
	{
		return INVALID_DATA;
	}

	ConsumeStatementUntil(file, '{');


	char command[MAX_LEN] = {0};
	int result = LEMON_SUCCESS;

	while (result == LEMON_SUCCESS)
	{
		result = getNextArg(file, command, MAX_LEN);

		if (command[0] == '}')
		{
			return LEMON_SUCCESS;
		}

		StringToUpper(command, MAX_LEN);

		ApplyObjectLoadCommand(file, command, inputObject, GameWorld);
	}

	return LEMON_SUCCESS;
}

int ApplyObjectLoadCommand(LemonFile *file, char command[MAX_LEN], Object *inputObject, World *GameWorld)
{
	PhysicsBox *inputBox = getBox(inputObject);

	if (strcmp(command, "UNSOLID") == 0)
	{
		inputBox->solid = UNSOLID;
	}
	else if (strcmp(command, "SOLID") == 0)
	{
		inputBox->solid = SOLID;
	}
	else if (strcmp(command, "TOBACKGROUND") == 0)
	{
		setDisplayLayer(inputObject, BACKGROUND);
	}
	else if (strcmp(command, "TOMIDDLEGROUND") == 0)
	{
		setDisplayLayer(inputObject, MIDDLEGROUND);
	}
	else if (strcmp(command, "TOMIDDLEGROUND_2") == 0)
	{
		setDisplayLayer(inputObject, MIDDLEGROUND_2);
	}
	else if (strcmp(command, "TOFOREGROUND") == 0)
	{
		setDisplayLayer(inputObject, FOREGROUND);
	}
	else if (strcmp(command, "COLLIDETOFOREGROUND") == 0)
	{
		inputBox->collideLayer = FOREGROUND;
	}
	else if (strcmp(command, "COLLIDETOMIDDLEGROUND") == 0)
	{
		inputBox->collideLayer = MIDDLEGROUND;
	}
	else if (strcmp(command, "COLLIDETOBACKGROUND") == 0)
	{
		inputBox->collideLayer = BACKGROUND;
	}
	else if (strcmp(command, "ALLTOBACKGROUND") == 0)
	{
		inputBox->collideLayer = BACKGROUND;
		setDisplayLayer(inputObject, BACKGROUND);
	}
	else if (strcmp(command, "ALLTOMIDDLEGROUND") == 0)
	{
		inputBox->collideLayer = MIDDLEGROUND;
		setDisplayLayer(inputObject, MIDDLEGROUND);
	}
	else if (strcmp(command, "ALLTOMIDDLEGROUND2") == 0)
	{
		inputBox->collideLayer = MIDDLEGROUND_2;
		setDisplayLayer(inputObject, MIDDLEGROUND_2);
	}
	else if (strcmp(command, "ALLTOFOREGROUND") == 0)
	{
		inputBox->collideLayer = FOREGROUND;
		setDisplayLayer(inputObject, FOREGROUND);
	}
	else if (strcmp(command, "SETNAME") == 0)
	{
		getNextArg(file, command, MAX_LEN);
	
		SetObjectName(inputObject, command);
	}
	else if (!strcmp(command, "SETPARENT"))
	{
		getNextArg(file, command, MAX_LEN);
		Object *parent = FindObject(command, GameWorld);

		if (parent != NULL)
		{
			inputObject->Parent = parent;
		}
	}
	else if (!strcmp(command, "HIDE"))
	{
		hideObject(inputObject);
	}
	else if (!strcmp(command, "SETSTATIC"))
	{
		if (inputObject->State != STATIC_STATE)
		{
			inputObject->State = STATIC_STATE;
			AddObjectToBSPTree(inputObject, &GameWorld->ObjectList.staticGeometry);
		}
	}
	else if (!strcmp(command, "SETDYNAMIC"))
	{
		if (inputObject->State == STATIC_STATE)
		{
			inputObject->State = DEFAULT_STATE;
		}
	}
	else if (!strcmp(command, "ALIGNTOGRID"))
	{
		snapPositionToTileGrid(inputObject);
	}
	else if (!strcmp(command, "TRACKOVERNETWORK"))
	{
		if (Networking.connectMode == SERVER)
		{
			TrackObjectOverNetwork(inputObject, GameWorld);
		}
		else if (Networking.connectMode == CLIENT)
		{
			// delete as server should already be or soon will be tracking this object
			MarkObjectForDeletion(inputObject);
		}
	}
	else if (!strcmp(command, "SETASPLAYER") || !strcmp(command, "SETPLAYER"))
	{
		GameWorld->MainCamera.CameraMode = FOLLOW_PLAYER;
		GameWorld->Player.PlayerPtr = inputObject;
		DebugSettings.noclip = false;
		SetObjectName(inputObject, "Player");
		SetObjectReference(&GameWorld->Player.PlayerRef, inputObject);
		
		TrackObjectOverNetwork(inputObject, GameWorld);
	}
	else if (StringEquals(command, "FLIPX"))
	{
		inputObject->ObjectBox.xFlip = -1;
	}
	else if (StringEquals(command, "FLIPY"))
	{
		inputObject->ObjectBox.yFlip = -1;
	}
	else
	{
		putConsole("Unrecognised object load command. (%s)", command);
	}


	return LEMON_SUCCESS;
}


int loadObject(World *GameWorld, LemonFile *file, int xOffset, int yOffset)
{
	char readArgs[MAX_LEN] = {0};
	int convertedArgs[3] = {0};

	// ID
	getNextArg(file, readArgs, MAX_LEN);

	int readID = getObjectID(readArgs);

	// X/Y pos & args
	float xPos = getNextArgFloat(file);
	float yPos = getNextArgFloat(file);
	readIntArgs(file, convertedArgs, 3);

	if (readID == UI_ELEMENT && AtEndOfLine(file) == 0)
	{
		getNextArg(file, readArgs, MAX_LEN);
		convertedArgs[0] = convertEntryToUIType(readArgs);
	}

	int MaxObjects = EngineSettings.MaxObjects - EngineSettings.ReservedObjects; 
	if (GameWorld->ObjectList.objectCount >= MaxObjects)
	{
		ConsumeStatementUntil(file, '\n');
		return ACTION_DISABLED;
	}

	Object *addedObject = AddObject(GameWorld, readID, xPos + xOffset, yPos + yOffset, convertedArgs[0], convertedArgs[1], convertedArgs[2]);	

	// Read extra commands
	ReadObjectLoadCommands(file, addedObject, GameWorld);
	

	return LEMON_SUCCESS;
}


int WriteStringToFile(char input[], int capacity, FILE *fPtr)
{
	if (!StringContains(input, '"'))
	{
		fwrite(input, sizeof(char), strlen(input), fPtr);
		return LEMON_SUCCESS;
	}

	int i = 0;
	while (i < capacity && input[i] != '\0')
	{
		if (input[i] == '"')
		{	
			fwrite("#", sizeof(char), 1, fPtr);
		}
		
		fwrite(&input[i], sizeof(char), 1, fPtr);
		
		i++;
	}

	return LEMON_SUCCESS;
}

void WriteKeyValueStringToFile(int key, char value[], int valueCapacity, FILE *fPtr)
{
	char string[MAX_LEN] = {0};

	snprintf(string, MAX_LEN, "	\"%d\": \"", key);
	fwrite(string, sizeof(char), strlen(string), fPtr);
	WriteStringToFile(value, valueCapacity, fPtr);
	fwrite("\"\n", sizeof(char), 2, fPtr);

	return;
}



int copyFileData(void *dest, int bytes, LemonFile *file)
{
	if (file == NULL || file->loaded == NULL || bytes < 1)
	{
		return -1;
	}

	int bytesRemaining = file->size - file->index;
	int bytesToCopy;

	if (bytes <= bytesRemaining)
	{
		bytesToCopy = bytes;
	}
	else
	{
		bytesToCopy = bytesRemaining;
	}

	memcpy(dest, file->loaded + file->index, bytesToCopy);
	file->index += bytesToCopy;
	return bytesToCopy;
}

char getNextFileChar(LemonFile *file)
{
	if (file->loaded == NULL || file->index >= file->size)
	{
		return '\0';
	}

	char get = file->loaded[file->index];
	file->index++;
	return get;
}

char getFileChar(LemonFile *file)
{
	if (file->loaded == NULL || file->index >= file->size)
	{
		return '\0';
	}

	return file->loaded[file->index];
}

bool hasNextArgNumber(LemonFile *file)
{
	if (file == NULL)
	{
		return false;
	}


	int filePos = file->index;

	char buffer[41] = {0};
	getNextArg(file, buffer, 41);
	file->index = filePos;

	if (inRange(buffer[0], '0', '9') || (buffer[0] == '-' && inRange(buffer[1], '0', '9')))
	{
		return true;
	}

	return false;
}

bool NextArgStartsWith(LemonFile *file, char check)
{
	if (file == NULL)
	{
		return false;
	}

	int filePos = file->index;

	char buffer[MAX_LEN] = {0};
	getNextArg(file, buffer, MAX_LEN);

	file->index = filePos;
	return (buffer[0] == check);
}

bool LemonScriptSpecialCharacter(char input)
{
	switch(input)
	{
	case '}': 
	case '{': 
	case '(': 
	case ')':
	case '"':
	case ',':
		return true;

	default:
		return (input < 33);
	}
}

FuncResult seekToNextArg(LemonFile *file, char buffer[], int capacity)
{
	memset(buffer, 0, capacity);

	while (file->index < file->size && (buffer[0] < 33 || buffer[0] == ','))
	{
		buffer[0] = getNextFileChar(file);
	}

	if (buffer[0] < 33)
	{
		buffer[0] = '\0';
	}

	return LEMON_SUCCESS;
}

FuncResult getNextArg(LemonFile *file, char buffer[], int capacity)
{
	if (file == NULL || file->loaded == NULL || file->index >= file->size || capacity < 2)
	{
		return MISSING_DATA;
	}
 
    seekToNextArg(file, buffer, capacity);

	if (buffer[0] == '}' || buffer[0] == '{' || buffer[0] == '(' || buffer[0] == ')')
	{
		return LEMON_SUCCESS;
	}

	int i = 1;
	const char *fileData = file->loaded;
	int enclosedCommand = false;

	if (buffer[0] == '"')
	{
		enclosedCommand = true;
		i = 0;
	}

	while (i < capacity - 1 && file->index < file->size)
	{
		buffer[i] = fileData[file->index];
		file->index++;

		if ((buffer[i] & 0x80) > 0 && (i + 4) >= capacity)
		{
			// unicode! skip if there are less than 4 bytes available
			buffer[i] = '\0';
		}

		if (!enclosedCommand && LemonScriptSpecialCharacter(buffer[i]))		
		{
			// '{' '}' ',' etc. will only be read if it is the first character
			file->index--;
			buffer[i] = '\0'; 
			return LEMON_SUCCESS;
		}

		if (enclosedCommand && buffer[i] == '"')
		{
			buffer[i] = '\0';
			return LEMON_SUCCESS;
		}	

		i++;
	}

	return LEMON_SUCCESS;
}

int getNextArgInt(LemonFile *file)
{
	if (file == NULL)
	{
		return 0;
	}

	int filePos = file->index;

	char buffer[40] = {0};
	getNextArg(file, buffer, 40);

	if (inRange(buffer[0], '0', '9') || (buffer[0] == '-' && inRange(buffer[1], '0', '9')))
	{
		return convertStrToInt(buffer, 40);
	}

	file->index = filePos;
	return 0;
}


float getNextArgFloat(LemonFile *file)
{
	if (file == NULL)
	{
		return 0.0;
	}

	int filePos = file->index;

	char buffer[40] = {0};
	getNextArg(file, buffer, 40);

	if (inRange(buffer[0], '0', '9') || buffer[0] == '-')
	{
		return ((float)atof(buffer));
	}

	file->index = filePos;

	return 0.0;
}

bool getNextArgBool(LemonFile *file)
{
	if (file == NULL)
	{
		return false;
	}

	int filePos = file->index;

	char buffer[8] = {0};
	getNextArg(file, buffer, 8);
	StringToLower(buffer, 8);

	if (!strcmp(buffer, "true") || !strcmp(buffer, "yes"))
	{
		return true;
	}

	if (!strcmp(buffer, "false") || !strcmp(buffer, "no"))
	{
		return false;
	}

	file->index = filePos;

	return false;
}

FuncResult getNextArgCommand(LemonFile *file, char dest[], int capacity)
{
	if (file == NULL || file->loaded == NULL || file->index >= file->size || capacity < 2)
	{
		return MISSING_DATA;
	}

	seekToNextArg(file, dest, capacity);

	if (dest[0] != '"')
	{
		file->index--;
		return getNextArg(file, dest, capacity);
	}

	const char *fileData = file->loaded;
	int i = 0;

	while (i < capacity - 1 && file->index < file->size)
	{
		dest[i] = fileData[file->index];
		file->index++;

		if (dest[i] == '"')
		{
			if (i > 0 && dest[i - 1] == '\\')
			{
				dest[i - 1] = '"';
			}
			else
			{
				dest[i] = '\0';
				return LEMON_SUCCESS;
			}
		}
		else
		{
			i++;
		}	
	}

	dest[i] = '\0';
	return LEMON_SUCCESS;
}

FuncResult getNextArgGameFlag(LemonFile *file)
{
	if (file == NULL)
	{
		return -1;
	}

	char name[MAX_LEN] = {0};

	if (hasNextArgNumber(file))
	{
		return getNextArgInt(file);
	}
	else
	{
		getNextArg(file, name, MAX_LEN);
		return GetGameFlag(name);
	}
}

bool getNextArgGameEvent(LemonFile *file, GameEvent *newEvent)
{
	if (file == NULL || newEvent == NULL)
	{
		return false;
	}

	int filePos = file->index;
	char buffer[MAX_LEN] = {0};

	getNextArg(file, buffer, MAX_LEN);

	GameEventID inputEvent = getEventID(buffer);	// find ID of event via name

	if (inputEvent == NO_EVENT || inputEvent == UNDEFINED_EVENT)
	{
		newEvent->EventID = NO_EVENT;	
		file->index = filePos;
		return false;
	}

	memset(newEvent, 0, sizeof(GameEvent));
	newEvent->EventID = inputEvent;			// if successful, set ID of empty slot
	newEvent->clientID = eventNetworkingPermission(inputEvent);

	filePos = file->index;
	getNextArg(file, buffer, MAX_LEN);

	if (buffer[0] != '{')		// if there are arguments supplied (via { String: "StringInput", Vars: 1.0 2.0 3.0, ... etc. }), read them in
	{
		file->index = filePos;
		return true;
	}

	bool triggerOnce = true;

	while (!EndOfFile(file) && !NextArgStartsWith(file, '}'))
	{
		char type[MAX_LEN] = {0};
		getNextArg(file, type, MAX_LEN);
		StringToLower(type, MAX_LEN);
		RemoveChar(type, ':', MAX_LEN);

		if (StringEquals(type, "callerobject"))
		{
			addGameEventObject(newEvent, "Caller", NULL);
			continue;
		}

		char name[EVENT_ARG_NAME_MAX_LEN] = {0};
		getNextArg(file, name, EVENT_ARG_NAME_MAX_LEN);

		if (name[0] != '=')
		{
			ConsumeStatementUntil(file, '=');
		}

		if (strcmp(type, "string") == 0)
		{
			char text[MESSAGE_LENGTH] = {0};
			getNextArgCommand(file, text, MESSAGE_LENGTH);

			addGameEventString(newEvent, name, text);
		}
		else if (strcmp(type, "int") == 0 || strcmp(type, "integer") == 0)
		{
			int val = getNextArgInt(file);

			addGameEventInt(newEvent, name, val);
		}
		else if (strcmp(type, "float") == 0 || strcmp(type, "number") == 0)
		{
			float val = getNextArgFloat(file);

			addGameEventFloat(newEvent, name, val);
		}
		else if (strcmp(type, "position") == 0 || strcmp(type, "position2d") == 0)
		{
			Position2D pos;
			ConsumeStatementUntil(file, '(');
			pos.x = getNextArgFloat(file);
			pos.y = getNextArgFloat(file);
			ConsumeStatementUntil(file, ')');

			addGameEventPosition(newEvent, name, pos);
		}
		else if (strcmp(type, "rectangle") == 0 || strcmp(type, "rectangle2d") == 0)
		{
			Rectangle2D box;
			ConsumeStatementUntil(file, '(');
			box.x = getNextArgFloat(file);
			box.y = getNextArgFloat(file);
			box.width = getNextArgFloat(file);
			box.height = getNextArgFloat(file);
			ConsumeStatementUntil(file, ')');

			if (box.width < 1.0)
			{
				box.width = 32.0;
			}

			if (box.height < 1.0)
			{
				box.height = box.width;
			}

			addGameEventRectangle(newEvent, name, box);
		}
		else if (strcmp(type, "triggeronce") == 0)
		{
			triggerOnce = getNextArgBool(file);
		}
		else
		{
			// if type is not specified, assume it is a float if next arg is a number, otherwise a string
			if (StringEquals(name, "="))
			{
				if (hasNextArgNumber(file))
				{
					float val = getNextArgFloat(file);

					addGameEventFloat(newEvent, buffer, val);
				}
				else
				{
					char text[MESSAGE_LENGTH] = {0};
					getNextArg(file, text, MESSAGE_LENGTH);

					addGameEventString(newEvent, buffer, text);
				}
			}
		}
	}

	ConsumeStatementUntil(file, '}');

	return triggerOnce;
}

Object* getNextArgObject(LemonFile *file, World *GameWorld)
{
	char buffer[OBJECT_NAME_LENGTH] = {0};
	getNextArg(file, buffer, OBJECT_NAME_LENGTH);

	if (inRange(buffer[0], '0', '9'))
	{
		int index = atoi(buffer);

		if (index >= MAX_OBJECTS)
		{
			putConsole("'%d' index out of bounds. Valid range 0 <-> %d", index, MAX_OBJECTS - 1);
			return NULL;
		}

		Object *objList = GameWorld->ObjectList.Objects;

		return &objList[index];
	}
	else
	{
		Object *object = FindObject(buffer, GameWorld);
		if (object == NULL)
		{
			putConsole("Cannot find '%s' from objectlist.", buffer);
		}

		return object;
	}
}


int readIntArgs(LemonFile *file, int argsDest[], int number)
{
	if (file == NULL)
	{
		return MISSING_DATA;
	}

	for (int i = 0; i < number; i++)
	{
		argsDest[i] = getNextArgInt(file);
	}

	return LEMON_SUCCESS;
}

int convertStrToInt(const char str[], int size)
{
	int input = 0;
	int polarity = 1;
	
	int i = 0;
	
	while (i < size)
	{
		if (inRange(str[i], '0', '9'))
		{
			input *= 10;
			input += (str[i] - '0');
		}
		else if (str[i] == '-' && input == 0)
		{
			polarity = -polarity;
		}
		else
		{
			i = size;
		}
		
		i++;
	}

	if (polarity == 1)
	{
		return input;
	}
	else
	{
		return -input;
	}
}


// int convertIntToStr(char str[], int input)
// {
// 	if (input == 0)
// 	{
// 		str[0] = '0';
// 		str[1] = '\0';
// 		return 1;
// 	}

// 	int i = 0;

// 	if (input < 0)
// 	{
// 		i = 1;
// 		str[0] = '-';
// 		input = abs(input);
// 	}


// 	int j = floor( log10(input) );

// 	while (j > 0)
// 	{
// 		if (i >= NUMBER_MAX_LEN - 1)
// 		{
// 			str[NUMBER_MAX_LEN - 1] = '\0';
// 			return i;
// 		}

// 		int power = pow(10, j);
// 		str[i] = ((input / power) % 10) + '0';
// 		j--;
// 		i++;
// 	}

// 	str[i] = (input % 10) + '0';
// 	i++;
// 	str[i] = '\0';
	
// 	return i;
// }


bool EndOfFile(LemonFile *file)
{
	if (file->index >= file->size)
	{
		return true;
	}

	char checkBuffer[MAX_LEN] = {0};
	int filePos = file->index;
	getNextArg(file, checkBuffer, MAX_LEN);
	file->index = filePos;

	if (strcmp(checkBuffer, "ENDFILE") == 0 || checkBuffer[0] == '\0')
	{
		return true;
	}
	else
	{
		return false;
	}
}

bool AtEndOfLine(LemonFile *file)
{
	if (file == NULL)
	{
		return false;
	}

	int filePos = file->index;

	const char *data = file->loaded;

	while (data[filePos] != '\n' && data[filePos] < 33 && filePos < file->size)
	{
		filePos++;
	}

	return (data[filePos] == '\n' || data[filePos] == '}');
}

int getCurrentLineNumber(LemonFile *file)
{
	int filePos = 0;

	int lineCount = 1;

	while (filePos != file->index && filePos < file->size)
	{
		if (file->loaded[filePos] == '\n')
		{
			lineCount++;
		}
		filePos++;
	}

	return lineCount;
}

int skipCommentInFile(LemonFile *file)
{
	if (file == NULL || file->loaded == NULL)
	{
		return MISSING_DATA;
	}

	while (file->loaded[file->index] != '\n' && file->index < file->size)
	{
		file->index++;
	}

	return LEMON_SUCCESS;
}

int ConsumeStatementUntil(LemonFile *file, char stopCharacter)
{
	char buffer = 0;

	while (!EndOfFile(file) && buffer != stopCharacter)
	{
		buffer = getNextFileChar(file);
	}

	return LEMON_SUCCESS;
}

int CopyStatementUntil(LemonFile *file, char dest[], char stopCharacter, int capacity)
{
	int i = 0;

	while (!EndOfFile(file) && getFileChar(file) != stopCharacter && i < capacity)
	{
		dest[i] = getNextFileChar(file);
		i++;
	}

	dest[i] = '\0';

	return i;
}

int SkipBracketedStatement(LemonFile *file, char start, char end)
{
	int starts = 0;
	char read = '\0';
	while (!EndOfFile(file) && (read != end || starts > 0))
	{
		read = getNextFileChar(file);

        if (read == start)
        {
        	starts++;
        }
        else if (read == end)
        {
        	starts--;
        }
	}

	return LEMON_SUCCESS;
}

int SkipRemainingCondition(LemonFile *file)
{
	int starts = 0;
	char read = '\0';
	while (!EndOfFile(file) && (read != ')' || starts > 0))
	{
		if (read == ')')
        {
        	starts--;
        }

		read = getNextFileChar(file);

        if (read == '{')
        {
        	file->index--;
        	return LEMON_SUCCESS;
        }

        if (read == '(')
        {
        	starts++;
        }
	}


	return LEMON_SUCCESS;
}

int ConsumeStatementUntilNot(LemonFile *file, char goCharacter)
{
	int count = 0;
	char buffer = 0;

	while (!EndOfFile(file))
	{
		buffer = getFileChar(file);

		if (buffer == goCharacter)
		{
			count++;
		}
		else if (buffer > 32)
		{
			return count;
		}
	
		file->index++;
	}

	return count;
}

int CountCharsFromFile(LemonFile *file, char input)
{
	int count = 0;
	int index = file->index;

	while (index < file->size)
	{
		if (file->loaded[index] == input)
		{
			count++;
		}
		else if (file->loaded[index] > 32)
		{
			return count;
		}

		index++;
	}

	return count;
}