#include "LemonEngine.h"

static const float consoleWidth = 1024.0;
static const float consoleHeight = 650.0;
static const float insideSpacing = 8.0;
static const int consoleLinesDisplayed = 26;
static const float inputFieldHeight = 28.0;


void InitialiseConsole(void)
{
	InitialiseConsoleVariables(&DebugSettings.variableList);
    createConsoleCommands(DebugSettings.commands);
    InitialiseMessageLog(&DebugSettings.consoleHistory, consoleLinesDisplayed);
    InitialiseMessageLog(&DebugSettings.userInputHistory, 1);
    InitialiseCustomBindings(&DebugSettings.bindings);

    // technically unnecessary, as DebugSettings is initialised to all 0 but just in case
    DebugSettings.ConsoleText[0].text = NULL;
    DebugSettings.ConsoleText[1].text = NULL;

    DebugSettings.consoleXPos = -(consoleWidth / 2.0);
	DebugSettings.consoleYPos = -(consoleHeight / 2.0);

    return;
}

void InitialiseCustomBindings(CustomBindings *input)
{
	input->count = 0;
	input->first = NULL;

	return;
}

void DeleteCustomBindings(CustomBindings *input)
{
	while (input->first != NULL)
	{
		CustomBinding *current = input->first;
		input->first = current->next;
		free(current);
	}

	input->count = 0;
	input->first = NULL;

	return;
}

bool AddCustomBinding(LemonKey key, const char command[], CustomBindings *set)
{
	if (set == NULL)
	{
		return false;
	}

	CustomBinding *newBinding = NULL;

	if (set->first == NULL || set->first->key > key)
	{
		newBinding = malloc(sizeof(CustomBinding));
		if (newBinding == NULL)
		{
			return false;
		}

		newBinding->next = set->first;
		set->first = newBinding;
		set->count++;
	}
	else
	{
		CustomBinding *prev = set->first;
		while (prev->next != NULL && prev->next->key < key)
		{
			prev = prev->next;
		}

		if (prev->key == key)
		{
			newBinding = prev;	// if key already has a binding, replace it with this new command
		}
		else
		{
			newBinding = malloc(sizeof(CustomBinding));
			if (newBinding == NULL)
			{
				return false;
			}

			CustomBinding *next = prev->next;
			prev->next = newBinding;
			newBinding->next = next;
			set->count++;
		}
	}

	LemonStrncpy(newBinding->command, command, MESSAGE_LENGTH);
	newBinding->key = key;

	return true;
}

bool DeleteCustomBinding(LemonKey key, CustomBindings *set)
{
	if (set == NULL || set->first == NULL)
	{
		return false;
	}

	CustomBinding *bind = set->first;
	CustomBinding *prev = NULL;
	while (bind != NULL && bind->key < key)
	{
		prev = bind;
		bind = bind->next;
	}

	if (bind != NULL && bind->key == key)
	{
		if (prev != NULL)
		{
			prev->next = bind->next;
		}
		else
		{
			set->first = bind->next;
		}

		free(bind);

		return true;
	}

	return false;
}

bool ExecuteCustomBinding(LemonKey key, CustomBindings *set, World *GameWorld)
{
	if (set->first == NULL || set->count == 0 || !ButtonPressed(key))
	{
		return false;
	}

	CustomBinding *current = set->first;
	while (current != NULL && current->key <= key)
	{
		if (current->key == key)
		{
			consoleInput(current->command, GameWorld);
			return true;
		}
		current = current->next;
	}

	return false;
}

FuncResult ConsoleInputEntered(TypedInput *input, World *GameWorld)
{
	if (input->string[0] != '\0')
	{
		char *latest = GetLatestMessageFromLog(&DebugSettings.userInputHistory);
		if (!StringEquals(input->string, latest))
		{
			AddMessageToLog(input->string, LOCAL_CLIENT_ID, &DebugSettings.userInputHistory);
		}
		DebugSettings.userInputHistory.select = -1;

		putConsole("> %s", input->string);
			
		consoleInput(input->string, GameWorld);
		
		DrawMessageLogToText(&DebugSettings.consoleHistory, &DebugSettings.ConsoleText[1]);
	}

	Text *conText = &DebugSettings.ConsoleText[0];
	InitialiseDebugText(conText, "", 0.0, 0.0, 0, DTFORMAT_SCREEN_RELATIVE);
	StartTyping(ScreenData.Window, conText, NULL, &ConsoleInputEntered);

	return LEMON_SUCCESS;
}

void UpdateConsole(SDL_Window *window, TypedInput *input, World *GameWorld)
{
	EnableInput(9);

	if (DebugSettings.consoleOpen == false)
	{
		// open console
		if (ButtonPressed(LMN_CONSOLE_OPEN) && !TextSettings.Typing)
		{
			AcknowledgeButton(LMN_CONSOLE_OPEN);
			DisableInput(9);

			Text *conText = &DebugSettings.ConsoleText[0];
			Text *conHistory = &DebugSettings.ConsoleText[1];

			InitialiseDebugText(conText, "", 0.0, 0.0, 0, DTFORMAT_SCREEN_RELATIVE);
			InitialiseDebugText(conHistory, "", 0.0, 0.0, 0, DTFORMAT_SCREEN_RELATIVE);
    
			DebugSettings.consoleOpen = true;
			DebugSettings.consoleFocus = false;
			StartTyping(window, conText, NULL, &ConsoleInputEntered);

			DrawMessageLogToText(&DebugSettings.consoleHistory, conHistory);
		}

		return;
	}

	if (ButtonPressed(MOUSE_LEFT))
	{
		AcknowledgeButton(MOUSE_LEFT);

		bool xOverlap = getMouseX() > DebugSettings.consoleXPos && getMouseX() < DebugSettings.consoleXPos + (consoleWidth);// * ScreenData.HUDRatioX);
		bool yOverlap = getMouseY() > DebugSettings.consoleYPos && getMouseY() < DebugSettings.consoleYPos + (consoleHeight);// * ScreenData.HUDRatioY);
	
		if (xOverlap && yOverlap)
		{
			DebugSettings.consoleFocus = true;
			PauseTyping(window);
		}
		else
		{
			DebugSettings.consoleFocus = false;
			ResumeTyping(window);
		}
	}

	if (ButtonHeld(MOUSE_LEFT) && DebugSettings.consoleFocus)
	{
		DebugSettings.consoleXPos += getMouseXMotion();
		DebugSettings.consoleYPos += getMouseYMotion();
	}

	if (ButtonPressed(MOUSE_RIGHT) && DebugSettings.consoleFocus)
	{
		AcknowledgeButton(MOUSE_RIGHT);

		DebugSettings.consoleXPos = -(consoleWidth / 2.0);
		DebugSettings.consoleYPos = -(consoleHeight / 2.0);
	}


	char *inputString = input->string;

	if (ButtonPressed(LMN_UPARROW) || getMouseWheelY() > 0.0 || getGamePadRightStickY() > 0.9)
	{
		AcknowledgeButton(LMN_UPARROW);

		if (DebugSettings.consoleFocus || getGamePadRightStickY() > 0.9)
		{
			if (ScrollUpMessageLog(&DebugSettings.consoleHistory))
			{
				DrawMessageLogToText(&DebugSettings.consoleHistory, &DebugSettings.ConsoleText[1]);
			}
		}
		else
		{
			char *next = SelectNextMessageLog(&DebugSettings.userInputHistory);
			
			if (next != NULL && next[0] != '\0')
			{
				strcpy(inputString, next);
				input->index = strlen(inputString);

				SetCursorPos();

				ModifyText(TextSettings.typingText, inputString);
			}
		}
	}

	if (ButtonPressed(LMN_DOWNARROW) || getMouseWheelY() < 0.0 || getGamePadRightStickY() < -0.9)
	{
		AcknowledgeButton(LMN_DOWNARROW);

		if (DebugSettings.consoleFocus || getGamePadRightStickY() < -0.9)
		{
			if (ScrollDownMessageLog(&DebugSettings.consoleHistory))
			{
				DrawMessageLogToText(&DebugSettings.consoleHistory, &DebugSettings.ConsoleText[1]);
			}
		}
		else
		{
			char *prev = SelectPreviousMessageLog(&DebugSettings.userInputHistory);

			if (prev != NULL && prev[0] != '\0')
			{
				strcpy(inputString, prev);
				input->index = strlen(inputString);

				SetCursorPos();

				ModifyText(TextSettings.typingText, inputString);
			}
		}
	}

	// close console
	if (ButtonPressed(LMN_CONSOLE_OPEN))
	{
		RestoreInputLevel(9);
		AcknowledgeButton(LMN_CONSOLE_OPEN);

		DebugSettings.consoleOpen = false;
		StopTyping(window);

		RemoveConsoleText();
	}

	RestoreInputLevel(9);

	return;
}

//to do: fix rendering at alternate screen sizes
void renderConsole(World *GameWorld, SDL_Renderer *Screen)
{
	float xCorrection = (float)(ScreenData.screenWidth / 2);
	float yCorrection = (float)(ScreenData.screenHeight / 2);
	float xRatio = (float)ScreenData.HUDWidth/(float)ScreenData.screenWidth;
	float yRatio = (float)ScreenData.HUDHeight/(float)ScreenData.screenHeight;

	// update position
	Text *conInput = &DebugSettings.ConsoleText[0];
	Text *conHist = &DebugSettings.ConsoleText[1];
	conHist->xPos = (DebugSettings.consoleXPos + insideSpacing) * xRatio;
    conHist->yPos = (DebugSettings.consoleYPos + consoleHeight - insideSpacing) * yRatio;

    conInput->xPos = (DebugSettings.consoleXPos + insideSpacing) * xRatio;
    conInput->yPos = (DebugSettings.consoleYPos) * yRatio;

	SDL_FRect box = {0};

	// render input field
	box.x = (xCorrection + DebugSettings.consoleXPos);
	box.y = (yCorrection - DebugSettings.consoleYPos);

	box.w = consoleWidth;
	box.h = inputFieldHeight;

	if (DebugSettings.consoleFocus)
	{
		SDL_SetRenderDrawColor(Screen, 0x2C, 0x29, 0x29, 0xBB);
	}
	else
	{
		SDL_SetRenderDrawColor(Screen, 0x36, 0x32, 0x32, 0xBB);
	}
	
	SDL_RenderFillRect(Screen, &box);

	// render console
	box.h = consoleHeight;
	box.y -= consoleHeight;
	SDL_SetRenderDrawColor(Screen, 0x1C, 0x19, 0x19, 0xBB);
	SDL_RenderFillRect(Screen, &box);

	return;
}


ConsoleCommand* getConsoleCommand(const char name[])
{
	ConsoleCommand *list = DebugSettings.commands;

	for (int i = 0; i < MAX_CONSOLE_COMMANDS; i++)
	{
		ConsoleCommandFunction command = list[i].function;

		if (command != NULL && strcmp(list[i].name, name) == 0)
		{
			return &list[i];	
		}
	}

	return NULL;
}


ConsoleVariable* GetConsoleVariable(const char name[])
{
	if (name == NULL || name[0] == '\0')
	{
		return NULL;
	}

	int inputLength = strlen(name);
	if (inputLength >= MAX_LEN)
	{
		return NULL;
	}

	int index = hashConVar(name);
	ConsoleVariable *varList = DebugSettings.variableList.variables;

	for (int i = 0; i < MAX_CONSOLE_VARIABLES; i++)
	{
		if (varList[index].name[0] == '\0')
		{
			return NULL;
		}

		if (varList[index].nameLength == inputLength && strcmp(varList[index].name, name) == 0)
		{
			return &varList[index];	
		}

		index = (index + 1) % MAX_CONSOLE_VARIABLES;
	}

	return NULL;	
}

void recordVariableOrder(int index)
{
	int *indices = DebugSettings.variableList.indices;
	int currentCount = DebugSettings.variableList.varCount;
	
	if (currentCount >= 0 && currentCount < MAX_CONSOLE_VARIABLES)
	{
		indices[currentCount] = index;
		DebugSettings.variableList.varCount++;
	}

	return;
}

ConsoleVariable* getUnusedConVar(int hashIndex, const char *newName)
{
	ConsoleVariable *varList = DebugSettings.variableList.variables;

	for (int i = 0; i < MAX_CONSOLE_VARIABLES; i++)
	{
		if (varList[hashIndex].name[0] == '\0')
		{
			recordVariableOrder(hashIndex);

			return &varList[hashIndex];
		}

		if (StringEquals(newName, varList[hashIndex].name))	// already exists
		{
			return NULL;
		}

		//putConsole("%s: Hash collision %d", varList[hashIndex].name, i);

		hashIndex = (hashIndex + 1) % MAX_CONSOLE_VARIABLES;
	}

	return NULL;
}

// console variables cannot be removed once added, but may be added at any time
ConsoleVariable* NewConsoleVariable(const char name[], const char helpString[], ConsoleVariableType valueType, const char value[], ConsoleFlag flags)
{
	if (name == NULL || name[0] == '\0')
	{
		return NULL;
	}

	int index = hashConVar(name);

	ConsoleVariable *variable = getUnusedConVar(index, name);

	if (variable == NULL)
	{
		putConsole("Failed to create '%s' Console Variable!", name);
		return NULL;
	}

	LemonStrncpy(variable->name, name, MAX_LEN);
	StringToLower(variable->name, MAX_LEN);
	variable->nameLength = strlen(variable->name);
	LemonStrncpy(variable->helpString, helpString, CONSOLE_HELP_MAX_LEN);
	variable->valueType = valueType;

	SetConsoleVariable(variable, value);

	variable->flags = flags;

	return variable;
}

int hashConVar(const char name[])
{
	unsigned int hash = 5381;

	int i = 0;

	while (name[i] != '\0' && i < MAX_LEN)
	{
		hash = (hash * 33) + name[i];
		i++;
	}

	return (int)(hash % MAX_CONSOLE_VARIABLES);
}


void SetConsoleVariable(ConsoleVariable *variable, const char value[])
{
	// check if command is allowed to run
	if (variable == NULL || !commandIsAllowed(variable->flags)) 
	{ 
		return; 
	}

	if (variable->valueType == CONVAR_INT || variable->valueType == CONVAR_FLOAT)
	{
		int i = 0;
		while (i < CONVAR_VALUE_LEN && value[i] != '\0')
		{
			if (!inRange(value[i], '0', '9') && value[i] != '.')
			{
				return;
			}
			i++;
		}
	}

	switch (variable->valueType)
	{
	case CONVAR_FLOAT:
		variable->value.fValue = atof(value);
		break;

	case CONVAR_INT:
		variable->value.iValue = atoi(value);
		break;

	case CONVAR_BOOL:
		if (strcmp(value, "true") == 0)
		{
			variable->value.bValue = true;
		}
		else if (strcmp(value, "false") == 0)
		{
			variable->value.bValue = false;
		}
		else
		{
			return;
		}
		break;

	default:
		LemonStrncpy(variable->value.string, value, CONVAR_VALUE_LEN);
		break;
	}


	if ((variable->flags & CONFLAG_NOTIFY) != 0 && (variable->flags & CONFLAG_PROTECTED) == 0)
	{
		char msg[MESSAGE_LENGTH] = {0};
		snprintf(msg, MESSAGE_LENGTH, "'%s' has been set to %s", variable->name, value);
		AddMessageToChat(msg, LOCAL_CLIENT_ID, TickNumber());	
	}

	// sync variable across server
	updateServerConVar(variable);

	return;
}

void SetConVarNamed(const char *name, const char *value)
{
	SetConsoleVariable(GetConsoleVariable(name), value);

	return;
}

int ConVarAsInt(ConsoleVariable *variable)
{
	if (variable == NULL || variable->valueType != CONVAR_INT)
	{
		return 0;
	}

	return variable->value.iValue;
}

int GetConVarAsInt(const char input[])
{
	return ConVarAsInt(GetConsoleVariable(input));
}

float ConVarAsFloat(ConsoleVariable *variable)
{
	if (variable == NULL || variable->valueType != CONVAR_FLOAT)
	{
		return 0.0;
	}

	return variable->value.fValue;
}

float GetConVarAsFloat(const char input[])
{
	return ConVarAsFloat(GetConsoleVariable(input));
}

bool ConVarAsBool(ConsoleVariable *variable)
{
	if (variable == NULL || variable->valueType != CONVAR_BOOL)
	{
		return false;
	}

	return variable->value.bValue;
}

bool GetConVarAsBool(const char input[])
{
	return ConVarAsBool(GetConsoleVariable(input));
}

const char* ConVarAsString(ConsoleVariable *variable)
{
	if (variable == NULL || variable->valueType != CONVAR_STRING)
	{
		return "";
	}

	return variable->value.string;
}

const char* GetConVarAsString(const char input[])
{
	return ConVarAsString(GetConsoleVariable(input));
}

const char* ConVarValueToString(ConsoleVariable *variable, char result[CONVAR_VALUE_LEN])
{
	if (variable == NULL)
	{
		return result;	
	}

	switch(variable->valueType)
	{
	case CONVAR_FLOAT:
		snprintf(result, 32, "%f", variable->value.fValue);
		int index = 30;
		while (index > 3 && result[index - 2] != '.')
		{
			if (result[index] == '0')
			{
				result[index] = '\0';
			}
			index--;
		}
		break;

	case CONVAR_INT:
		snprintf(result, 32, "%d", variable->value.iValue);
		break;

	case CONVAR_BOOL:
		if (variable->value.bValue)
		{
			strcpy(result, "true");
		}
		else
		{
			strcpy(result, "false");
		}
		break;

	default:
		LemonStrncpy(result, variable->value.string, CONVAR_VALUE_LEN);
		return variable->value.string;
	}

	return result;
}

void consoleInput(const char inputSource[], World *GameWorld)
{
	if (inputSource[0] == '\0' || GameWorld == NULL)
	{
		return;
	}

	char command[TYPED_INPUT_MAX_LEN] = {0};
	int inputIndex = -1;

	LemonFile input = {0};
	input.type = FAKE_FILE;
	input.loaded = command;

	do {
		inputIndex++;

		input.size = CopyStringUntil(&inputSource[inputIndex], command, ';', TYPED_INPUT_MAX_LEN);
		inputIndex += input.size;
	
		executeCommand(input, GameWorld);
	} while (inputSource[inputIndex] == ';');


	return;
}

void executeCommand(LemonFile input, World *GameWorld)
{
	char commandName[MAX_LEN] = {0};

	getNextArg(&input, commandName, MAX_LEN);
	StringToLower(commandName, MAX_LEN);

	ConsoleCommand *command = getConsoleCommand(commandName);

	if (command != NULL)
	{
		// check if command is allowed to run
		if (!commandIsAllowed(command->flags)) 
		{ 
			putConsole("Can't run %s", input);
			return; 
		}

		sendServerCommand(command, input);

		if (command->function(&input, GameWorld) != LEMON_SUCCESS)
		{
			putConsole("command unrecognised");
		}

		return;	
	}
	

	ConsoleVariable *variable = GetConsoleVariable(commandName);

	if (variable == NULL)
	{
		putConsole("command unrecognised");
		return;
	}

	char arg[CONVAR_VALUE_LEN] = {0};
	getNextArg(&input, arg, CONVAR_VALUE_LEN);
	if (arg[0] > 32)
	{
		SetConsoleVariable(variable, arg);
	}
	else 
	{
		// no value given, show current value if allowed
		char number[CONVAR_VALUE_LEN] = {0};
		ConVarValueToString(variable, number);

		if ((variable->flags & CONFLAG_PROTECTED) == 0)
		{
			putConsole("'%s' value: %s", variable->name, number);
		}
		else
		{
			putConsoleError("This variable is protected!");
		}
	}


	return;
}

bool commandIsAllowed(ConsoleFlag input)
{
	if ((input & CONFLAG_SERVER_SIDE) != 0 && Networking.connectMode == CLIENT)
	{
		putConsole("This command can only be run by the server!");
		return false;
	}

	if (DEBUG_MODE)
	{
		return true;
	}

	if ((input & CONFLAG_CHEAT) != 0 && !GetConVarAsBool("cheats"))
	{
		putConsole("This command requires cheats to be enabled!"); 
		return false;
	}

	return true;
}

void InitialiseConsoleVariables(ConsoleVariableList *list)
{
	ConsoleVariable *conVarList = list->variables;
	memset(conVarList, 0, MAX_CONSOLE_VARIABLES * sizeof(ConsoleVariable));

	for (int i = 0; i < MAX_CONSOLE_VARIABLES; i++)
	{
		list->indices[i] = -1;
	}

	list->varCount = 0;

	return;
}

FuncResult ConsoleCommand_Version(LemonFile *input, World *GameWorld)
{
	putConsole("\n%s\n%s\nScript Version: %s", LEMON_ENGINE_INFO, LEMON_VERSION, LEMON_SCRIPT_VERSION);
	if (DEBUG_MODE)
	{
		putConsole("Running in Debug mode");
	}

	return LEMON_SUCCESS;
}

FuncResult ConsoleCommand_Quit(LemonFile *input, World *GameWorld)
{
	GameWorld->GameState = CLOSE_GAME;

	return LEMON_SUCCESS;
}

FuncResult ConsoleCommand_Restart(LemonFile *input, World *GameWorld)
{
	StartGame(GameWorld);
	SetTickNumber(0);

	return LEMON_SUCCESS;
}

FuncResult ConsoleCommand_Clear(LemonFile *input, World *GameWorld)
{
	InitialiseMessageLog(&DebugSettings.consoleHistory, consoleLinesDisplayed);
	DrawMessageLogToText(&DebugSettings.consoleHistory, &DebugSettings.ConsoleText[1]);

	return LEMON_SUCCESS;
}


FuncResult ConsoleCommand_Say(LemonFile *input, World *GameWorld)
{
	char buffer[TYPED_INPUT_MAX_LEN] = {0};
	getNextArg(input, buffer, TYPED_INPUT_MAX_LEN);

	Message(buffer, Networking.clientID, GameWorld);

	return LEMON_SUCCESS;
}

FuncResult ConsoleCommand_SayText(LemonFile *input, World *GameWorld)
{
	char buffer[TYPED_INPUT_MAX_LEN] = {0};
	getNextArg(input, buffer, TYPED_INPUT_MAX_LEN);

	int preset = getNextArgInt(input);

	char portrait[TYPED_INPUT_MAX_LEN] = {0};
	getNextArg(input, portrait, TYPED_INPUT_MAX_LEN);

	SayText(buffer, portrait, preset, GameWorld);

	return LEMON_SUCCESS;
}

FuncResult ConsoleCommand_OpenServer(LemonFile *input, World *GameWorld)
{
	char address[TYPED_INPUT_MAX_LEN] = {0};
	getNextArg(input, address, TYPED_INPUT_MAX_LEN);

	if (strcmp(address, "test") == 0)
	{
		openServer(NULL, 2000, GameWorld);

		return LEMON_SUCCESS;
	}

	Uint16 portNumber = (Uint16)getNextArgInt(input);

	openServer(address, portNumber, GameWorld);

	return LEMON_SUCCESS;
}

FuncResult ConsoleCommand_CloseServer(LemonFile *input, World *GameWorld)
{
	closeServer();	

	return LEMON_SUCCESS;
}

FuncResult ConsoleCommand_Connect(LemonFile *input, World *GameWorld)
{
	char address[TYPED_INPUT_MAX_LEN] = {0};
	getNextArg(input, address, TYPED_INPUT_MAX_LEN);

	if (strcmp(address, "test") == 0)
	{
		connect("127.0.0.1", 2000);

		return LEMON_SUCCESS;
	}

	Uint16 portNumber = (Uint16)getNextArgInt(input);

	connect(address, portNumber);

	return LEMON_SUCCESS;
}

FuncResult ConsoleCommand_Disconnect(LemonFile *input, World *GameWorld)
{
	disconnect();

	return LEMON_SUCCESS;
}

FuncResult ConsoleCommand_Kick(LemonFile *input, World *GameWorld)
{
	if (hasNextArgNumber(input))
	{
		int clientId = getNextArgInt(input);
		KickClientID(clientId);
	}
	else
	{
		char username[TYPED_INPUT_MAX_LEN] = {0};
		getNextArg(input, username, TYPED_INPUT_MAX_LEN);
		KickClient(username);
	}
	
	return LEMON_SUCCESS;
}

FuncResult ConsoleCommand_ResetBlacklist(LemonFile *input, World *GameWorld)
{
	if (Networking.connectMode != SERVER)
	{
		putConsole("");

		return LEMON_SUCCESS;
	}

	for (int i = 0; i < MAX_BLOCKED_CLIENTS; i++)
	{
		if (Networking.blockedIPs[i] != NULL)
		{
			NET_UnrefAddress(Networking.blockedIPs[i]);
			Networking.blockedIPs[i] = NULL;
		}
	}

	return LEMON_SUCCESS;
}

FuncResult ConsoleCommand_ServerPassword(LemonFile *input, World *GameWorld)
{
	char arg[TYPED_INPUT_MAX_LEN];
	getNextArg(input, arg, TYPED_INPUT_MAX_LEN);
	sendServerPassword(arg);

	return LEMON_SUCCESS;
}


FuncResult ConsoleCommand_SetUsername(LemonFile *input, World *GameWorld)
{
	char arg[TYPED_INPUT_MAX_LEN];
	getNextArg(input, arg, TYPED_INPUT_MAX_LEN);
	setMyUsername(arg);

	return LEMON_SUCCESS;
}

// convar
// FuncResult ConsoleCommand_SetNetworkUpdateRate(LemonFile *input, World *GameWorld)
// {
// 	float time = fClamp(getNextArgFloat(input), 0.001, 1.0);
// 	Networking.secondsBetweenUpdates = time;

// 	return LEMON_SUCCESS;
// }

// convar
// FuncResult ConsoleCommand_SetTimeOut(LemonFile *input, World *GameWorld)
// {
// 	Networking.connectionTimeout = fClamp(getNextArgFloat(input), 0.1, 60.0);

// 	return LEMON_SUCCESS;
// }


FuncResult ConsoleCommand_Fullscreen(LemonFile *input, World *GameWorld)
{
	if (ScreenData.Fullscreen)
	{
		disableFullscreen(GameWorld);
	}
	else
	{
		char flag[TYPED_INPUT_MAX_LEN] = {0};
		getNextArg(input, flag, TYPED_INPUT_MAX_LEN);

		if (strcmp(flag, "-scaled") == 0)
		{
			enableFullscreenScaled(GameWorld);
		}
		else
		{
			enableFullscreen(GameWorld);
		}
	}

	return LEMON_SUCCESS;
}

// convar
FuncResult ConsoleCommand_Show(LemonFile *input, World *GameWorld)
{
	char arg[TYPED_INPUT_MAX_LEN] = {0};
	getNextArg(input, arg, TYPED_INPUT_MAX_LEN);
	StringToLower(arg, TYPED_INPUT_MAX_LEN);

	if (strcmp(arg, "events") == 0)
	{
		DebugSettings.showEvents = getNextArgBool(input);
	}
	else if (strcmp(arg, "sceneactions") == 0)
	{
		DebugSettings.showSceneActions = getNextArgBool(input);
	}
	else if (strcmp(arg, "spritesets") == 0)
	{
		DebugSettings.showSpriteset = getNextArgBool(input);
	}
	else if (strcmp(arg, "errors") == 0)
	{
		DebugSettings.showErrors = getNextArgBool(input);
	}
	else
	{
		return INVALID_DATA;
	}

	return LEMON_SUCCESS;
}

FuncResult ConsoleCommand_Vsync(LemonFile *input, World *GameWorld)
{
	setVsync(getNextArgBool(input));

	return LEMON_SUCCESS;
}

FuncResult ConsoleCommand_Debug(LemonFile *input, World *GameWorld)
{
	DebugSettings.DebugTextDisplayMode = getNextArgInt(input);
	RemoveObjectDebugTexts();

	return LEMON_SUCCESS;
}

// convar
FuncResult ConsoleCommand_Fps(LemonFile *input, World *GameWorld)
{
	DebugSettings.FPSCounter = getNextArgBool(input);

	return LEMON_SUCCESS;
}

// convar
FuncResult ConsoleCommand_Draw(LemonFile *input, World *GameWorld)
{
	char arg[TYPED_INPUT_MAX_LEN] = {0};
	getNextArg(input, arg, TYPED_INPUT_MAX_LEN);

	if (strcmp(arg, "hitboxes") == 0 || strcmp(arg, "hitbox") == 0)
	{
		RenderSettings.drawHitboxes = getNextArgBool(input);
	}
	else if (strcmp(arg, "bsp") == 0)
	{
		RenderSettings.drawBSP = getNextArgBool(input);
	}
	else if (strcmp(arg, "sprites") == 0)
	{
		RenderSettings.drawSprites = getNextArgBool(input);
	}
	else if (strcmp(arg, "background") == 0)
	{
		RenderSettings.drawBackGround = getNextArgBool(input);
	}
	else if (strcmp(arg, "camviews") == 0)
	{
		RenderSettings.drawCamViews = getNextArgBool(input);
	}
	else if (strcmp(arg, "hud") == 0)
	{
		RenderSettings.drawHUD = getNextArgBool(input);
	}
	else if (strcmp(arg, "particles") == 0)
	{
		RenderSettings.drawParticles = getNextArgBool(input);
	}
	else
	{
		return INVALID_DATA;
	}

	return LEMON_SUCCESS;
}

// convar
FuncResult ConsoleCommand_HitboxThickness(LemonFile *input, World *GameWorld)
{
	RenderSettings.HitboxThickness = getNextArgInt(input);

	return LEMON_SUCCESS;
}


FuncResult ConsoleCommand_UsedMemory(LemonFile *input, World *GameWorld)
{
	ObjectManager *ObjectList = &GameWorld->ObjectList;
	char arg[TYPED_INPUT_MAX_LEN] = {0};

	getNextArg(input, arg, TYPED_INPUT_MAX_LEN);
	double total = 0.0;

	if (strcmp(arg, "text") == 0)
	{
		total = (double)sizeof(TextSettings);
	}
	else if (strcmp(arg, "consolevariable") == 0)
	{
		total = (double)sizeof(ConsoleVariable);
	}
	else if (strcmp(arg, "network") == 0)
	{
		total = (double)sizeof(NetworkData);
	}
	else if (strcmp(arg, "networkpacket") == 0)
	{
		total = (double)sizeof(NetworkPacket);
	}
	else if (strcmp(arg, "textboxes") == 0)
	{
		putConsole("TextBox size: %d", sizeof(TextBox));
		putConsole("TextBox data size: %d", sizeof(union TextTypeData));
		return LEMON_SUCCESS;
	}
	else if (strcmp(arg, "debug") == 0)
	{
		total = (double)sizeof(DebugSettings);
	}
	else if (strcmp(arg, "world") == 0 || strcmp(arg, "gameworld") == 0)
	{
		total = (double)sizeof(World);
	}
	else if (strcmp(arg, "objlist") == 0 || strcmp(arg, "objectlist") == 0)
	{
		total = (double)sizeof(ObjectManager);
	}
	else if (strcmp(arg, "components") == 0 || strcmp(arg, "comps") == 0)
	{
		putConsole("Component size: %d", sizeof(ComponentType));
		total = (double)sizeof(ComponentData);
	}
	else if (strcmp(arg, "objects") == 0)
	{
		putConsole("Object data size: %d", sizeof(Object));
		total = (double)sizeof(ObjectList->Objects);
	}
	// else if (strcmp(arg, "displays") == 0)
	// {
	// 	putConsole("Display data size: %d", sizeof(DisplayData));
	// 	total = (double)sizeof(ObjectList->Displays);
	// }
	// else if (strcmp(arg, "physboxes") == 0 || strcmp(arg, "physicsboxes") == 0)
	// {
	// 	putConsole("PhysicsBox data size: %d", sizeof(PhysicsBox));
	// 	total = (double)sizeof(ObjectList->PhysicsBoxes);
	// }
	else if (strcmp(arg, "sceneactions") == 0)
	{
		putConsole("SceneAction data size: %d  SceneAction count: %d", sizeof(SceneAction), GameWorld->SceneManager.SceneActionCount);
		total = (double)(sizeof(SceneAction) * GameWorld->SceneManager.SceneActionCount);
	}
	else if (strcmp(arg, "events") == 0)
	{
		putConsole("GameEvent data size: %d", sizeof(GameEvent));
		total = (double)(sizeof(GameEvent) * MAX_QUEUED_GAME_EVENTS);
	}
	else if (strcmp(arg, "player") == 0)
	{
		total = (double)(sizeof(PlayerData));
	}
	else if (strcmp(arg, "consolevariable") == 0)
	{
		total = (double)(sizeof(ConsoleVariable));
	}
	else if (strcmp(arg, "consolecommand") == 0)
	{
		total = (double)(sizeof(ConsoleCommand));
	}
	else if (strcmp(arg, "gameflag") == 0)
	{
		total = (double)(sizeof(GameFlag));
	}
	else if (strcmp(arg, "animations") == 0)
	{
		SpriteSet *set = ObjectList->spriteSets.start;
		int setCount = 0;
		int animCount = 0;
		int frameCount = 0;
		int spriteCount = 0;
		double textureData = 0;

		float width = 0;
		float height = 0;

		if (EngineSettings.DefaultTexture != NULL)
		{
			spriteCount++;
			SDL_GetTextureSize(EngineSettings.DefaultTexture->texture, &width, &height);
			textureData += width * height;
		}

		while (set != NULL)
		{
			Animation *anim = set->Animations;
			while (anim != NULL)
			{
				frameCount += anim->frameCount;
				
				anim = anim->nextAnimation;
				animCount++;
			}

			Sprite *spriteList = set->spriteSet;
			for (int i = 0; i < set->spriteCount; i++)
			{
				SDL_GetTextureSize(spriteList[i].texture, &width, &height);
				textureData += width * height;
				spriteCount++;
			}


			set = set->nextSet;
			setCount++;
		}

		putConsole("Spritesets: %d * %d (%.2lfkb)  Animations: %d * %d (%.2lfkb) AnimationFrames: %d * %d (%.2lfkb)  Sprites: %d * %d (%.2lfkb) \nTexture data estimate: %.2lfkb", 
			setCount, sizeof(SpriteSet), ((double)setCount * sizeof(SpriteSet)) / 1024.0, animCount, sizeof(Animation), ((double)animCount * sizeof(Animation)) / 1024.0, 
			frameCount, sizeof(AnimationFrame), ((double)frameCount * sizeof(AnimationFrame)) / 1024.0, spriteCount, sizeof(Sprite), ((double)spriteCount * sizeof(Sprite)) / 1024.0, 
			textureData / 1024.0);
		total = (double)((sizeof(SpriteSet) * setCount) + (sizeof(Animation) * animCount) + (sizeof(AnimationFrame) * frameCount) + (sizeof(Sprite) * spriteCount)) + textureData;
	}
	else
	{
		return INVALID_DATA;
	}
	
	putConsole("Total used: %lf bytes => %.2lfkb", total, total / 1024.0);

	return LEMON_SUCCESS;
}

FuncResult ConsoleCommand_AddObject(LemonFile *input, World *GameWorld)
{
	int ID = getNextArgInt(input);
	int args[5] = {0};
	for (int i = 0; i < 5; i++)
	{
		args[i] = getNextArgInt(input);
	}

	Object *newObject = AddObject(GameWorld, ID, args[0], args[1], args[2], args[3], args[4]);

	if (newObject == NULL)
	{
		return LEMON_SUCCESS;
	}

	char flag[TYPED_INPUT_MAX_LEN] = {0};
	getNextArg(input, flag, TYPED_INPUT_MAX_LEN);

	if (StringEquals(flag, "-setname"))
	{
		getNextArg(input, flag, TYPED_INPUT_MAX_LEN);
		SetObjectName(newObject, flag);
	}

	return LEMON_SUCCESS;
}

FuncResult ConsoleCommand_SetObjectPos(LemonFile *input, World *GameWorld)
{
	Object *object = getNextArgObject(input, GameWorld);
	if (object == NULL)
	{
		return INVALID_DATA;
	}

	float x = getNextArgFloat(input);
	float y = getNextArgFloat(input);

	GoTo(object, x, y);	

	char flag[TYPED_INPUT_MAX_LEN] = {0};
	getNextArg(input, flag, TYPED_INPUT_MAX_LEN);

	if (strcmp(flag, "-snaptogrid") == 0 || strcmp(flag, "-grid") == 0)
	{
		snapPositionToTileGrid(object);
	}
	
	return LEMON_SUCCESS;
}

FuncResult ConsoleCommand_ObjectInfo(LemonFile *input, World *GameWorld)
{
	Object *object = getNextArgObject(input, GameWorld);
	if (object == NULL)
	{
		return INVALID_DATA;
	}

	displayObjectInfoConsole(object);

	return LEMON_SUCCESS;
}


void displayObjectInfoConsole(Object *input)
{
	if (input == NULL)
	{
		return;
	}

	putConsole("\nObject Information: \nName: '%s'\nID: %d (%s)", input->name, input->ObjectID, getObjectIDName(input->ObjectID));
	putConsole("Index: %d \nCurrent State: %d (%s)", input->index, input->State, getObjectStateName(input->State));

	Layer objLayer = getDisplayLayer(input);
	putConsole("XPos: %.2f  YPos: %.2f \nLayer: %d (%s)", input->ObjectBox.xPos, input->ObjectBox.yPos, objLayer, getLayerName(objLayer));

	if (input->Parent == NULL)
	{
		putConsole("Parent: \n    None");
	}
	else
	{
		Object *parent = input->Parent;
		putConsole("Parent: \n    Name: %s \n    ID: %d (%s)", parent->name, parent->ObjectID, getObjectIDName(parent->ObjectID));
		putConsole("    Index: %d \n    Current State: %d (%s)", parent->index, parent->State, getObjectStateName(parent->State));
	}
}

FuncResult ConsoleCommand_BackGround(LemonFile *input, World *GameWorld)
{
	if (hasNextArgNumber(input))
	{
		int ID = getNextArgInt(input);
		int set = getNextArgInt(input);

		SwitchBackGroundSprite(ID, set, &GameWorld->WorldBackground);
	}
	else
	{
		char name[TYPED_INPUT_MAX_LEN] = {0};
		getNextArg(input, name, TYPED_INPUT_MAX_LEN);
		int set = getNextArgInt(input);

		if (SwitchBackGroundSpriteByName(name, set, &GameWorld->WorldBackground) != LEMON_SUCCESS)
		{
			loadTileSetBackground(name, set, &GameWorld->WorldBackground);
		}
	}

	
	return LEMON_SUCCESS;
}

FuncResult ConsoleCommand_Level(LemonFile *input, World *GameWorld)
{
	int level = getNextArgInt(input);
	loadLevel(level, GameWorld);

	return LEMON_SUCCESS;
}

FuncResult ConsoleCommand_Event(LemonFile *input, World *GameWorld)
{
	GameEvent newEvent;
	getNextArgGameEvent(input, &newEvent);	// load event data (may be empty)

	triggerGameEvent(&newEvent, GameWorld);		// run it who cares

	return LEMON_SUCCESS;
}

FuncResult ConsoleCommand_List(LemonFile *input, World *GameWorld)
{
	ObjectManager *ObjectList = &GameWorld->ObjectList;
	char arg[TYPED_INPUT_MAX_LEN] = {0};

	getNextArg(input, arg, TYPED_INPUT_MAX_LEN);

	if (strcmp(arg, "object") == 0 || strcmp(arg, "objects") == 0)
	{
		Object *cursor = ObjectList->firstObject;

		while (cursor != NULL)
		{
			putConsole("%s - Index: %d  ID: %d (%s)  State: %d (%s)", 
				cursor->name, cursor->index, cursor->ObjectID, getObjectIDName(cursor->ObjectID), cursor->State, getObjectStateName(cursor->State));
			cursor = cursor->nextObject;
		}
	}
	else if (strcmp(arg, "text") == 0)
	{
		printTextListinfo(&GameWorld->TextSystem, "TextList");
	}
	else if (strcmp(arg, "fonts") == 0)
	{
		Font *list = GameWorld->TextSystem.fonts;

		for (int i = 0; i < MAX_LOADED_FONTS; i++)
		{
			if (list[i].font != NULL)
			{
				putConsole("Slot %d '%s'  ", i, list[i].name);
			}
			else
			{
				putConsole("Slot %d (Empty)", i);
			}
		}
	}
	else if (strcmp(arg, "debugtext") == 0)
	{
		printTextListinfo(&DebugSettings.DebugTexts, "Debug Textlist");
	}
	else if (strcmp(arg, "spritesets") == 0)
	{
		SpriteSet *set = ObjectList->spriteSets.start;
		putConsole("Spritesets loaded:");

		while (set != NULL)
		{
			putConsole("Spriteset: %d (%s)", set->setID, getObjectIDName(set->setID));
			set = set->nextSet;
		}
	}
	else if (strcmp(arg, "camviews") == 0 || strcmp(arg, "cameraviews") == 0)
	{
		printCameraViewInfo(&GameWorld->CameraViews);
	}
	else if (strcmp(arg, "layers") == 0)
	{
		for (int i = BACKGROUND; i < LAYER_COUNT; i++)
		{
			putConsole("%d: %s", i, getLayerName(i));
		}
	}
	else if (strcmp(arg, "gameflags") == 0)
	{
		for (int i = 0; i < GAME_FLAG_COUNT; i++)
		{
			if (GameFlags[i].name[0] != '\0')
			{
				putConsole("(%d)\"%s\": %d", i, GameFlags[i].name, GameFlags[i].value);
			}
		}
	}
	else if (strcmp(arg, "binds") == 0)
	{
		CustomBinding *current = DebugSettings.bindings.first;
		int count = 0;
		while (current != NULL && count < DebugSettings.bindings.count)
		{
			putConsole("Key: %d  Command: \"%s\"", current->key, current->command);

			current = current->next;
			count++;
		}
	}
	else if (StringEquals(arg, "clients"))
	{
		putConsole("Server: %s", Networking.serverUsername);

		for (int i = 0; i < MAX_CLIENTS; i++)
		{
			if (Networking.Clients[i].username[0] != '\0')
			{
				putConsole("%d: %s", i, Networking.Clients[i].username);
			}
		}
	}
	else
	{
		return INVALID_DATA;
	}

	return LEMON_SUCCESS;
}

FuncResult ConsoleCommand_CamView(LemonFile *input, World *GameWorld)
{
	char arg[TYPED_INPUT_MAX_LEN] = {0};
	getNextArg(input, arg, TYPED_INPUT_MAX_LEN);
		
	if (strcmp(arg, "clear") == 0)
	{
		removeAllCameraViews(GameWorld);
	}
	else if (strcmp(arg, "add") == 0)
	{
		float camX = getNextArgFloat(input);
		float camY = getNextArgFloat(input);				

		float screenX = getNextArgFloat(input);
		float screenY = getNextArgFloat(input);
		float width = getNextArgFloat(input);
		float height = getNextArgFloat(input);

		char flag[TYPED_INPUT_MAX_LEN] = {0};
		getNextArg(input, flag, TYPED_INPUT_MAX_LEN);

		if (strcmp(flag, "-main") == 0)
		{
			addMainCameraView(screenX, screenY, width, height, GameWorld);
		}
		else
		{
			addCameraView(camX, camY, GameWorld->MainCamera.width, GameWorld->MainCamera.height, screenX, screenY, width, height, GameWorld);
		}
	}
	else if (strcmp(arg, "attach") == 0)
	{
		int index = getNextArgInt(input);
		Object *attach = getNextArgObject(input, GameWorld);
		
		if (attach == NULL)
		{
			return INVALID_DATA;
		}

		attachCameraViewToObject(getCameraView(GameWorld, index), attach);
	}
	else if (strcmp(arg, "setrefresh") == 0)
	{
		int index = getNextArgInt(input);
		CameraView *camView = getCameraView(GameWorld, index);

		if (camView == NULL)
		{
			return INVALID_DATA;
		}

		camView->ticksUntilRefresh = getNextArgInt(input);
	}
	else
	{
		return INVALID_DATA;
	}

	return LEMON_SUCCESS;
}

FuncResult ConsoleCommand_AddText(LemonFile *input, World *GameWorld)
{
	char text[TYPED_INPUT_MAX_LEN];
	getNextArg(input, text, TYPED_INPUT_MAX_LEN);
	float xPos = getNextArgFloat(input);
	float yPos = getNextArgFloat(input);
	Text *newtext = AddText(text, xPos, yPos, GameWorld);

	if (newtext != NULL)
	{
		getNextArg(input, text, TYPED_INPUT_MAX_LEN);
		AttachTextToObject(newtext, FindObject(text, GameWorld));

		if (hasNextArgNumber(input))
		{
			float transparency = getNextArgFloat(input);
			SetTextTransparency(newtext, transparency);
		}
	}

	return LEMON_SUCCESS;
}

FuncResult ConsoleCommand_Sound(LemonFile *input, World *GameWorld)
{
	char arg[TYPED_INPUT_MAX_LEN] = {0};
	getNextArg(input, arg, TYPED_INPUT_MAX_LEN);
	StringToLower(arg, TYPED_INPUT_MAX_LEN);

	if (strcmp(arg, "play") == 0)
	{
		char name[TYPED_INPUT_MAX_LEN] = {0};
		getNextArg(input, name, TYPED_INPUT_MAX_LEN);
		float volume = getNextArgFloat(input);
		if (volume < 0.001)
		{
			volume = 1.0;
		}

		ChannelName channel = getNextArgInt(input);

		if (PlaySound(name, volume, channel) == NULL)
		{
			putConsole("Couldn't play or find '%s'", name);
		}

	}
	else if (strcmp(arg, "cache") == 0)
	{
		putConsoleCachedSounds();
	}
	else if (strcmp(arg, "stopchannel") == 0)
	{
		int channel = getNextArgInt(input);

		StopAudioInChannel(channel);
	}
	else if (strcmp(arg, "stopall") == 0 || strcmp(arg, "StopAllAudio") == 0)
	{
		StopAllAudio();
	}
	else if (strcmp(arg, "setvolume") == 0)
	{
		SetAllVolume(getNextArgFloat(input));
	}
	else
	{
		return INVALID_DATA;
	}

	return LEMON_SUCCESS;
}

FuncResult ConsoleCommand_Cutscene(LemonFile *input, World *GameWorld)
{
	char arg[TYPED_INPUT_MAX_LEN] = {0};
	getNextArg(input, arg, TYPED_INPUT_MAX_LEN);

	if (strcmp(arg, "play") == 0)
	{
		getNextArg(input, arg, TYPED_INPUT_MAX_LEN);

		PlayCutscene(arg, GameWorld);
	}
	else if (strcmp(arg, "stop") == 0)
	{
		if (GameWorld->SceneManager.ActionQueue != NULL)
		{
			EndCutscene(GameWorld);
			GameWorld->MainCamera.CameraMode = FOLLOW_PLAYER;
		}
	}
	else if (StringEquals(arg, "list"))
	{
		SceneAction *current = GameWorld->SceneManager.nextAction;
		putConsole("Playing cutscene %s", GameWorld->SceneManager.CurrentCutscene);
		while (current != NULL)
		{
			putConsole("\n %s", GetSceneActionName(current->ActionID));
			current = current->nextAction;
		}
	}
	else
	{
		return INVALID_DATA;
	}

	return LEMON_SUCCESS;
}

FuncResult ConsoleCommand_Load(LemonFile *input, World *GameWorld)
{
	char arg[TYPED_INPUT_MAX_LEN] = {0};
	getNextArg(input, arg, TYPED_INPUT_MAX_LEN);

	if (strcmp(arg, "spriteset") == 0)
	{
		int ID = getNextArgInt(input);

		loadSpriteSet(&GameWorld->ObjectList, ID);
	}
	else if (strcmp(arg, "audio") == 0)
	{
		getNextArg(input, arg, TYPED_INPUT_MAX_LEN);

		loadAudio(arg);
	}
	else
	{
		return INVALID_DATA;
	}

	return LEMON_SUCCESS;
}

FuncResult ConsoleCommand_DebugText(LemonFile *input, World *GameWorld)
{
	char arg[TYPED_INPUT_MAX_LEN] = {0};
	getNextArg(input, arg, TYPED_INPUT_MAX_LEN);

	if (strcmp(arg, "info") == 0)
	{
		printTextListinfo(&DebugSettings.DebugTexts, "TextList");
	}
	else 
	{
		return INVALID_DATA;
	}

	return LEMON_SUCCESS;
}

FuncResult ConsoleCommand_Pause(LemonFile *input, World *GameWorld)
{
	DebugSettings.PauseEngine = (DebugSettings.PauseEngine + 1) % 2;

	if (DebugSettings.PauseEngine == 1)
	{
		putConsoleTS("Engine is now paused.");
	}
	else
	{
		putConsoleTS("Engine is now unpaused.");
	}

	return LEMON_SUCCESS;
}

FuncResult ConsoleCommand_SetPos(LemonFile *input, World *GameWorld)
{
	float x = getNextArgFloat(input);
	float y = getNextArgFloat(input);

	GoTo(GameWorld->Player.PlayerPtr, x, y);

	return LEMON_SUCCESS;
}

FuncResult ConsoleCommand_SetCamPos(LemonFile *input, World *GameWorld)
{
	float x = getNextArgFloat(input);
	float y = getNextArgFloat(input);

	setCameraPos(&GameWorld->MainCamera, x, y);

	return LEMON_SUCCESS;
}

FuncResult ConsoleCommand_SetCamZoom(LemonFile *input, World *GameWorld)
{
	float zoomX = getNextArgFloat(input);
	float zoomY = getNextArgFloat(input);

	SetCameraZoom(&GameWorld->MainCamera, zoomX, zoomY);

	return LEMON_SUCCESS;
}

FuncResult ConsoleCommand_SetTickRate(LemonFile *input, World *GameWorld)
{
	int rate = getNextArgInt(input);

	setTickRate(rate);

	return LEMON_SUCCESS;
}

FuncResult ConsoleCommand_Save(LemonFile *input, World *GameWorld)
{
	int save = getNextArgInt(input);
	saveGame(save, GameWorld);

	return LEMON_SUCCESS;
}

FuncResult ConsoleCommand_SaveSettings(LemonFile *input, World *GameWorld)
{
	int save = getNextArgInt(input);
	saveSettings(save, GameWorld);

	return LEMON_SUCCESS;
}

FuncResult ConsoleCommand_LoadSave(LemonFile *input, World *GameWorld)
{
	int save = getNextArgInt(input);
	loadSave(save, GameWorld);

	return LEMON_SUCCESS;
}

FuncResult ConsoleCommand_LoadSettings(LemonFile *input, World *GameWorld)
{
	loadSettings(getNextArgInt(input), GameWorld);

	return LEMON_SUCCESS;
}

FuncResult ConsoleCommand_AddGameFlag(LemonFile *input, World *GameWorld)
{
	char name[TYPED_INPUT_MAX_LEN] = {0};

	getNextArg(input, name, TYPED_INPUT_MAX_LEN);

	int startVal = getNextArgInt(input);

	AddGameFlag(name, startVal);

	return LEMON_SUCCESS;
}

FuncResult ConsoleCommand_SetGameFlag(LemonFile *input, World *GameWorld)
{
	int index;

	if (hasNextArgNumber(input))
	{
		index = getNextArgInt(input);
	}
	else
	{
		char name[TYPED_INPUT_MAX_LEN] = {0};
		getNextArg(input, name, TYPED_INPUT_MAX_LEN);
		index = GetGameFlag(name);
	}

	int newValue = getNextArgInt(input);

	if (index < 0 || index >= GAME_FLAG_COUNT)
	{
		putConsole("GameFlag does not exist");
		return LEMON_SUCCESS;
	}

	GameFlags[index].value = newValue;
	updateServerFlag(&GameFlags[index]);

	return LEMON_SUCCESS;
}

FuncResult ConsoleCommand_CheckGameFlag(LemonFile *input, World *GameWorld)
{
	int index;

	if (hasNextArgNumber(input))
	{
		index = getNextArgInt(input);
	}
	else
	{
		char name[TYPED_INPUT_MAX_LEN] = {0};
		getNextArg(input, name, TYPED_INPUT_MAX_LEN);
		index = GetGameFlag(name);
	}

	if (index < 0 || index >= GAME_FLAG_COUNT)
	{
		putConsole("GameFlag does not exist");
	}
	else
	{
		putConsole("(%d)\"%s\": %d", index, GameFlags[index].name, GameFlags[index].value);
	}

	return LEMON_SUCCESS;
}


FuncResult ConsoleCommand_Help(LemonFile *input, World *GameWorld)
{
	char arg[TYPED_INPUT_MAX_LEN] = {0};
	getNextArg(input, arg, TYPED_INPUT_MAX_LEN);

	if (arg[0] != '\0')
	{
		ConsoleCommand *command = getConsoleCommand(arg);
		if (command != NULL)
		{
			putConsole("%s - %s", command->formatString, command->helpString);

			return LEMON_SUCCESS;
		}

		ConsoleVariable *variable = GetConsoleVariable(arg);
		if (variable != NULL)
		{
			putConsole("%s - %s", variable->name, variable->helpString);

			return LEMON_SUCCESS;
		}

		putConsole("Couldn't find any command/variable with the name '%s'", arg);
	}

	ConsoleCommand *commands = DebugSettings.commands;

	// find matching command to print help string for
	for (int i = 0; i < MAX_CONSOLE_COMMANDS; i++)
	{
		if (commands[i].name[0] != '\0')
		{
			putConsole("%s - %s", commands[i].formatString, commands[i].helpString);
		}
	}

	ConsoleVariable *variables = DebugSettings.variableList.variables;
	int *indices = DebugSettings.variableList.indices;

	// find matching command to print help string for
	for (int i = 0; i < MAX_CONSOLE_VARIABLES && indices[i] >= 0; i++)
	{
		int varIndex = indices[i];
		putConsole("%s - %s", variables[varIndex].name, variables[varIndex].helpString);
	}

	return LEMON_SUCCESS;
}

FuncResult ConsoleCommand_Noclip(LemonFile *input, World *GameWorld)
{
	if (GameWorld->Player.PlayerPtr == NULL)
	{
		putConsole("No Player character found!");
		DebugSettings.noclip = false;
		return LEMON_SUCCESS;
	}

	PhysicsComponent *phys = getPhysicsComponent(GameWorld->Player.PlayerPtr, GameWorld);

	if (phys == NULL)
	{
		putConsoleError("No physics component on player!");
		DebugSettings.noclip = false;
		return LEMON_SUCCESS;
	}

	DebugSettings.noclip = !DebugSettings.noclip;
	PhysicsBox *PlayerBox = getBox(GameWorld->Player.PlayerPtr);

	if (DebugSettings.noclip == true)
	{
		putConsole("NoClip is on");

		PlayerBox->solid = UNSOLID;
		phys->gravity = false;	
	}
	else
	{
		putConsole("NoClip is off");

		PlayerBox->solid = BODY;
		phys->gravity = true;
	}
	
	return LEMON_SUCCESS;
}

FuncResult ConsoleCommand_MaxRenderedObjects(LemonFile *input, World *GameWorld)
{
	RenderSettings.maxObjects = getNextArgInt(input);

	return LEMON_SUCCESS;
}

FuncResult ConsoleCommand_EncodeFile(LemonFile *input, World *GameWorld)
{
	char path[PATH_MAX_LEN] = {0};
	getNextArg(input, path, PATH_MAX_LEN);
	encodeLEMFileAndSave(path);

	return LEMON_SUCCESS;
}

FuncResult ConsoleCommand_DecodeFile(LemonFile *input, World *GameWorld)
{
	char path[PATH_MAX_LEN] = {0};
	getNextArg(input, path, PATH_MAX_LEN);
	decodeLEMFileAndSave(path);

	return LEMON_SUCCESS;
}

FuncResult ConsoleCommand_Bind(LemonFile *input, World *GameWorld)
{
	LemonKey key;

	if (hasNextArgNumber(input))
	{
		key = getNextArgInt(input);
	}
	else
	{
		char keyName[MAX_LEN] = {0};
		getNextArg(input, keyName, MAX_LEN);

		key = (LemonKey)keyName[0];
	}
	
	char command[MESSAGE_LENGTH] = {0};

	getNextArgCommand(input, command, MESSAGE_LENGTH);

	if (AddCustomBinding(key, command, &DebugSettings.bindings))
	{
		return LEMON_SUCCESS;
	}
	else
	{
		return LEMON_ERROR;
	}
}

FuncResult ConsoleCommand_RemoveBind(LemonFile *input, World *GameWorld)
{
	LemonKey key = getNextArgInt(input);

	if (DeleteCustomBinding(key, &DebugSettings.bindings))
	{
		return LEMON_SUCCESS;
	}
	else
	{
		return LEMON_ERROR;
	}
}

FuncResult ConsoleCommand_Interp(LemonFile *input, World *GameWorld)
{
	EngineSettings.Interp = getNextArgBool(input);

	return LEMON_SUCCESS;
}

FuncResult ConsoleCommand_WhoAmI(LemonFile *input, World *GameWorld)
{
	putConsole(getMyUsername());
	return LEMON_SUCCESS;
}

// macro used to create new command; name and function are derived from cName
#define NEWCOMMAND(cName, cHelp, cFormat, cFlags) 	strcpy(commandList[i].name, #cName);\
														StringToLower(commandList[i].name, MAX_LEN); \
														commandList[i].flags = cFlags; \
														strcpy(commandList[i].helpString, cHelp);\
														strcpy(commandList[i].formatString, cFormat);\
														commandList[i].function = &ConsoleCommand_##cName; i++;

void createConsoleCommands(ConsoleCommand commandList[MAX_CONSOLE_COMMANDS])
{
	memset(commandList, 0, MAX_CONSOLE_COMMANDS * sizeof(ConsoleCommand));


	int i = 0;


	NEWCOMMAND(Version, "check engine version information", "version", CONFLAG_NONE);

	NEWCOMMAND(Quit, "quit the game", "quit", CONFLAG_NONE);

	NEWCOMMAND(Restart, "restart the game", "restart", CONFLAG_NONE);

	NEWCOMMAND(Clear, "clear the console", "clear", CONFLAG_NONE);

	NEWCOMMAND(Say, "send a message to the chat", "say [Message]", CONFLAG_NONE);

	NEWCOMMAND(SayText, "display a textbox", "saytext [Message] [Preset number] [Portrait]", CONFLAG_NONE);


	NEWCOMMAND(OpenServer, "start a server for other clients to connect to", "OpenServer [IP] [port]", CONFLAG_NONE);

	NEWCOMMAND(CloseServer, "close server if one is open", "CloseServer", CONFLAG_NONE);
	
	NEWCOMMAND(Connect, "connect to a remote server", "connect [address] [port]", CONFLAG_NONE);

	NEWCOMMAND(Disconnect, "disconnect from server if connected", "disconnect", CONFLAG_NONE);

	NEWCOMMAND(Kick, "Kick a client from your server (server only)", "kick [username]", CONFLAG_NONE);

	NEWCOMMAND(ResetBlacklist, "reset server blacklist to allow previously banned clients to re-join", "resetblacklist", CONFLAG_SERVER_SIDE);
	
	NEWCOMMAND(ServerPassword, "Input a password to join a server", "serverpassword [password]", CONFLAG_NONE);

	NEWCOMMAND(SetUsername, "set your own username", "setusername [name]", CONFLAG_NONE);
	
	
	NEWCOMMAND(Fullscreen, "toggle fullscreen", "fullscreen", CONFLAG_NONE);

	NEWCOMMAND(Show, "show when a new event/spriteset/etc. is created", "show [events/spritesets/sceneactions/errors/...] [true/false]", CONFLAG_CHEAT);

	NEWCOMMAND(Vsync, "toggle screen vertical sync", "vsync [true/false]", CONFLAG_NONE);

	NEWCOMMAND(Debug, "set the debug mode", "debug [0/1/2/...]", CONFLAG_CHEAT);

	NEWCOMMAND(Fps, "show the engine's current frames per second", "fps", CONFLAG_NONE);

	NEWCOMMAND(Draw, "toggle whether a certain element is drawn or not", 
		"draw [sprites/hitboxes/backgrounds/camviews/hud/particles] [true/false]", CONFLAG_CHEAT);

	NEWCOMMAND(HitboxThickness, "set the hitbox thickness for when hitboxes are drawn", "hitboxthickness [THICKNESS]", CONFLAG_CHEAT);

	NEWCOMMAND(List, "lists current instances of requested data", "list [objects/text/fonts/spritesets/...]", CONFLAG_CHEAT);

	NEWCOMMAND(AddObject, "create a new object, equivalent to 'object_add [OBJECTID] ...'", 
		"addobject [OBJECTID] [XPOS] [YPOS] [ARG1] [ARG2] [ARG3] [ARG4] [ARG5]", CONFLAG_CHEAT);

	NEWCOMMAND(SetObjectPos, "set an object's position, identified by their index number or name", 
		"object [INDEX/NAME] [xPos] [yPos]",  1);

	NEWCOMMAND(ObjectInfo, "get info about an object, identified by their index number or name", 
		"object [INDEX/NAME]", 1);


	NEWCOMMAND(UsedMemory, "check how much memory is currently being used for a data type", 
		"usedmemory [objects/animations/text/...]", CONFLAG_CHEAT);

	NEWCOMMAND(BackGround, "change the background sprite", "background [backGroundID]", CONFLAG_CHEAT);

	NEWCOMMAND(Level, "switch to a new level", "level [LEVELID]", CONFLAG_CHEAT);

	NEWCOMMAND(Event, "trigger a specific GameEvent", "event [setscreensize/enablefullscreen/switchlevel/...]", CONFLAG_CHEAT);

	NEWCOMMAND(CamView, "add or modify camera views in the gameworld", "camview [add/clear/attach/...]", CONFLAG_CHEAT);

	NEWCOMMAND(AddText, "add a Text element", "AddText [text] [xPos] [yPos] [Object name]", CONFLAG_CHEAT);

	NEWCOMMAND(Sound, "play or modify sounds", "sound [play/cache/setvolume/...]", CONFLAG_NONE);

	NEWCOMMAND(Cutscene, "play or manipulate cutscenes", "cutscene [play/start/...]", CONFLAG_CHEAT);

	NEWCOMMAND(Load, "load some data type into the engine to be used later", "load [spriteset/audio/...]", CONFLAG_CHEAT);

	NEWCOMMAND(DebugText, "show info on debug text or manipulate them", "DebugText [info/...]", CONFLAG_CHEAT);

	NEWCOMMAND(Pause, "toggle engine pause state", "pause", CONFLAG_CHEAT);

	NEWCOMMAND(SetPos, "set the player X and Y position", "setPos [x] [y]", CONFLAG_CHEAT);

	NEWCOMMAND(SetCamPos, "set the main camera X and Y position", "setcampos [x] [y]", CONFLAG_CHEAT);

	NEWCOMMAND(SetCamZoom, "set the main camera X and Y zoom, default: 1.0, 1.0", "setcamzoom [xZoom] [yZoom]", CONFLAG_CHEAT);

	NEWCOMMAND(SetTickRate, "set a new tickrate (GameTicks per second)", "settickrate [newTickRate]", CONFLAG_CHEAT | CONFLAG_SERVER_SIDE);

	NEWCOMMAND(Save, "save the game to a slot", "save [saveID]", CONFLAG_NONE);

	NEWCOMMAND(LoadSave, "load a save file", "loadsave [saveID]", CONFLAG_NONE);

	NEWCOMMAND(SaveSettings, "save current settings to a slot", "savesettings [settingsID]", CONFLAG_NONE);

	NEWCOMMAND(LoadSettings, "load a settings file", "loadsettings [settingsID]", CONFLAG_NONE);

	NEWCOMMAND(AddGameFlag, "add a new gameflag with a unique identifying name", "addgameflag [name] [startValue]", CONFLAG_CHEAT);

	NEWCOMMAND(SetGameFlag, "set a gameflag to a new value", "setgameflag [NAME/INDEX] [newValue]", CONFLAG_CHEAT);

	NEWCOMMAND(CheckGameFlag, "check the current value of a GameFlag", "checkgameflag [NAME/INDEX]", CONFLAG_CHEAT);

	NEWCOMMAND(Help, "see information on a specific command or just type 'help' to see all help info", "help [command]", CONFLAG_NONE);

	NEWCOMMAND(Noclip, "toggles noclip.", "noclip", CONFLAG_CHEAT);

	NEWCOMMAND(EncodeFile, "encodes a lemonscript file", "encodefile [path]", CONFLAG_CHEAT);

	NEWCOMMAND(DecodeFile, "decodes a lemonscript file", "decodefile [path]", CONFLAG_CHEAT);

	NEWCOMMAND(MaxRenderedObjects, "sets the maximum number of objects rendered at once", "maxrenderedobjects [path]", CONFLAG_NONE);

	NEWCOMMAND(Bind, "bind a command to a key", "bind [key] [command]", CONFLAG_NONE);

	NEWCOMMAND(RemoveBind, "remove a previously defined custom binding", "removebind [key]", CONFLAG_NONE);

	NEWCOMMAND(Interp, "enable or disable motion interpolation", "interp [true/false]", CONFLAG_NONE);

	NEWCOMMAND(WhoAmI, "check your username", "whoami", CONFLAG_NONE);



	NewConsoleVariable("cheats", "set the game's cheats value", CONVAR_BOOL, "false", CONFLAG_SERVER_SIDE | CONFLAG_NOTIFY);
	NewConsoleVariable("ply_boundx", "x-axis boundary for the player", CONVAR_FLOAT, X_PLAYER_BOUND, CONFLAG_SERVER_SIDE);
	NewConsoleVariable("ply_boundy", "y-axis boundary for the player", CONVAR_FLOAT, Y_PLAYER_BOUND, CONFLAG_SERVER_SIDE);
	NewConsoleVariable("bsp_rangex", "x-axis range for collision BSP", CONVAR_FLOAT, X_BSP_BOUND, CONFLAG_SERVER_SIDE);
	NewConsoleVariable("bsp_rangey", "y-axis range for collision BSP", CONVAR_FLOAT, Y_BSP_BOUND, CONFLAG_SERVER_SIDE);
	NewConsoleVariable("bsp_threshold", "number of objects in a node's area required to split it", CONVAR_INT, BSPNODE_OBJECT_THRESHOLD, CONFLAG_SERVER_SIDE);
	
	return;
}