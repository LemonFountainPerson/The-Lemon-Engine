#include "LemonEngine.h"


#ifndef LEMON_USE_CUSTOM_CALLBACKS
FuncResult StartGame(World *GameWorld)
{
	if (GameWorld->GameState == CLOSE_GAME)
	{
		return ACTION_DISABLED;
	}

	// load default settings file if it exists
	loadSettings(0, GameWorld);

	// Logic for handle flow of menus and levels, etc can go here for game start
	loadLevel(0, GameWorld);

	AttachTextToObject(AddText("Test text!", 0.0, 0.0, GameWorld), FindObject("Cursor", GameWorld));


	return LEMON_SUCCESS;
}
#endif


static Uint64 prevTickVal = 0;

int PauseGame(World *GameWorld)
{
	if (GameWorld == NULL)
	{
		return MISSING_DATA;
	}

	if (GameWorld->GameState == LOADING)
	{
		return ACTION_DISABLED;
	}

	GameWorld->GamePaused = 1;
	AcknowledgeHeldButtons();
	HideHUD(&GameWorld->ObjectList);
	prevTickVal = TickNumber();
	DisableInput(1);
	AddObject(GameWorld, UI_ELEMENT, 0, 0, PAUSE_MENU_CONTROLLER, 0, 0);

	// In order to have objects be visible in the pause menu while hiding objects from the previous scene, the camera can be moved elsewhere
	// and is restored to its previous position when unpaused  
	// enableMenuCamera(&GameWorld->MainCamera, -3200.0, 0.0);


	return LEMON_SUCCESS;
}

int ResumeGame(World *GameWorld)
{
	if (GameWorld == NULL)
	{
		return MISSING_DATA;
	}

	if (GameWorld->GamePaused == 0)
	{
		return EXECUTION_UNNECESSARY;
	}


	GameWorld->GamePaused = 0;
	ShowHUD(&GameWorld->ObjectList);
	RestoreInputLevel(1);

	if (!IsOnline())
	{
		SetTickNumber(prevTickVal);
	}
	
	return LEMON_SUCCESS;
}




// Game events
int HandleGameEvents(World *GameWorld, RenderFrame *ScreenData)
{
	if (GameWorld == NULL)
	{
		return MISSING_DATA;
	}

	GameEventManager *manager = &GameWorld->GameEvents;
	if (manager->eventsPending < 1)
	{
		return EXECUTION_UNNECESSARY;
	}

	GameEvent *eventList = manager->Events;
	int index = manager->nextAvailable;
	int loopGuard = index; // prevents infinite looping by stopping after 1 loop through

	do
	{
		if (ExecuteGameEvent(&eventList[index], GameWorld, ScreenData) == LEMON_SUCCESS)
		{
			eventList[index].EventID = NO_EVENT;
			manager->eventsPending--;
		}
		
		index = (index + 1) % EngineSettings.MaxGameEvents;
	} while (manager->eventsPending > 0 && index != loopGuard);

	if (manager->eventsPending < 1)
	{
		manager->nextAvailable = 0;
	}

	return LEMON_SUCCESS;
}


int ExecuteGameEvent(GameEvent *inputEvent, World *GameWorld, RenderFrame *ScreenData)
{
	if (inputEvent->EventID == NO_EVENT)
	{
		return EXECUTION_UNNECESSARY;
	}

	if (IsOnline() && (Networking.clientID == SERVER_CLIENT_ID || inputEvent->clientID == Networking.clientID))	
	{
		// if we are not the server, don't send events you don't own
		saveEventForNetworkTransmission(inputEvent, GameWorld);

		if (Networking.connectMode == CLIENT)
		{
			return LEMON_SUCCESS;
		}
	}

	if (DebugSettings.showEvents)
	{
		putConsoleTS("Executing event %d (%s)...", inputEvent->EventID, getEventName(inputEvent->EventID));
	}

	switch (inputEvent->EventID)
	{
		case EVENT_SWITCH_LEVEL:
			loadLevel(getGameEventInt(inputEvent, NULL), GameWorld);
			break;

		case EVENT_SWITCH_LEVEL_SET_POS:
			{
				loadLevel(getGameEventInt(inputEvent, NULL), GameWorld);

				Position2D pos = getGameEventPosition(inputEvent, NULL);

				GoTo(GetObject(GameWorld->Player.PlayerRef), pos.x, pos.y);
			} break;

		case EVENT_ADD_OBJECT:
			{
				const char *name = getGameEventString(inputEvent, "name");
				Position2D Pos = getGameEventPosition(inputEvent, NULL);

				int objectID = getGameEventInt(inputEvent, NULL);

				AddNamedObject(GameWorld, name, objectID, Pos.x, Pos.y);
			} break;

		case EVENT_DELETE_OBJECT:
			{
				const char *name = getGameEventString(inputEvent, "name");
				Object *obj = FindObject(name, GameWorld);
				MarkObjectForDeletion(obj);
			} break;

		case EVENT_PLAY_CUTSCENE:
			{
				initialiseCutscene(getGameEventString(inputEvent, NULL), GameWorld);
			} break;

		case EVENT_SET_GAME_FLAG:
			{
				const char *flagName = getGameEventString(inputEvent, NULL);
				int newValue = getGameEventInt(inputEvent, NULL);
				SetGameFlag(flagName, newValue);
			} break;

		case EVENT_CHANGE_GAME_FLAG:
			{
				const char *flagName = getGameEventString(inputEvent, NULL);
				int changeValue = getGameEventInt(inputEvent, NULL);
				ChangeGameFlagBy(flagName, changeValue);
			} break;

		case EVENT_PLAY_SOUND:
			{
				const char *path = getGameEventString(inputEvent, NULL);

				float volume = getGameEventFloat(inputEvent, "volume");
				if (volume < 0.01)
				{
					volume = 1.0;
				}

				int channel = getGameEventInt(inputEvent, "channel");

				PlaySound(path, volume, channel);
			} break;

		case EVENT_CHAT_MESSAGE:
			{
				int speakerID = getGameEventIntOrElse(inputEvent, "speaker", Networking.clientID);
				if (inputEvent->clientID != speakerID && inputEvent->clientID >= 0 && speakerID < MAX_CLIENTS)
				{
					break;
				}

				const char *msg = getGameEventString(inputEvent, "message");
				Uint64 tickSent = getGameEventTick(inputEvent, NULL);
				AddMessageToChat(msg, speakerID, tickSent);
			} break;

		case EVENT_MOVE_PLAYER:
			{
				Position2D Pos = getGameEventPosition(inputEvent, NULL);

				GoTo(GetObject(GameWorld->Player.PlayerRef), Pos.x, Pos.y);
			} break;

		case EVENT_TELEPORT_PLAYER_TO_EXIT_DOOR:
			{
				Position2D Pos = getGameEventPosition(inputEvent, NULL);

				centerOnXY(GetObject(GameWorld->Player.PlayerRef), Pos.x, Pos.y);
				ResetPlayer(&GameWorld->Player);
				PlaySound("Objects/DoorOpen.mp3", 1.0, OBJECT_SFX);
			} break;

		case EVENT_SET_BRIGHTNESS:
			{
				SDL_SetRenderColorScale(ScreenData->Renderer, getGameEventFloat(inputEvent, NULL));
			} break;

		case EVENT_SET_SCREEN_SIZE:
			{	
				int width = getGameEventInt(inputEvent, "width");
				int height = getGameEventInt(inputEvent, "height");
				applyScreenSize(width, height, ScreenData, GameWorld);
			} break;

		case EVENT_SET_SCREEN_SIZE_SCALE:
			{
				int width = getGameEventInt(inputEvent, "width");
				int height = getGameEventInt(inputEvent, "height");
				applyScreenSizeScale(width, height, &GameWorld->MainCamera, ScreenData, GameWorld);
			} break;

		case EVENT_ENABLE_FULLSCREEN:
			{
				applyEnableFullscreen(ScreenData, GameWorld);
			} break;

		case EVENT_DISABLE_FULLSCREEN:
			{	
				applyDisableFullscreen(ScreenData, &GameWorld->MainCamera, GameWorld);
			} break;

		case EVENT_ENABLE_FULLSCREEN_SCALE:
			{
				applyEnableFullscreenScaled(ScreenData, &GameWorld->MainCamera);
			} break;

		case EVENT_LOAD_LEVEL_PARTITION:
			{
				char fileName[MAX_LEN] = {0};
				int partID = getGameEventInt(inputEvent, NULL);
				snprintf(fileName, MAX_LEN, "Level%d_Part%d", GameWorld->level, partID);

				LemonFile file;
				bool success = openFile(fileName, LEVELDATA_FILE, &file);

				if (!success)
				{
					break;
				}
				
				loadLevelData(GameWorld, &file, true);
			} break;

		case EVENT_CONSOLE_COMMAND:
			{
				consoleInput(getGameEventString(inputEvent, "command"), GameWorld);
			} break;

		case EVENT_SET_TICKRATE:
			{
				int tickrate = getGameEventInt(inputEvent, "tickrate");

				if (tickrate > 0)
				{
					EngineSettings.GameTicksPerSecond = tickrate;

					EngineSettings.TickDelta = (Uint64)(NS_PER_SECOND/(double)EngineSettings.GameTicksPerSecond);
				}
			} break;

		case EVENT_ADD_HURTBOX:
			{
				int damage = getGameEventInt(inputEvent, "damage");
				int lifetime = getGameEventIntOrElse(inputEvent, "lifetime", 1);
				Object *owner = getGameEventObject(inputEvent, NULL);
				Rectangle2D box = getGameEventRectangle(inputEvent, NULL);
				bool piercing = (getGameEventInt(inputEvent, "piercing") != 0);

				Object *hurtBox = AddObject(GameWorld, HITBOX_OBJ, 0.0, 0.0, 0, 0, 0);
				addHurtBox(hurtBox, owner, damage, lifetime, piercing, true, box, GameWorld);
			} break;

		case EVENT_ADD_PARTICLE:
			{
				int animation = getGameEventInt(inputEvent, "animation");
				int lifetime = getGameEventInt(inputEvent, "lifetime");
				Object *owner = getGameEventObject(inputEvent, NULL);
				Position2D pos = getGameEventPosition(inputEvent, NULL);

				AddParticleOnObject(GameWorld, animation, owner, pos.x, pos.y, lifetime);
			} break;

		case EVENT_FREEZE:
			{
				Uint64 endTime = getGameEventTick(inputEvent, NULL);
				if (endTime == 0)
				{
					Uint64 duration = (Uint64)(1000.0 * getGameEventFloat(inputEvent, NULL));
					inputEvent->args[0].type = ARG_TICK;
					endTime = GetTimeMS() + duration;
					inputEvent->args[0].data.tickValue = endTime;
				}
				
				if (GetTimeMS() < endTime)
				{
					GameWorld->GamePaused = 2;
					return ACTION_DISABLED;
				}
				else if (GameWorld->GamePaused == 2)
				{
					GameWorld->GamePaused = 0;
				}
		} break;


		default:
			#ifdef LEMON_USE_CUSTOM_CALLBACKS
			ExecuteCustomGameEvent(inputEvent, GameWorld, ScreenData);
			#endif
			break;
	}

	return LEMON_SUCCESS;
}

int deleteAllGameEvents(GameEventManager *manager)
{
	if (manager == NULL)
	{
		return MISSING_DATA;
	}

	GameEvent *eventList = manager->Events;

	int i = 0;
	while (i < EngineSettings.MaxGameEvents)
	{
		eventList[i].EventID = NO_EVENT;

		i++;
	}

	manager->nextAvailable = 0;
	manager->eventsPending = 0;

	return LEMON_SUCCESS;
}


GameEvent* getEventSlot(GameEventManager *Manager)
{
	int index = Manager->nextAvailable % EngineSettings.MaxGameEvents;
	Manager->nextAvailable = (Manager->nextAvailable + 1) % EngineSettings.MaxGameEvents;

	if (Manager->eventsPending < 1)
	{
		Manager->eventsPending = 1;
	}
	else if (Manager->eventsPending < EngineSettings.MaxGameEvents)
	{
		Manager->eventsPending++;
	}

	return &Manager->Events[index];
}

int eventNetworkingPermission(GameEventID input)
{
	switch(input)
	{
	case EVENT_SWITCH_LEVEL:
	case EVENT_PLAY_CUTSCENE:
	case EVENT_PLAY_SOUND:
	case EVENT_SET_GAME_FLAG:
	case EVENT_CHANGE_GAME_FLAG:
	case EVENT_CHAT_MESSAGE:
	case EVENT_SET_TICKRATE:
	case EVENT_ADD_HURTBOX:
		return Networking.clientID;

		// events that should not be broadcasted
	default:
		return LOCAL_CLIENT_ID;
	}
}

GameEvent* addNewGameEvent(GameEventID eventID, World *GameWorld)
{
	if (GameWorld == NULL || eventID <= NO_EVENT)
	{
		return NULL;
	}

	GameEventManager *Manager = &GameWorld->GameEvents;
	GameEvent *eventPtr = getEventSlot(Manager);

	GameEventArg *args = eventPtr->args;
	for (int index = 0; index < EVENT_VAR_COUNT; index++)
	{	
		args[index].type = ARG_UNUSED;		
	}

	eventPtr->EventID = eventID;
	eventPtr->clientID = eventNetworkingPermission(eventID);

	return eventPtr;
}

GameEvent* triggerGameEvent(GameEvent *inputEvent, World *GameWorld)
{
	if (inputEvent == NULL || inputEvent->EventID == NO_EVENT)
	{
		return NULL;
	}

	GameEvent *eventPtr = addNewGameEvent(inputEvent->EventID, GameWorld);

	if (eventPtr == NULL)
	{
		return NULL;
	}
	
	memcpy(eventPtr, inputEvent, sizeof(GameEvent));

	if (eventNetworkingPermission(inputEvent->EventID) == LOCAL_CLIENT_ID)
	{
		eventPtr->clientID = LOCAL_CLIENT_ID;
	}
	
	return eventPtr;
}

// slightly cleaner than using a preprocessor define
void removeEventToTriggerLater(GameEvent *inputEvent, GameEvent *storage, World *GameWorld)	
{
	if (inputEvent == NULL)
	{
		return;
	}

	memcpy(storage, inputEvent, sizeof(GameEvent));

	cancelEvent(inputEvent, GameWorld);

	return;
}

void cancelEvent(GameEvent *input, World *GameWorld)
{
	if (input == NULL || input->EventID == NO_EVENT || GameWorld == NULL)
	{
		return;
	}

	GameWorld->GameEvents.eventsPending--;
	input->EventID = NO_EVENT;

	return;
}


GameEvent* SwitchLevel(int level, World *GameWorld)
{
	if (GameWorld == NULL || level < 0)
	{
		return NULL;
	}

	GameEvent *newEvent = addNewGameEvent(EVENT_SWITCH_LEVEL, GameWorld);
	if (newEvent == NULL)
	{
		return NULL;
	}

	addGameEventInt(newEvent, "level", level);

	return newEvent;
}

GameEvent* SwitchLevelAndSetPos(int level, float xPos, float yPos, World *GameWorld)
{
	if (GameWorld == NULL || level < 0)
	{
		return NULL;
	}

	GameEvent *newEvent = addNewGameEvent(EVENT_SWITCH_LEVEL_SET_POS, GameWorld);
	if (newEvent == NULL)
	{
		return NULL;
	}

	addGameEventInt(newEvent, "level", level);
	Position2D pos = {xPos, yPos};
	addGameEventPosition(newEvent, "pos", pos);

	return newEvent;
}

GameEvent* PlayCutscene(const char name[], World *GameWorld)
{
	if (GameWorld == NULL || name == NULL)
	{
		return NULL;
	}

	GameEvent *newEvent = addNewGameEvent(EVENT_PLAY_CUTSCENE, GameWorld);
	if (newEvent == NULL)
	{
		return NULL;
	}

	addGameEventString(newEvent, "cutsceneName", name);

	return newEvent;
}

GameEvent* Message(char msg[], int speakerID, World *GameWorld)
{
	if (GameWorld == NULL || msg == NULL)
	{
		return NULL;
	}

	GameEvent *newEvent = addNewGameEvent(EVENT_CHAT_MESSAGE, GameWorld);
	if (newEvent == NULL)
	{
		return NULL;
	}

	addGameEventString(newEvent, "message", msg);
	addGameEventInt(newEvent, "speaker", speakerID);
	addGameEventTick(newEvent, "tickSent", TickNumber());

	if (speakerID == LOCAL_CLIENT_ID)
	{
		newEvent->clientID = LOCAL_CLIENT_ID;
		putConsoleTS("Local");
	}

	return newEvent;
}

GameEvent* Event_MovePlayer(float xPos, float yPos, World *GameWorld)
{
	if (GameWorld == NULL)
	{
		return NULL;
	}

	GameEvent *newEvent = addNewGameEvent(EVENT_MOVE_PLAYER, GameWorld);
	if (newEvent == NULL)
	{
		return NULL;
	}

	Position2D Pos = {xPos, yPos};
	addGameEventPosition(newEvent, "Pos", Pos);

	return newEvent;
}

GameEvent* Event_TeleportPlayerToExitDoor(Object *dest, World *GameWorld)
{
	if (GameWorld == NULL)
	{
		return NULL;
	}

	GameEvent *newEvent = addNewGameEvent(EVENT_TELEPORT_PLAYER_TO_EXIT_DOOR, GameWorld);
	if (newEvent == NULL)
	{
		return NULL;
	}

	Position2D pos;
	pos.x = dest->ObjectBox.xPos + (dest->ObjectBox.xSize / 2);
	pos.y = dest->ObjectBox.yPos + (dest->ObjectBox.ySize / 2);
	addGameEventPosition(newEvent, "Pos", pos);

	return newEvent;
}

GameEvent* streamPartition(int partID, World *GameWorld)
{
	if (GameWorld == NULL || partID < 0)
	{
		return NULL;
	}

	GameEvent *newEvent = addNewGameEvent(EVENT_LOAD_LEVEL_PARTITION, GameWorld);
	if (newEvent == NULL)
	{
		return NULL;
	}

	addGameEventFloat(newEvent, "partID", partID);

	return newEvent;
}

GameEvent* Event_Freeze(float seconds, World *GameWorld)
{
	if (GameWorld == NULL)
	{
		return NULL;
	}

	GameEvent *newEvent = addNewGameEvent(EVENT_FREEZE, GameWorld);
	if (newEvent == NULL)
	{
		return NULL;
	}

	addGameEventFloat(newEvent, "freezeDuration", seconds);

	return newEvent;
}

GameEvent* Event_SetScreenBrightness(float brightness, World *GameWorld)
{
	if (GameWorld == NULL)
	{
		return NULL;
	}

	GameEvent *newEvent = addNewGameEvent(EVENT_SET_BRIGHTNESS, GameWorld);
	if (newEvent == NULL)
	{
		return NULL;
	}

	addGameEventFloat(newEvent, "brightness", brightness);

	return newEvent;
}

GameEvent* changeScreenSizeScaled(int newWidth, int newHeight, World *GameWorld)
{
	if (GameWorld == NULL)
	{
		return NULL;
	}

	GameEvent *newEvent = addNewGameEvent(EVENT_SET_SCREEN_SIZE_SCALE, GameWorld);
	if (newEvent == NULL)
	{
		return NULL;
	}

	addGameEventInt(newEvent, "width", newWidth);
	addGameEventInt(newEvent, "height", newHeight);

	return newEvent;
}

GameEvent* changeScreenSize(int newWidth, int newHeight, World *GameWorld)
{
	if (GameWorld == NULL)
	{
		return NULL;
	}

	GameEvent *newEvent = addNewGameEvent(EVENT_SET_SCREEN_SIZE, GameWorld);
	if (newEvent == NULL)
	{
		return NULL;
	}

	addGameEventInt(newEvent, "width", newWidth);
	addGameEventInt(newEvent, "height", newHeight);

	return newEvent;
}

GameEvent* enableFullscreen(World *GameWorld)
{
	if (GameWorld == NULL)
	{
		return NULL;
	}

	GameEvent *newEvent = addNewGameEvent(EVENT_ENABLE_FULLSCREEN, GameWorld);

	return newEvent;
}

GameEvent* enableFullscreenScaled(World *GameWorld)
{
	if (GameWorld == NULL)
	{
		return NULL;
	}

	GameEvent *newEvent = addNewGameEvent(EVENT_ENABLE_FULLSCREEN_SCALE, GameWorld);

	return newEvent;
}

GameEvent* disableFullscreen(World *GameWorld)
{
	if (GameWorld == NULL)
	{
		return NULL;
	}

	GameEvent *newEvent = addNewGameEvent(EVENT_DISABLE_FULLSCREEN, GameWorld);

	return newEvent;
}


int applyScreenSize(int newWidth, int newHeight, RenderFrame *ScreenData, World *GameWorld)
{
	if (ScreenData == NULL || ScreenData->Window == NULL || ScreenData->Renderer == NULL)
	{
		return MISSING_DATA;
	}

	if (ScreenData->Fullscreen == true)
	{ 
		return ACTION_DISABLED;
	}

	if (newWidth < MINIMUM_SCREEN_WIDTH || newHeight < MINIMUM_SCREEN_HEIGHT)
	{
		return INVALID_DATA;
	}

	int prevWidth = ScreenData->screenWidth;
	int prevHeight = ScreenData->screenHeight;

	SDL_SetWindowSize(ScreenData->Window, newWidth, newHeight);
    SDL_SyncWindow(ScreenData->Window);
	SDL_GetWindowSize(ScreenData->Window, &ScreenData->screenWidth, &ScreenData->screenHeight);

	adjustTextScale(prevWidth, prevHeight, ScreenData, GameWorld);

	return LEMON_SUCCESS;
}


int applyScreenSizeScale(int newWidth, int newHeight, Camera *inputCamera, RenderFrame *ScreenData, World *GameWorld)
{
	if (ScreenData == NULL || ScreenData->Window == NULL || ScreenData->Renderer == NULL)
	{
		return MISSING_DATA;
	}

	if (ScreenData->Fullscreen == true)
	{
		return ACTION_DISABLED;
	}

	if (newWidth < MINIMUM_SCREEN_WIDTH || newHeight < MINIMUM_SCREEN_HEIGHT)
	{
		return INVALID_DATA;
	}

	int prevWidth = ScreenData->screenWidth;
	int prevHeight = ScreenData->screenHeight;

	float ScaleX = ((float)inputCamera->width/(float)ScreenData->screenWidth);
	float ScaleY = ((float)inputCamera->height/(float)ScreenData->screenHeight);

	SDL_SetWindowSize(ScreenData->Window, newWidth, newHeight);
    SDL_SyncWindow(ScreenData->Window);
	SDL_GetWindowSize(ScreenData->Window, &ScreenData->screenWidth, &ScreenData->screenHeight);

	inputCamera->width = ScreenData->screenWidth * ScaleX;
	inputCamera->height = ScreenData->screenHeight * ScaleY;

	adjustTextScale(prevWidth, prevHeight, ScreenData, GameWorld);

	return LEMON_SUCCESS;
}


int applyEnableFullscreen(RenderFrame *ScreenData, World *GameWorld)
{
	if (ScreenData == NULL || ScreenData->Window == NULL || ScreenData->Renderer == NULL)
	{
		return MISSING_DATA;
	}

	if (ScreenData->Fullscreen == true)
	{
		return ACTION_DISABLED;
	}


	int prevWidth = ScreenData->screenWidth;
	int prevHeight = ScreenData->screenHeight;

	SDL_SetWindowFullscreen(ScreenData->Window, true);
	SDL_SyncWindow(ScreenData->Window);

	SDL_GetWindowSize(ScreenData->Window, &ScreenData->screenWidth, &ScreenData->screenHeight);

	ScreenData->Fullscreen = true;
	ScreenData->Scaled = false;

	adjustTextScale(prevWidth, prevHeight, ScreenData, GameWorld);


	return LEMON_SUCCESS;
}

int applyEnableFullscreenScaled(RenderFrame *ScreenData, Camera *inputCamera)
{
	if (ScreenData == NULL || ScreenData->Window == NULL || ScreenData->Renderer == NULL)
	{
		return MISSING_DATA;
	}

	if (ScreenData->Fullscreen == true)
	{
		return ACTION_DISABLED;
	}

	validateScreenDimensions(ScreenData);

	float ScaleX = ((float)inputCamera->width/(float)ScreenData->screenWidth);
	float ScaleY = ((float)inputCamera->height/(float)ScreenData->screenHeight);

	SDL_SetWindowFullscreen(ScreenData->Window, true);
	SDL_SyncWindow(ScreenData->Window);
	SDL_GetWindowSize(ScreenData->Window, &ScreenData->screenWidth, &ScreenData->screenHeight);

	inputCamera->width = ScreenData->screenWidth * ScaleX;
	inputCamera->height = ScreenData->screenHeight * ScaleY;

	ScreenData->Fullscreen = true;
	ScreenData->Scaled = true;

	return LEMON_SUCCESS;
}


int applyDisableFullscreen(RenderFrame *ScreenData, Camera *inputCamera, World *GameWorld)
{
	if (ScreenData == NULL || ScreenData->Window == NULL || ScreenData->Renderer == NULL)
	{
		return MISSING_DATA;
	}

	float ScaleX = 1.0;
	float ScaleY = 1.0;
	int prevWidth = ScreenData->screenWidth;
	int prevHeight = ScreenData->screenHeight;

	if (ScreenData->Scaled)
	{
		ScaleX = ((float)inputCamera->width/(float)ScreenData->screenWidth);
		ScaleY = ((float)inputCamera->height/(float)ScreenData->screenHeight);
	}

	SDL_SetWindowFullscreen(ScreenData->Window, false);
	SDL_SyncWindow(ScreenData->Window);
	SDL_GetWindowSize(ScreenData->Window, &ScreenData->screenWidth, &ScreenData->screenHeight);

	if (ScreenData->Scaled)
	{
		inputCamera->width = ScreenData->screenWidth * ScaleX;
		inputCamera->height = ScreenData->screenHeight * ScaleY;
	}
	else
	{
		adjustTextScale(prevWidth, prevHeight, ScreenData, GameWorld);
	}

	ScreenData->Fullscreen = false;
	ScreenData->Scaled = false;

	return LEMON_SUCCESS;
}


int validateScreenDimensions(RenderFrame *ScreenData)
{
	if (ScreenData->screenWidth < MINIMUM_SCREEN_WIDTH || ScreenData->screenHeight < MINIMUM_SCREEN_HEIGHT)
	{
		ScreenData->screenWidth = H_RESOLUTION;
		ScreenData->screenHeight = V_RESOLUTION;

		SDL_SetWindowSize(ScreenData->Window, H_RESOLUTION, V_RESOLUTION);

		return LEMON_ERROR;
	}

	return LEMON_SUCCESS;
}


const static char LemonEventNames[EVENT_COUNT][EVENT_NAME_MAX_LEN] = {
	[NO_EVENT] = "No Event",
 	[EVENT_SWITCH_LEVEL] = "Switch Level",
 	[EVENT_SWITCH_LEVEL_SET_POS] = "Switch Level And Set Position",
 	[EVENT_PLAY_CUTSCENE] = "Play Cutscene",
 	[EVENT_ADD_OBJECT] = "Add Object",
 	[EVENT_DELETE_OBJECT] = "Delete Object",
 	[EVENT_ADD_PARTICLE] = "Add Particle",
 	[EVENT_SET_GAME_FLAG] = "Set Game Flag",
 	[EVENT_CHANGE_GAME_FLAG] = "Change Game Flag",
 	[EVENT_PLAY_SOUND] = "Play Sound",
 	[EVENT_CHAT_MESSAGE] = "Chat Message",
 	[EVENT_MOVE_PLAYER] = "Move Player",
 	[EVENT_TELEPORT_PLAYER_TO_EXIT_DOOR] = "Teleport Player to exit door",
 	[EVENT_LOAD_LEVEL_PARTITION] = "Load Level Partition",
 	[EVENT_CONSOLE_COMMAND] = "Console Command",
 	[EVENT_SET_TICKRATE] = "Set Tickrate",
 	[EVENT_FREEZE] = "Freeze",
 	[EVENT_SET_BRIGHTNESS] = "Set Brightness",
 	[EVENT_ENABLE_FULLSCREEN] = "Enable fullscreen",
 	[EVENT_DISABLE_FULLSCREEN] = "Disable fullscreen",
 	[EVENT_ENABLE_FULLSCREEN_SCALE] = "Enable fullscreen scaled",
 	[EVENT_SET_SCREEN_SIZE] = "Set screen size",
 	[EVENT_SET_SCREEN_SIZE_SCALE] = "Set screen size scaled",
 	[EVENT_ADD_HURTBOX] = "Add HurtBox" 
 };

const char* getEventName(GameEventID input)
{
	if (input < 0 || input >= EVENT_COUNT)
	{
		return "Unmapped EventID";
	}

	return LemonEventNames[input];
}

GameEventID getEventID(const char input[])
{
	// filled in once the first time this is called, then all modified names are cached for future file-reading use
	static char compareEventNames[EVENT_COUNT][EVENT_NAME_MAX_LEN] = {0};	

	if (compareEventNames[0][0] == '\0')
	{
		for (int i = 0; i < EVENT_COUNT; i++)
		{
			strcpy(compareEventNames[i], LemonEventNames[i]);
			StringToLower(compareEventNames[i], EVENT_NAME_MAX_LEN);
			RemoveChar(compareEventNames[i], ' ', EVENT_NAME_MAX_LEN);
		}
	}

	char inputLower[EVENT_NAME_MAX_LEN] = {0};

	CopyString(inputLower, input, EVENT_NAME_MAX_LEN);
	StringToLower(inputLower, EVENT_NAME_MAX_LEN);
	RemoveChar(inputLower, ' ', EVENT_NAME_MAX_LEN);

	for (int i = 0; i < EVENT_COUNT; i++)
	{
		if (strcmp(inputLower, compareEventNames[i]) == 0)
		{
			return i;
		}
	}
	
	return UNDEFINED_EVENT;
}


GameEventArg* addGameEventNamedArg(GameEvent *input, const char name[], ArgType type)
{
	if (input == NULL || type == ARG_UNUSED)
	{
		return NULL;
	}

	// find available arg slot
	int i = 0;
	while (i < EVENT_VAR_COUNT && input->args[i].type != ARG_UNUSED)
	{
		i++;
	}

	if (i >= EVENT_VAR_COUNT)
	{
		return NULL;
	}

	CopyString(input->args[i].name, name, EVENT_ARG_NAME_MAX_LEN);
	input->args[i].type = type;

	return &input->args[i];
}

int getGameEventNamedArg(GameEvent *input, const char name[], ArgType type)
{
	if (input == NULL)
	{
		return -1;
	}

	GameEventArg *args = input->args;

	for (int i = 0; i < EVENT_VAR_COUNT; i++)
	{
		if (args[i].type == type && (name == NULL || StringEquals(args[i].name, name)))
		{
			return i;
		}
	}

	return -1;
}

void addGameEventInt(GameEvent *input, const char name[], int val)
{
	GameEventArg *newArg = addGameEventNamedArg(input, name, ARG_INTEGER);
	if (newArg == NULL)
	{
		return;
	}

	newArg->data.iNumber = val;

	return;
}

int getGameEventInt(GameEvent *input, const char name[])
{
	if (input == NULL)
	{
		return 0;
	}

	GameEventArg *args = input->args;

	for (int i = 0; i < EVENT_VAR_COUNT; i++)
	{
		if (args[i].type == ARG_INTEGER && (name == NULL || StringEquals(args[i].name, name)))
		{
			return args[i].data.iNumber;
		}
	}

	return 0;
}

int getGameEventIntOrElse(GameEvent *input, const char name[], int defaultValue)
{
	int index = getGameEventNamedArg(input, name, ARG_INTEGER);

	if (index < 0)
	{
		return defaultValue;
	}

	return input->args[index].data.iNumber;
}


void addGameEventFloat(GameEvent *input, const char name[], float val)
{
	GameEventArg *newArg = addGameEventNamedArg(input, name, ARG_FLOAT);
	if (newArg == NULL)
	{
		return;
	}

	newArg->data.fNumber = val;

	return;
}

float getGameEventFloat(GameEvent *input, const char name[])
{
	int index = getGameEventNamedArg(input, name, ARG_FLOAT);

	if (index < 0)
	{
		return 0.0;
	}

	return input->args[index].data.fNumber;
}

float getGameEventFloatOrElse(GameEvent *input, const char name[], float defaultValue)
{
	int index = getGameEventNamedArg(input, name, ARG_FLOAT);

	if (index < 0)
	{
		return defaultValue;
	}

	return input->args[index].data.fNumber;
}

void addGameEventString(GameEvent *input, const char name[], const char val[])
{
	if (val == NULL)
	{
		return;
	}

	GameEventArg *newArg = addGameEventNamedArg(input, name, ARG_STRING);
	if (newArg == NULL)
	{
		return;
	}

	CopyString(newArg->data.string, val, MESSAGE_LENGTH);

	return;
}

const char* getGameEventString(GameEvent *input, const char name[])
{
	int index = getGameEventNamedArg(input, name, ARG_STRING);

	if (index < 0)
	{
		return "\0";
	}

	return input->args[index].data.string;
}


void addGameEventTick(GameEvent *input, const char name[], Uint64 val)
{
	GameEventArg *newArg = addGameEventNamedArg(input, name, ARG_TICK);
	if (newArg == NULL)
	{
		return;
	}

	newArg->data.tickValue = val;

	return;
}

Uint64 getGameEventTick(GameEvent *input, const char name[])
{
	int index = getGameEventNamedArg(input, name, ARG_TICK);

	if (index < 0)
	{
		return 0;
	}

	return input->args[index].data.tickValue;
}

void addGameEventObject(GameEvent *input, const char name[], Object *obj)
{
	GameEventArg *newArg = addGameEventNamedArg(input, name, ARG_OBJECT);
	if (newArg == NULL)
	{
		return;
	}

	SetObjectReference(&newArg->data.object, obj);

	return;
}

Object* getGameEventObject(GameEvent *input, const char name[])
{
	int index = getGameEventNamedArg(input, name, ARG_OBJECT);

	if (index < 0)
	{
		return NULL;
	}

	return GetObject(input->args[index].data.object);
}

void setGameEventObject(GameEvent *input, const char name[], Object *inputObject)
{
	int index = getGameEventNamedArg(input, name, ARG_OBJECT);

	if (index < 0)
	{
		return;
	}

	if (inputObject == NULL)
	{
		ClearObjectReference(&input->args[index].data.object);
	}
	else
	{
		SetObjectReference(&input->args[index].data.object, inputObject);
	}
	
	return;
}

void addGameEventPosition(GameEvent *input, const char name[], const Position2D pos)
{
	GameEventArg *newArg = addGameEventNamedArg(input, name, ARG_POSITION);
	if (newArg == NULL)
	{
		return;
	}

	newArg->data.position = pos;
	return;
}

Position2D getGameEventPosition(GameEvent *input, const char name[])
{
	int index = getGameEventNamedArg(input, name, ARG_POSITION);

	if (index < 0)
	{
		Position2D empty = {0};
		return empty;
	}

	return input->args[index].data.position;
}

void addGameEventRectangle(GameEvent *input, const char name[], const Rectangle2D box)
{
	GameEventArg *newArg = addGameEventNamedArg(input, name, ARG_RECTANGLE);
	if (newArg == NULL)
	{
		return;
	}

	newArg->data.rectangle = box;
	return;
}

Rectangle2D getGameEventRectangle(GameEvent *input, const char name[])
{
	int index = getGameEventNamedArg(input, name, ARG_RECTANGLE);

	if (index < 0)
	{
		Rectangle2D empty = {0};
		return empty;
	}

	return input->args[index].data.rectangle;
}

bool hasGameEventArg(GameEvent *input, const char name[])
{
	if (input == NULL)
	{
		return false;
	}

	GameEventArg *args = input->args;

	for (int i = 0; i < EVENT_VAR_COUNT; i++)
	{
		if (StringEquals(args[i].name, name))
		{
			return true;
		}
	}

	return false;
}

int CountGameEventArgs(GameEvent *input)
{
	int i = 0;
	while (input->args[i].type != ARG_UNUSED && i < EVENT_VAR_COUNT)
	{
		i++;
	}

	return i;
}


bool detectPlayer(Object* inputObject, World *GameWorld)
{
	Object *playerObject = GetPlayer(GameWorld);
	if (playerObject == NULL || inputObject == NULL)
	{
		return false;
	}

	bool touchingPlayer = CheckBoxOverlapsBoxBroad(getBox(playerObject), getBox(inputObject));

	if (touchingPlayer && inputObject->Action == 0)
	{
		inputObject->Action = 1;
		return true;
	}

	if (!touchingPlayer && inputObject->Action == 1)
	{
		inputObject->Action = 0; 
	}


	return false;
}


int mapPhysicsBoxToCamera(PhysicsBox *inputBox, Camera inputCam)
{
	if (inputBox == NULL)
	{
		return MISSING_DATA;
	}	

	resetPhysicsBox(inputBox);

	inputBox->xPos = inputCam.CameraX - (inputCam.width / 2);
	inputBox->yPos = inputCam.CameraY - (inputCam.height / 2);
	inputBox->xSize = inputCam.width;
	inputBox->ySize = inputCam.height;

	return LEMON_SUCCESS;
}

bool detectCamera(Object* inputObject, Camera inputCamera)
{
	if (inputObject == NULL)
	{
		return false;
	}

	PhysicsBox camBox = {0};
	mapPhysicsBoxToCamera(&camBox, inputCamera);

	bool touchingCamBox = CheckBoxOverlapsBoxBroad(&camBox, getBox(inputObject));

	if (touchingCamBox && inputObject->Action == 0)
	{
		inputObject->Action = 1;
		return true;
	}

	if (!touchingCamBox && inputObject->Action == 1)
	{
		inputObject->Action = 0; 
	}

	return false;
}


int InitialiseLevelFlag(Object *inputObject, ObjectManager *ObjectList)
{
	if (inputObject == NULL || inputObject->ObjectID != LEVEL_FLAG_OBJ)
	{
		return INVALID_DATA;
	}

	SetDrawPriorityToFront(ObjectList, inputObject);

	setRenderModeOverride(inputObject, DO_NOT_RENDER);
	inputObject->ObjectBox.xSize = inputObject->arg2;
	inputObject->ObjectBox.ySize = inputObject->arg3;

	return LEMON_SUCCESS;
}

int UpdateFlagObject(Object* flag, World *GameWorld)
{
	if (GameWorld == NULL || flag == NULL)
	{
		return MISSING_DATA;
	}

	if (GameWorld->GameState != GAMEPLAY || (flag->reserved & RFLAG_TO_BE_DELETED) != 0)
	{
		return ACTION_DISABLED;
	}


	switch (getSubType(flag))
	{
		case LOGIC_RELAY:
		{
			if (UpdateLogicRelay(flag, GameWorld))
			{
				putConsoleTS("Firing relay: '%s'", flag->name);
			}
		} break;


		case GAME_EVENT_TRIGGER:
		{
			if (detectPlayer(flag, GameWorld))
			{
				ExecuteLevelFlagEvent(flag, GameWorld);
			}
		} break;

		case LEVEL_TRIGGER:
		if (detectPlayer(flag, GameWorld))
		{
			SwitchLevel(flag->arg2, GameWorld);
		}
		break;

		case LEVEL_TRIGGER_SEAMLESS:
		{			
			if (detectPlayer(flag, GameWorld))
			{
				Object *player = GetObject(GameWorld->Player.PlayerRef);
				player->reserved |= RFLAG_PRESERVE_OBJECT;
				SwitchLevel(flag->arg2, GameWorld);
				player->reserved &= ~RFLAG_PRESERVE_OBJECT;
			}
		} break;

		case DELETE_OBJECT_TRIGGER:
		{
			Object *current = GameWorld->ObjectList.firstObject;
			PhysicsBox *flagBox = getBox(flag);
			PhysicsBox *box;

			while (current != NULL)
			{
				if (getDisplayLayer(current) == HUD || current->State == STATIC_STATE)
				{
					current = current->nextObject;
					continue;
				}

				box = getBox(current);
				if (CheckBoxOverlapsBoxBroad(box, flagBox) && (flag->arg2 == 0 || box->solid != UNSOLID))
				{
					MarkObjectForDeletion(current);
				}

				current = current->nextObject;
			}
		} break;

		case DELETE_BODY_TRIGGER:
		{
			Object *current = GameWorld->ObjectList.firstObject;
			PhysicsBox *flagBox = getBox(flag);
			PhysicsBox *box;

			while (current != NULL)
			{
				if (getDisplayLayer(current) == HUD || current->State == STATIC_STATE)
				{
					current = current->nextObject;
					continue;
				}

				box = getBox(current);
				if (box->solid == BODY && CheckBoxOverlapsBoxBroad(box, flagBox))
				{
					MarkObjectForDeletion(current);
				}

				current = current->nextObject;
			}
		} break;

		case SET_BACKGROUND_TRIGGER:
		if (detectPlayer(flag, GameWorld))
		{
			SwitchBackGroundSprite(flag->arg2, flag->arg3, &GameWorld->WorldBackground);
		} break;


		case FALSE_CAMERA_BOUNDARY:
		{
			if (detectPlayer(flag, GameWorld))
			{
				MarkObjectForDeletion(flag);
			}
		}

		case CAMERA_BOUNDARY:
		{
			Camera *cam = &GameWorld->MainCamera;
			PhysicsBox *box = getBox(flag);
			float halfWidth = (float)(cam->width / 2);
			float halfHeight = (float)(cam->height / 2);

			if (!(cam->CameraY - halfHeight > box->yPos + box->ySize || cam->CameraY + halfHeight < box->yPos))
			{
				if (cam->prevCameraX - halfWidth > box->xPos + box->xSize - 1.0 && cam->CameraX - halfWidth < box->xPos + box->xSize)
				{
					cam->CameraX = box->xPos + box->xSize + halfWidth;
					cam->prevCameraX = cam->CameraX;
				}
				
				if (cam->prevCameraX + halfWidth < box->xPos + 1.0 && cam->CameraX + halfWidth > box->xPos)
				{
					cam->CameraX = box->xPos - halfWidth;
					cam->prevCameraX = cam->CameraX;
				}
			}

			if (cam->CameraX - halfWidth > box->xPos + box->xSize || cam->CameraX + halfWidth < box->xPos)
			{
				return LEMON_SUCCESS;
			}

			if (cam->prevCameraY - halfHeight > box->yPos + box->ySize - 1.0 && cam->CameraY - halfHeight < box->yPos + box->ySize)
			{
				cam->CameraY = box->yPos + box->ySize + halfHeight;
				cam->prevCameraY = cam->CameraY;
			}
			
			if (cam->prevCameraY + halfHeight < box->yPos + 1.0 && cam->CameraY + halfHeight > box->yPos)
			{
				cam->CameraY = box->yPos - halfHeight;
				cam->prevCameraY = cam->CameraY;
			}
		} break;

		case LOAD_PART_TRIGGER:
		if (detectPlayer(flag, GameWorld))
		{
			streamPartition(flag->arg2, GameWorld);
		}
		break;

		case SET_PLAYER_LAYER:
		if (detectPlayer(flag, GameWorld))
		{
			setDisplayLayer(GetPlayer(GameWorld), getDisplayLayer(flag));
		} break;

		default:
		#ifdef LEMON_USE_CUSTOM_CALLBACKS
		UpdateCustomLevelFlag(flag, GameWorld);
		#endif
		break;
	}


	return LEMON_SUCCESS;
}


bool UpdateLogicRelay(Object *relay, World *GameWorld)
{
	if (relay->Parent == NULL || relay->Parent->ObjectID != LEVEL_FLAG_OBJ)
	{
		MarkObjectForDeletion(relay);
		return false;
	}

	LevelFlag parentType = getSubType(relay->Parent);

	// arg2 denotes instructions to skip if true, arg3 is for false
	if (ObjectConditionIsTrue(relay, GameWorld))
	{
		if (parentType == LOGIC_RELAY)
		{
			Object *nextFlag = relay->Parent;
			int skip = relay->arg2;
			while (nextFlag != NULL && getSubType(nextFlag) == LOGIC_RELAY && skip > 0)
			{	
				skip--;
				relay = nextFlag;
				nextFlag = relay->Parent;
			} 

			parentType = getSubType(relay->Parent);
		}
		
		if (parentType == GAME_EVENT_TRIGGER)
		{
			ExecuteLevelFlagEvent(relay->Parent, GameWorld);

			return true;
		}
		else if (parentType == LOGIC_RELAY)
		{	
			return UpdateLogicRelay(relay->Parent, GameWorld);
		}
	}
	else
	{
		if (parentType == LOGIC_RELAY)
		{
			Object *nextFlag = relay->Parent;
			int skip = relay->arg3;
			while (nextFlag != NULL && getSubType(nextFlag) == LOGIC_RELAY && skip > 0)
			{	
				skip--;
				relay = nextFlag;
				nextFlag = relay->Parent;
			} 

			parentType = getSubType(relay->Parent);
		}

		if (parentType == LOGIC_RELAY)	// otherwise, the end was reached and so the overall condition is false
		{
			return UpdateLogicRelay(relay->Parent, GameWorld);
		}
	}

	return false;
}

void ExecuteLevelFlagEvent(Object *flag, World *GameWorld)
{
	triggerObjectEvent(flag, GameWorld);

	if (!hasObjectEvent(flag, GameWorld))
	{
		MarkObjectForDeletion(flag);
	}

	// any game event trigger can execute a series of events if subsequent events are set as this events' parent
	if (flag->Parent != NULL && getSubType(flag->Parent) == GAME_EVENT_TRIGGER)
	{
		if (flag->reserved & RFLAG_TO_BE_DELETED)
		{
			MarkObjectForDeletion(flag->Parent);
		}

		ExecuteLevelFlagEvent(flag->Parent, GameWorld);
	}

	return;
}