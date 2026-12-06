#include "LemonEngine.h"

RenderFrame ScreenData = {0};

float deltaTime = 0.0;


GameFlag GameFlags[GAME_FLAG_COUNT] = {0};

MessageLog Chat;

NetworkData Networking;


EngineConfig EngineSettings = { 
	.MaxGameEvents = MAX_QUEUED_GAME_EVENTS,
	.MaxObjects = MAX_OBJECTS };

RenderConfig RenderSettings = {0};

TextConfig TextSettings = {0};

DebugConfig DebugSettings = {0};


Uint64 TickNum = 0;		// Tick 0 never gets executed as it immediately incremented to 1 on the first executed GameTick



// Lemon Engine main
int RunLemonEngine(void)
{
	if (StartUpLemonEngine() != LEMON_SUCCESS)
	{
		return LEMON_ERROR;
	}

	// Game initialisation
	World *GameWorld = InitialiseWorld();
    if (GameWorld == NULL)
    {
    	return LEMON_ERROR;
    }

	StartGame(GameWorld);

	Uint64 gameTick = 0;
	Uint64 renderRefresh = 0;
    Uint64 lastFrameTime = SDL_GetTicksNS();
    Uint64 currentFrameTime = lastFrameTime;

    while(GameWorld->GameState != CLOSE_GAME)
    {
	    GetInput(GameWorld, ScreenData.Renderer);

		// Timing
		currentFrameTime = SDL_GetTicksNS();
	    Uint64 delta = (currentFrameTime - lastFrameTime);
	   	lastFrameTime = currentFrameTime;
	    deltaTime = (float)delta/NS_PER_SECOND;
	    
	    gameTick += delta;
	    renderRefresh += delta;
	    ScreenData.FrameTimer += delta;

	    // World updates
	    while (gameTick >= EngineSettings.TickDelta)
	    {
	    	gameTick -= EngineSettings.TickDelta;
			GameTick(GameWorld);
	    }

	    GameFrame(GameWorld);


	    // Render screen
	    if (renderRefresh >= RenderSettings.RenderDelta)
	    {
	    	RenderSettings.timeSlice = fClamp((float)gameTick/(float)EngineSettings.TickDelta, 0.0, 1.0);
			renderRefresh = renderRefresh % RenderSettings.RenderDelta;
		   	Render(GameWorld, &ScreenData);
		}

		// Process sound
		IterateAudio(GameWorld->MainCamera);
    }

	CloseGame(GameWorld, &ScreenData);


	return LEMON_SUCCESS;
}

int StartUpLemonEngine(void)
{
	InitialiseConsole();
	putConsole("\nStarting up...\n");

	// Check for resource data access
	FuncResult result = CheckResourceData();
	if (result == MISSING_DATA)
	{
		SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Missing Data", 
			"Missing Lemon resource data! \nPlease check that the LemonData folder is available and in the same directory as the executable.", ScreenData.Window);
		return MISSING_DATA;
	}

	if (result == INVALID_DATA)
	{
		SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Invalid Data", 
			"Lemon Resource data is missing or corrupt! \nPlease re-install the program.", ScreenData.Window);
		return MISSING_DATA;
	}

	// SDL initialisation
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMEPAD))
	{
		SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Error", "Failed to initialise SDL! \nEnsure SDL3.dll is in directory with executable.", NULL);
		return LEMON_ERROR;
	}

	if (!TTF_Init())
	{
		SDL_Quit();
		SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Error", "Failed to initialise TTF! \nEnsure SDL3_ttf.dll is in directory with executable.", NULL);
		return LEMON_ERROR;
	}

	if (LEMON_NETWORKING_ENABLED && !NET_Init())
	{
		SDL_Quit();
		TTF_Quit();
		SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Error", "Failed to initialise Networking! \nEnsure SDL3_net.dll is in directory with executable.", NULL);
		return LEMON_ERROR;
	}
	
	if (InitialiseScreen(&ScreenData, H_RESOLUTION, V_RESOLUTION, false) != LEMON_SUCCESS)
	{
		SDL_Quit();
		TTF_Quit();

		if (LEMON_NETWORKING_ENABLED)
		{
			NET_Quit();
		}
	 	SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Error", "Failed to initialise Window!", NULL);
		return LEMON_ERROR;
	}

	if (InitialiseAudio() != LEMON_SUCCESS)
	{
		SDL_Quit();
		TTF_Quit();

		if (LEMON_NETWORKING_ENABLED)
		{
			NET_Quit();
		}
		SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Error", "Failed to initialise Audio systems!", NULL);
		return LEMON_ERROR;
	}

	putConsole("SDL3 initialised!");


	// initialise global data
    InitialiseMessageLog(&Chat, 20);
    InitialiseNetworkData();
	InitialiseEngineSettings();
	InitialiseRenderSettings();
	InitialiseTextSettings();
	InitialiseDebugSettings();

    ClearInput();

    srand(time(NULL));
	
    SetWindowIcon("MissingIcon");							// Initial window icon

	putConsole("Engine initialised!");

	return LEMON_SUCCESS;
}

int CloseGame(World *GameWorld, RenderFrame *ScreenData)
{
	// Clear game data and cleanup
	DeleteCustomBindings(&DebugSettings.bindings);

	DestroyWorld(GameWorld);

	cleanUpAudioData();

	cleanUpSDLRenderer(ScreenData);

	if (LEMON_NETWORKING_ENABLED)
	{
		CleanUpNetworkData();
		NET_Quit();
	}
 	
	TTF_Quit();
    SDL_Quit();

	return LEMON_SUCCESS;
}

FuncResult CheckResourceData(void)
{
	// check textures
	char path[strlen(SPRITE_ROOT) + strlen(DEFAULT_TEXTURE) + 2];
	strcpy(path, SPRITE_ROOT);
	strcat(path, DEFAULT_TEXTURE);

	Uint64 start = SDL_GetTicks();

	FILE *test = fopen(path, "rb");

	EngineSettings.SlowDisk = (SDL_GetTicks() - start >= FILE_LOAD_SLOW_LIMIT_MS);

	if (test == NULL)
	{
		return MISSING_DATA;
	}

	fclose(test);

	return LEMON_SUCCESS;
}

int InitialiseScreen(RenderFrame *ScreenData, int width, int height, bool Fullscreen)
{
	if (ScreenData == NULL)
	{
		return MISSING_DATA;
	}

	ScreenData->Window = NULL;
	ScreenData->Renderer = NULL;
	ScreenData->Fullscreen = false;
	ScreenData->Scaled = false;
	ScreenData->FramesElapsed = 0;
	ScreenData->FrameTimer  = 0;

	// Any additional flags such as borderless or moveable can be applied here
	SDL_WindowFlags windowFlag = 0;

	if (Fullscreen == true)
	{
		windowFlag |= SDL_WINDOW_FULLSCREEN;
	}

	SDL_CreateWindowAndRenderer(GAME_TITLE, width, height, windowFlag, &ScreenData->Window, &ScreenData->Renderer);

	if (ScreenData->Window == NULL)
	{
		SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Error", "Lemon failed to create window!", NULL);
		return LEMON_ERROR;
	}

	SDL_GetWindowSizeInPixels(ScreenData->Window, &ScreenData->screenWidth, &ScreenData->screenHeight);
	ScreenData->HUDWidth = ScreenData->screenWidth;
	ScreenData->HUDHeight = ScreenData->screenHeight;
	ScreenData->HUDRatioX = 1.0;
	ScreenData->HUDRatioY = 1.0;

	if (ScreenData->Renderer == NULL)
	{
		cleanUpSDLRenderer(ScreenData);
		ScreenData->Window = NULL;

		SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Error", "Lemon failed to create renderer!", NULL);

		return LEMON_ERROR;
	}

	SDL_SetRenderLogicalPresentation(ScreenData->Renderer, width, height, SDL_LOGICAL_PRESENTATION_STRETCH);

	ScreenData->textEngine = TTF_CreateRendererTextEngine(ScreenData->Renderer);
	if (ScreenData->textEngine == NULL)
	{
		putConsoleError("Failed to create Text renderer.");
	}

	return LEMON_SUCCESS;
}

World* InitialiseWorld(void)
{
	World *GameWorld = malloc(sizeof(World));
	if (GameWorld == NULL)
	{
		return NULL;
	}


	// Game world creation
	memset(GameWorld, 0, sizeof(World));
	ResetCamera(&GameWorld->MainCamera);
    InitialiseCameraViews(&GameWorld->CameraViews);
    InitialiseTextList(&GameWorld->TextList);
    InitialiseFontList(&GameWorld->FontList);

	GameWorld->GameState = GAMEPLAY;

	CutsceneManager *manager = &GameWorld->SceneManager;
	manager->ActionQueue = NULL;
	manager->nextAction = NULL;
	
	// Object controller creation
	InitialiseObjectManager(&GameWorld->ObjectList);

	// Load backgrounds
	InitialiseBackGround(&GameWorld->WorldBackground);

	InitialisePlayerData(&GameWorld->Player);

	SetGravity(GameWorld, 1.0, 180.0);

	GameWorld->PhysicsType = PLATFORMER;

	putConsole("World Initialised!\n");


	return GameWorld;
}


void DestroyWorld(World *GameWorld)	// honestly picked this name because its funny
{
	if (GameWorld == NULL)
	{
		return;
	}

	CleanUpTrackedObjectsFromWorld(GameWorld);
	
	deleteAllSceneActions(&GameWorld->SceneManager);

	deleteAllGameEvents(&GameWorld->GameEvents);

	removeAllCameraViews(GameWorld);
	cleanUpTexts(&GameWorld->TextList);
	cleanUpFonts(&GameWorld->FontList);

	ClearObjectManager(&GameWorld->ObjectList);

	deleteAllSpriteSets(&GameWorld->WorldBackground.bgSpriteSets);
	if (GameWorld->WorldBackground.tileBG.tiles != NULL)
	{
		free(GameWorld->WorldBackground.tileBG.tiles);
	}

	free(GameWorld);

	return;
}


// Updates 60 times per second (by default)
int GameTick(World *GameWorld)
{
	if (GameWorld == NULL)
	{
		return MISSING_DATA;
	}

	if (DebugSettings.PauseEngine == ENGINE_PAUSED)
	{
		return ACTION_DISABLED;
	}

	TickNum++;

	updatePreviousPositions(&GameWorld->ObjectList);

	CameraControl(GameWorld, &GameWorld->MainCamera);

	UpdateCutscene(GameWorld);

	HandleGameEvents(GameWorld, &ScreenData);

	UpdateObjects(GameWorld);

	#ifdef LEMON_USE_CUSTOM_CALLBACKS
	Tick(GameWorld);
	#endif

	return LEMON_SUCCESS;
}


// Updates every frame
int GameFrame(World *GameWorld)
{
	if (GameWorld == NULL)
	{
		return MISSING_DATA;
	}

	if (DebugSettings.PauseEngine == ENGINE_PAUSED)
	{
		return ACTION_DISABLED;
	}

	updateObjectsFrame(GameWorld);

	updateObjectDisplays(GameWorld);

	#ifdef LEMON_USE_CUSTOM_CALLBACKS
	Update(GameWorld);
	#endif

	updateNetworking(GameWorld);

	return LEMON_SUCCESS;
}


void RenderEngine(Camera renderCamera, World *GameWorld, SDL_Renderer *Screen)
{
	if (EngineSettings.Interp && DebugSettings.PauseEngine == 0) 	// camera interpolation
	{
		renderCamera.CameraX = renderCamera.prevCameraX + ((renderCamera.CameraX - renderCamera.prevCameraX) * RenderSettings.timeSlice);
		renderCamera.CameraY = renderCamera.prevCameraY + ((renderCamera.CameraY - renderCamera.prevCameraY) * RenderSettings.timeSlice);
	}

	renderCamera.zoomedWidth = renderCamera.width / renderCamera.zoomX;
	renderCamera.zoomedHeight = renderCamera.height / renderCamera.zoomY;
	renderCamera.CameraX += (float)((renderCamera.width - renderCamera.zoomedWidth) / 2);
	renderCamera.CameraY += (float)((renderCamera.zoomedHeight - renderCamera.height) / 2);
	

	SDL_SetRenderScale(Screen, renderCamera.zoomX, renderCamera.zoomY);
	SDL_SetRenderLogicalPresentation(Screen, renderCamera.width, renderCamera.height, SDL_LOGICAL_PRESENTATION_STRETCH);

	renderBackGroundSprite(renderCamera, &GameWorld->WorldBackground, Screen);


	drawObjects(renderCamera, GameWorld, Screen);

	if (RenderSettings.drawHitboxes)
	{
		drawHitboxes(renderCamera, GameWorld, Screen);
	}

	if (RenderSettings.drawBSP)
	{
		renderBSPNode(GameWorld->ObjectList.staticGeometry.root, renderCamera, Screen);
	}

	FPSCounter(GameWorld);

	RenderTextElements(renderCamera, GameWorld, Screen);

	return;
}


int Render(World *GameWorld, RenderFrame *ScreenData)
{
	if (GameWorld == NULL || ScreenData == NULL || ScreenData->Renderer == NULL)
	{
		return MISSING_DATA;
	}

	// main camera
	SDL_SetRenderDrawColor(ScreenData->Renderer, 0, 0, 0, 0xFF);
	SDL_RenderClear(ScreenData->Renderer);

	RenderEngine(GameWorld->MainCamera, GameWorld, ScreenData->Renderer);
	
	SDL_RenderPresent(ScreenData->Renderer);

	
	return LEMON_SUCCESS;
}


void InitialiseCameraViews(CameraViewList *list)
{
	CameraView *views = list->views;
	for (int i = 0; i < VIEW_COUNT; i++)
	{
		ResetCamera(&views[i].cam);
		views[i].viewXPos = 0.0;
		views[i].viewYPos = 0.0;
		views[i].viewWidth = 100.0;
		views[i].viewHeight = 100.0;
		views[i].direction = DEFAULT_DIRECTION;
		views[i].layer = MIDDLEGROUND;
		views[i].useMainCam = false;
		ClearObjectReference(&views[i].attachedObj);
		views[i].target = NULL;

		views[i].ticksUntilRefresh = 1;
		views[i].nextRender = 0;

		views[i].active = false;
	}

	return;
}

CameraView* addCameraViewToList(float camX, float camY, int camWidth, int camHeight, float viewPosX, float viewPosY, float width, float height, bool useMain, CameraViewList *list)
{
	if (camWidth < MINIMUM_SCREEN_WIDTH || camHeight < MINIMUM_SCREEN_HEIGHT || list == NULL)
	{
		return NULL;
	}

	CameraView *views = list->views;

	for (int i = 0; i < VIEW_COUNT; i++)
	{	
		if (!views[i].active)
		{
			views[i].active = true;

			ResetCamera(&views[i].cam);
			views[i].cam.CameraX = camX;
			views[i].cam.CameraY = camY;
			views[i].cam.prevCameraX = camX;
			views[i].cam.prevCameraY = camY;
			views[i].cam.width = camWidth;
			views[i].cam.height = camHeight;
			views[i].cam.zoomedWidth = camWidth;
			views[i].cam.zoomedHeight = camHeight;
			
			views[i].viewXPos = viewPosX - (width / 2.0);
			views[i].viewYPos = -viewPosY - (height / 2.0);
			views[i].viewWidth = width;
			views[i].viewHeight = height;

			views[i].layer = MIDDLEGROUND;
			views[i].useMainCam = useMain;

			views[i].nextRender = TickNumber();
			views[i].ticksUntilRefresh = EngineSettings.GameTicksPerSecond / DEFAULT_VIEW_REFRESH_RATE;

			// create streamed texture to display camera view
			views[i].target = SDL_CreateTexture(ScreenData.Renderer, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_TARGET, camWidth, camHeight);

			if (views[i].target == NULL)
			{
				removeCameraView(&views[i]);
				return NULL;
			}

			return &views[i];
		}
	}

	return NULL;
}

CameraView* addCameraView(float camX, float camY, int camWidth, int camHeight, float viewX, float viewY, float viewWidth, float viewHeight, World *GameWorld)
{
	return addCameraViewToList(camX, camY, camWidth, camHeight, viewX, viewY, viewWidth, viewHeight, false, &GameWorld->CameraViews); 
}

CameraView* addMainCameraView(float viewX, float viewY, float width, float height, World *GameWorld)
{
	return addCameraViewToList(0.0, 0.0, GameWorld->MainCamera.width, GameWorld->MainCamera.height, viewX, viewY, width, height, true, &GameWorld->CameraViews);
}

void attachCameraViewToObject(CameraView *input, Object *attach)
{
	if (input == NULL || attach == NULL)
	{
		return;
	}

	if (!ObjectDeleted(input->attachedObj))
	{
		setRenderModeOverride(input->attachedObj.obj, DEFAULT_TO_SPRITE);
	}

	SetObjectReference(&input->attachedObj, attach);
	attach->ObjectDisplay.RenderModeOverride = DO_NOT_RENDER;

	return;
}

CameraView* getCameraView(World *GameWorld, int id)
{
	if (id < 0 || id >= VIEW_COUNT || GameWorld == NULL)
	{
		return NULL;
	}

	if (GameWorld->CameraViews.views[id].active)
	{
		return &GameWorld->CameraViews.views[id];
	}
	else
	{
		return NULL;
	}
}

void printCameraViewInfo(CameraViewList *list)
{
	CameraView *views = list->views;
	for (int i = 0; i < VIEW_COUNT; i++)
	{
		if (views[i].active)
		{
			Object *attached = views[i].attachedObj.obj;
			if (attached != NULL)
			{
				putConsole("%d: (Active) (Attached object Index: %d) CamX: %.2f CamY: %.2f  Ticks until render: %lld", 
					i, attached->index, views[i].cam.CameraX, views[i].cam.CameraY, views[i].cam.zoomedWidth, views[i].ticksUntilRefresh);
			}
			else
			{
				putConsole("%d: (Active) (No attached object) CamX: %.2f CamY: %.2f  Ticks until render: %lld", 
					i, views[i].cam.CameraX, views[i].cam.CameraY, views[i].ticksUntilRefresh);
			}
		}
	}
}

void removeCameraView(CameraView *input)
{
	if (input == NULL || input->active == false)
	{
		return;
	}

	input->active = false;

	if (!ObjectDeleted(input->attachedObj))
	{
		setRenderModeOverride(input->attachedObj.obj, DEFAULT_TO_SPRITE);
	}

	ClearObjectReference(&input->attachedObj);

	if (input->target != NULL)
	{
		SDL_DestroyTexture(input->target);
		input->target = NULL;
	}

	return;
}

void removeAllCameraViewsFromList(CameraViewList *list)
{
	for (int i = 0; i < VIEW_COUNT; i++)
	{	
		if (list->views[i].active)
		{
			removeCameraView(&list->views[i]);
		}
	}

	return;
}

void removeAllCameraViews(World *GameWorld)
{
	removeAllCameraViewsFromList(&GameWorld->CameraViews);

	return;
}

void renderCameraViews(Camera mainCam, World *GameWorld, SDL_Renderer *Screen, Layer drawLayer)
{
	if (RenderSettings.drawCamViews == false || GameWorld == NULL)
	{
		return;
	}

	CameraView *list = GameWorld->CameraViews.views;

	bool prevHUD = RenderSettings.drawHUD;
	RenderSettings.drawHUD = false;
	RenderSettings.drawCamViews = false;

	float halfW = (float)(mainCam.width >> 1);
	float halfH = (float)(mainCam.height >> 1);
	SDL_FRect box = {0};

	SDL_Texture *previousTarget = SDL_GetRenderTarget(Screen);

	for (int i = 0; i < VIEW_COUNT; i++)
	{
		if (!list[i].active)
		{
			continue;
		}

		if (list[i].attachedObj.obj != NULL)
		{
			if (ObjectDeleted(list[i].attachedObj))
			{
				removeCameraView(&list[i]);
				continue;
			}

			Object *attached = GetObject(list[i].attachedObj);

			list[i].layer = getDisplayLayer(attached);
			list[i].direction = getDisplayDirection(attached);


			PhysicsBox *objBox = &attached->ObjectBox;
			if (getRenderMode(attached) == SINGLE)
			{
				box.w = list[i].viewWidth;
				box.h = list[i].viewHeight;
				box.x = (objBox->xSize / 2) + objBox->xPos - (box.w / 2.0) + halfW;
				box.y = (objBox->ySize / 2) - objBox->yPos + (box.h / 2.0) + halfH;	
			}
			else
			{
				box.w = objBox->xSize;
				box.h = objBox->ySize;
				box.x = halfW + objBox->xPos;
				box.y = halfH - objBox->yPos - box.h;
			}	
		}
		else
		{
			box.x = list[i].viewXPos + halfW;
			box.y = list[i].viewYPos + halfH;
			box.w = list[i].viewWidth;
			box.h = list[i].viewHeight;
		}

		if (list[i].layer != drawLayer)
		{
			continue;
		}

		if (list[i].layer != HUD)
		{
			box.x -= mainCam.CameraX;
			box.y += mainCam.CameraY;
		}

		if (box.x > GameWorld->MainCamera.zoomedWidth || box.y > GameWorld->MainCamera.zoomedHeight || box.x + box.w < 0 || box.y + box.h < 0)
		{
			continue;
		}

		if (list[i].nextRender <= TickNumber())
		{
			if (list[i].target == NULL)
			{
				removeCameraView(&list[i]);
				continue;			
			}

			SDL_SetRenderTarget(Screen, list[i].target);
			SDL_RenderClear(Screen);

			if (list[i].useMainCam)
			{
				RenderEngine(mainCam, GameWorld, Screen);
			}
			else
			{
				RenderEngine(list[i].cam, GameWorld, Screen);
			}

			SDL_SetRenderTarget(Screen, previousTarget);

			list[i].nextRender = TickNumber() + list[i].ticksUntilRefresh;
		}

		if (list[i].direction != DEFAULT_DIRECTION)
		{
			SDL_RenderTextureRotated(Screen, list[i].target, NULL, &box, list[i].direction - DEFAULT_DIRECTION, NULL, SDL_FLIP_NONE);
		}
		else
		{
			SDL_RenderTexture(Screen, list[i].target, NULL, &box);
		}
	}

	RenderSettings.drawHUD = prevHUD;
	RenderSettings.drawCamViews = true;

	return;
}


int hashGameFlag(const char name[])
{
	int hash = 5381;

	int i = 0;

	while (name[i] != '\0' && i < MAX_LEN)
	{
		hash = (hash * 33) + name[i];
		i++;
	}

	return (hash % GAME_FLAG_COUNT);
}

void AddGameFlag(const char name[], int startValue)
{
	int length = strlen(name);
	if (length >= MAX_LEN || name[0] < 32)
	{
		return;
	}

	int index = hashGameFlag(name);

	if (GAME_FLAGS_OPEN_ADDRESSING)
	{
		// this allows open addressing
		int count = 0;

		while (GameFlags[index].name[0] != '\0' && count < GAME_FLAG_COUNT)
		{
			if (length == GameFlags[index].nameLength && strcmp(GameFlags[index].name, name) == 0)
			{
			 	count = GAME_FLAG_COUNT;
			}
			else
			{
				count++;
				index = (index + 1) % GAME_FLAG_COUNT;
			}
		}
	}

	if (GameFlags[index].name[0] == '\0')
	{
		strcpy(GameFlags[index].name, name);
		GameFlags[index].value = startValue;
		GameFlags[index].nameLength = length;

		updateServerFlag(&GameFlags[index]);
	}
	else
	{
		putConsoleError("Failed to create GameFlag %s", name);
	}

	return;
}

// returns value
int CheckGameFlag(const char name[])
{
	if (name[0] < 32)
	{
		return -1;
	}

	int index = GetGameFlag(name);
	
	if (index != -1)
	{
		return GameFlags[index].value;
	}

	return -1;
}

// returns index
int GetGameFlag(const char name[])
{
	if (name[0] < 32)
	{
		return -1;
	}

	int index = hashGameFlag(name);

	if (GAME_FLAGS_OPEN_ADDRESSING)
	{
		// this allows open addressing
		int length = strlen(name);
		int count = 0;

		while (GameFlags[index].name[0] != '\0' && count < GAME_FLAG_COUNT)
		{
			if (length == GameFlags[index].nameLength && strcmp(GameFlags[index].name, name) == 0)
			{
				return index;
			}
			
			count++;
			index = (index + 1) % GAME_FLAG_COUNT;
		}
	}
	
	if (GameFlags[index].name[0] != '\0')
	{
		return index;
	}

	return -1;
}

void SetGameFlag(const char name[], int newValue)
{
	if (name[0] < 32)
	{
		return;
	}

	int index = GetGameFlag(name);

	if (index != -1)
	{
		GameFlags[index].value = newValue;

		updateServerFlag(&GameFlags[index]);	
	}

	return;
}

void ChangeGameFlagBy(const char name[], int value)
{
	if (name[0] < 32)
	{
		return;
	}

	int index = GetGameFlag(name);
	
	if (index != -1)
	{
		GameFlags[index].value += value;

		updateServerFlag(&GameFlags[index]);
	}

	return;
}


Uint64 TickNumber(void)
{
	return TickNum;
}

void SetTickNumber(Uint64 input)
{
	TickNum = input;

	return;
}

int FPSCounter(World *GameWorld)
{
	static Text *textRef = NULL;

    ScreenData.FramesElapsed++;

	if (ScreenData.FrameTimer > FRAMERATE_UPDATE_TICK)
    {
    	if (DebugSettings.FPSCounter)
		{
			char buffer[40] = {0};
	        snprintf(buffer, 40, "%d FPS", INTERP_FRAMERATE(ScreenData.FramesElapsed));

	        if (textRef == NULL)
	        {
	        	textRef = AddText(buffer, 20 - (ScreenData.HUDWidth >> 1), (ScreenData.HUDHeight >> 1) - 60, GameWorld);
	        }
	        else
	        {
	        	ModifyText(textRef, buffer);
	        }
		} 
       
	    ScreenData.FramesElapsed = 0;
	    ScreenData.FrameTimer = ScreenData.FramesElapsed % (Uint64)FRAMERATE_UPDATE_TICK;
    }

    if (DebugSettings.FPSCounter == 0 && textRef != NULL)
    {
 		RemoveText(textRef, GameWorld);
 		textRef = NULL;
    }

	return LEMON_SUCCESS;
}


int InitialiseBackGround(BackgroundData *input)
{
	if (input == NULL)
	{
		return MISSING_DATA;
	}

	input->bgParallax = 0.1;
	input->BackgroundSpriteBuffer = NULL;
	input->BackgroundRenderMode = DEFAULT_TO_SPRITE;
	InitialiseSpriteSetList(&input->bgSpriteSets);

	input->tileBG.tiles = NULL;
	input->tileBG.GridWidth = 0;
	input->tileBG.GridHeight = 0;
	input->tileBG.tileWidth = X_TILESCALE;
	input->tileBG.tileHeight = Y_TILESCALE;
	input->tileBG.xPos = 0.0;
	input->tileBG.yPos = 0.0;

	loadSpriteSetFromFile("BackGrounds", &input->bgSpriteSets, BACKGROUND_SETID);
	
	
	return LEMON_SUCCESS;
}

int cleanUpSDLRenderer(RenderFrame *ScreenData)
{
	deleteSprite(EngineSettings.DefaultTexture);
	cleanUpTextData(ScreenData);

	SDL_DestroyRenderer(ScreenData->Renderer);
    SDL_DestroyWindow(ScreenData->Window);
    ScreenData->Renderer = NULL;
    ScreenData->Window = NULL;

	return LEMON_SUCCESS;
}


bool SetWindowIcon(const char fileName[])
{
	if (fileName == NULL)
	{
		return false;
	}

	char path[PATH_MAX_LEN]; 
	snprintf(path, PATH_MAX_LEN, "%s%s.bmp", SPRITE_ROOT, fileName);

	SDL_Surface *icon = SDL_LoadBMP(path);

	if (icon == NULL)
	{
		putConsoleError("Error loading window icon: %s", SDL_GetError());
		return false;
	}
	
	bool result =  SDL_SetWindowIcon(ScreenData.Window, icon);
	SDL_DestroySurface(icon);

	return result;
}


bool SetWindowTitle(const char newTitle[])
{
	if (newTitle == NULL || strlen(newTitle) >= MAX_LEN)
	{
		return false;
	}

	return SDL_SetWindowTitle(ScreenData.Window, newTitle);
}

int setVsync(bool enabled)
{
	if (enabled)
	{
		SDL_SetRenderVSync(ScreenData.Renderer, 1);
	}
	else
	{
		SDL_SetRenderVSync(ScreenData.Renderer, 0);
	}

	RenderSettings.vSync = enabled;

	return LEMON_SUCCESS;
}

int setTickRate(int desiredTickRate)
{
	if (desiredTickRate > 1000 || desiredTickRate < 1)
	{
		return INVALID_DATA;
	}

	EngineSettings.GameTicksPerSecond = desiredTickRate;

	EngineSettings.TickDelta = (Uint64)(NS_PER_SECOND/(double)EngineSettings.GameTicksPerSecond);

	if (EngineSettings.GameTicksPerSecond == RenderSettings.RendersPerSecond)
	{
        RenderSettings.RenderDelta = EngineSettings.TickDelta;
	}

	return LEMON_SUCCESS;
}


int setRenderRefreshRate(int desiredRenderRate)
{
	if (desiredRenderRate > 1000000 || desiredRenderRate < 1)
	{
		return INVALID_DATA;
	}

	RenderSettings.RendersPerSecond = desiredRenderRate;

	RenderSettings.RenderDelta = (Uint64)(NS_PER_SECOND/(double)RenderSettings.RendersPerSecond);

	if (EngineSettings.GameTicksPerSecond == RenderSettings.RendersPerSecond)
	{
        EngineSettings.TickDelta = RenderSettings.RenderDelta;
	}

	return LEMON_SUCCESS;
}

void putConsole(const char input[], ...)
{
	if (input[0] == '\0')
	{
		return;
	}

	char consoleString[MESSAGE_LENGTH] = {0};

	va_list argptr;
    va_start(argptr, input);
    vsnprintf(consoleString, MESSAGE_LENGTH, input, argptr);
    va_end(argptr);

    AddMessageToLog(consoleString, LOCAL_CLIENT_ID, &DebugSettings.consoleHistory);

    if (DebugSettings.consoleOpen)
    {
    	DrawMessageLogToText(&DebugSettings.consoleHistory, &DebugSettings.ConsoleText[1]);
    }

	return;
}


void putConsoleTS(const char input[], ...)
{
	if (input[0] == '\0')
	{
		return;
	}

	char consoleString[MESSAGE_LENGTH] = {0};
	char buffer[MESSAGE_LENGTH] = {0};

	snprintf(buffer, MESSAGE_LENGTH, "[Tick: %llu] %s", (long long unsigned int)TickNum, input);

	va_list argptr;
    va_start(argptr, input);
    vsnprintf(consoleString, MESSAGE_LENGTH, buffer, argptr);
    va_end(argptr);

    AddMessageToLog(consoleString, LOCAL_CLIENT_ID, &DebugSettings.consoleHistory);

   	if (DebugSettings.consoleOpen)
    {
    	DrawMessageLogToText(&DebugSettings.consoleHistory, &DebugSettings.ConsoleText[1]);
    }
	
	return;
}

void putConsoleError(const char input[], ...)
{
	if (input[0] == '\0' || !DebugSettings.showErrors)
	{
		return;
	}

	char consoleString[MESSAGE_LENGTH] = {0};
	char errorString[MESSAGE_LENGTH] = {0};

	snprintf(errorString, MESSAGE_LENGTH, "Error: %s", input);

	va_list argptr;
    va_start(argptr, input);
    vsnprintf(consoleString, MESSAGE_LENGTH, errorString, argptr);
    va_end(argptr);

    AddMessageToLog(consoleString, LOCAL_CLIENT_ID, &DebugSettings.consoleHistory);

    if (DebugSettings.consoleOpen)
    {
    	DrawMessageLogToText(&DebugSettings.consoleHistory, &DebugSettings.ConsoleText[1]);
    }

    return;
}

void InitialiseMessageLog(MessageLog *input, int linesToDisplay)
{
	input->nextAvailable = 0;
	input->select = 0;
	input->logCount = 0;
	input->scrollVal = 0;
	input->displayLines = linesToDisplay;
	memset(input->Log, 0, sizeof(ChatMessage) * MESSAGE_LOG_COUNT);

	return;
}

ChatMessage* AddMessageToLog(const char msg[], int ID, MessageLog *history)
{
	if (msg[0] == '\0')
	{
		return NULL;
	}

	ChatMessage *list = history->Log;

	// just in case 
	history->nextAvailable = modulo(history->nextAvailable, MESSAGE_LOG_COUNT);

	ChatMessage *msgSlot = &list[history->nextAvailable];
	LemonStrncpy(msgSlot->message, msg, MESSAGE_LENGTH);
	msgSlot->tickSent = TickNumber();
	msgSlot->speakerID = ID;

	history->select = -1;
	
	history->nextAvailable = modulo(history->nextAvailable + 1, MESSAGE_LOG_COUNT);
	history->logCount++;

	return msgSlot;
}

void SetMessageTickSent(ChatMessage *input, Uint64 tickSent)
{
	if (input == NULL)
	{
		return;
	}

	input->tickSent = tickSent;

	return;
}

bool ScrollUpMessageLog(MessageLog *log)
{
	if (log->scrollVal >= MESSAGE_LOG_COUNT * MESSAGE_LENGTH)
	{
		return false;
	}

	ChatMessage *msgList = log->Log;

	int index = modulo(log->nextAvailable - 1, MESSAGE_LOG_COUNT);
	int lineCount = 0;

	while (lineCount < log->scrollVal && index != log->nextAvailable && msgList[index].message[0] != '\0')
	{
		lineCount += StringLineCount(msgList[index].message, MESSAGE_LENGTH);

		index = modulo(index - 1, MESSAGE_LOG_COUNT);
	}

	lineCount -= log->scrollVal;

	while (lineCount <= log->displayLines && index != log->nextAvailable && msgList[index].message[0] != '\0')
	{
		lineCount += StringLineCount(msgList[index].message, MESSAGE_LENGTH);

		index = modulo(index - 1, MESSAGE_LOG_COUNT);
	}

	if (lineCount > log->displayLines)
	{
		log->scrollVal++;
		return true;
	}
	else
	{
		return false;
	}
}

bool ScrollDownMessageLog(MessageLog *log)
{
	if (log->scrollVal <= 0)
	{
		return false;
	}

	log->scrollVal--;

	return true;
}

char* SelectNextMessageLog(MessageLog *history)
{
	if (history->select == -1)
	{
		history->select = modulo(history->nextAvailable - 1, MESSAGE_LOG_COUNT);

		return history->Log[history->select].message;
	}

	int next = modulo(history->select + 1, MESSAGE_LOG_COUNT);

	if (next != history->nextAvailable || history->Log[next].message[0] != '\0')
	{
		history->select = next;
	}
		
	return history->Log[history->select].message;
}

char* SelectPreviousMessageLog(MessageLog *history)
{
	if (history->select == -1)
	{
		history->select = modulo(history->nextAvailable - 1, MESSAGE_LOG_COUNT);

		return history->Log[history->select].message;
	}

	int previous = modulo(history->select - 1, MESSAGE_LOG_COUNT);

	if (history->select != history->nextAvailable && history->Log[previous].message[0] != '\0')
	{
		history->select = previous;
	}

	return history->Log[history->select].message;
}

char* GetLatestMessageFromLog(MessageLog *history)
{
	int current = modulo(history->nextAvailable - 1, MESSAGE_LOG_COUNT);
	return history->Log[current].message;
}

void DrawMessageLogToText(MessageLog *log, Text *renderText)
{
	if (log == NULL || renderText == NULL || renderText->text == NULL || log->displayLines < 1)
	{
		return;
	}

	ChatMessage *history = log->Log;	

	int index = modulo(log->nextAvailable - 1, MESSAGE_LOG_COUNT);
	char all[MESSAGE_LENGTH * (log->displayLines + 1)];
	memset(all, 0, MESSAGE_LENGTH * log->displayLines);

	// navigate to top line after scroll
	int scrollDistance = log->scrollVal;
	int msgLineCount = 0;
	while (scrollDistance > 0)
	{
		msgLineCount = StringLineCount(history[index].message, MESSAGE_LENGTH);
		scrollDistance -= msgLineCount;
		index = modulo(index - 1, MESSAGE_LOG_COUNT);
	}

	// here scrollDistance is either 0 or less than 0
	int lastEntryLineCount = -scrollDistance;
	int lastIndex = modulo(index + 1, MESSAGE_LOG_COUNT);

	int firstLineCount = 0;
	int iterations = 0;

	// find first line
	for (int i = lastEntryLineCount; i < log->displayLines; i += msgLineCount)
	{
		if (history[index].message[0] == '\0')
		{
			iterations++;
			break;
		}

		// get line count of next entry
		msgLineCount = StringLineCount(history[index].message, MESSAGE_LENGTH);

		if (i + msgLineCount >= log->displayLines)
		{
			// number of lines in this entry is more than remaining lines to draw; only draw the last few lines that can fit
			firstLineCount = log->displayLines - i;
		}
		else
		{
			index = modulo(index - 1, MESSAGE_LOG_COUNT);
		}

		iterations++;
	}

	// add first line
	if (history[index].message[0] != '\0')
	{
		if (firstLineCount == 0)
		{
			strcpy(all, history[index].message);
		}
		else
		{
			// number of lines in this entry is more than remaining lines to draw; only draw the last few lines that can fit
			CopyStringLinesFromEnd(history[index].message, all, firstLineCount, MESSAGE_LENGTH);
		}
		strcat(all, "\n");
	}

	index = modulo(index + 1, MESSAGE_LOG_COUNT);


	// add middle lines
	for (int i = 1; i < iterations; i++)
	{
		if (history[index].message[0] == '\0')
		{
			break;
		}
		
		strcat(all, history[index].message);

		if (i != iterations - 1)
		{
			strcat(all, "\n");
		}

		index = modulo(index + 1, MESSAGE_LOG_COUNT);
	}

	// add final line
	if (lastEntryLineCount > 0)
	{
		// add first n lines where n = totalLines - scrollVal to 'all'
		int length = strlen(all);
		all[length] = '\n';
		length++;
		CopyStringLines(history[lastIndex].message, all + length, lastEntryLineCount, MESSAGE_LENGTH);
	}


 	ModifyText(renderText, all);

	return;
}

void AddMessageToChat(const char msg[], int ID, Uint64 tickSent)
{
	// chatlog copy
	SetMessageTickSent(AddMessageToLog(msg, ID, &Chat), tickSent);

	// console copy
	char chatMsg[MESSAGE_LENGTH] = {0};

	const char *username = getUsername(ID);

	if (username != NULL && username[0] != '\0')
	{
		LemonStrncpy(chatMsg, username, MESSAGE_LENGTH);
		strcat(chatMsg, ": ");
	}

	int length = strlen(chatMsg);
	LemonStrncpy(chatMsg + length, msg, MESSAGE_LENGTH - length);

	putConsole(chatMsg);

	return;
}


int ResetCamera(Camera *inputCam)
{
	if (inputCam == NULL)
	{
		return MISSING_DATA;
	}

	inputCam->CameraX = 0;
	inputCam->CameraY = 0;
	inputCam->maxCameraX = GetConVarAsFloat("ply_boundx");
	inputCam->minCameraX = -inputCam->maxCameraX;
	inputCam->maxCameraY = GetConVarAsFloat("ply_boundy");
	inputCam->minCameraY = -inputCam->maxCameraY;
	inputCam->CameraXBuffer = 0;
	inputCam->CameraYBuffer = 0;
	inputCam->CameraMode = FOLLOW_PLAYER;

	inputCam->zoomX = 1.0;
	inputCam->zoomY = 1.0;
	inputCam->zoomedWidth = ScreenData.screenWidth;
	inputCam->zoomedHeight = ScreenData.screenHeight;
	inputCam->width = ScreenData.screenWidth;
	inputCam->height = ScreenData.screenHeight;

	return LEMON_SUCCESS;
}

int SetCameraToHUD(Camera *inputCam)
{
	if (inputCam == NULL)
	{
		return MISSING_DATA;
	}

	ResetCamera(inputCam);
	inputCam->width = ScreenData.HUDWidth;
	inputCam->height = ScreenData.HUDHeight;
	inputCam->zoomedWidth = ScreenData.HUDWidth;
	inputCam->zoomedHeight = ScreenData.HUDHeight;

	return LEMON_SUCCESS;
}

int setCameraPos(Camera *input, float xPos, float yPos)
{
	if (input == NULL) { return MISSING_DATA; }

	input->CameraX = clamp(xPos, input->minCameraX, input->maxCameraX);
	input->CameraY = clamp(yPos, input->minCameraY, input->maxCameraY);;

	if (DEBUG_MODE)
	{
		input->CameraX = xPos;
		input->CameraY = yPos;
	}

	return LEMON_SUCCESS;
}

void InitialiseEngineSettings(void)
{
	EngineSettings.PreservedSpriteSets = PRESERVED_SPRITESETS;
	EngineSettings.ReservedObjects = RESERVED_OBJECTS;

	EngineSettings.MaxSoundsPerChannel = MAX_SOUNDS_PER_CHANNEL;
	EngineSettings.MaxSceneActions = MAX_SCENEACTIONS;

	EngineSettings.GameTicksPerSecond = 0;
	EngineSettings.TickDelta = 999999999;
	setTickRate(TICKS_PER_SECOND);

	EngineSettings.DefaultTexture = createSprite(DEFAULT_TEXTURE, TILE);

	EngineSettings.SlowDisk = false;
	EngineSettings.Interp = INTERPOLATION_ENABLED;
}

void InitialiseRenderSettings(void)
{
	RenderSettings.drawSprites = true;
	RenderSettings.drawBackGround = true;
	RenderSettings.drawParticles = true;
	RenderSettings.drawHUD = true;
	RenderSettings.drawCamViews = true;

	RenderSettings.drawBSP = false;
	RenderSettings.drawHitboxes = false;
	RenderSettings.HitboxThickness = 4;

	RenderSettings.maxObjects = MAX_OBJECTS_RENDER;
	RenderSettings.maxParticles = MAX_PARTICLES_RENDER;
	RenderSettings.maxUIElements = MAX_HUD_ELEMENTS_RENDER;

	RenderSettings.drawnObjects = 0;

	RenderSettings.RendersPerSecond = 0;
	RenderSettings.RenderDelta = 1;
	setRenderRefreshRate(RENDERS_PER_SECOND);

	setVsync(VSYNC_DEFAULT);
}


void InitialiseTextSettings(void)
{
	TextSettings.defaultTextPointSize = DEFAULT_TEXT_SIZE;
	TextSettings.portraitSize = 200;
	strcpy(TextSettings.defaultFont, DEFAULT_FONT);

	TextSettings.Typing = SDL_TextInputActive(ScreenData.Window);
	TextSettings.userInput.index = -1;
	TextSettings.cursorXPos = 0.0;
	TextSettings.cursorYPos = 0.0;

	TextSettings.typingText = NULL;
	TextSettings.typingTextSource = NULL;
}

void InitialiseDebugSettings(void)
{
	DebugSettings.DebugTextColour.r = 255;
	DebugSettings.DebugTextColour.g = 255;
	DebugSettings.DebugTextColour.b = 255;
	DebugSettings.DebugTextColour.a = SDL_ALPHA_TRANSPARENT;
	DebugSettings.DebugTextPointSize = 18.0;

	DebugSettings.DebugTextDisplayMode = DEBUG_TEXT_DISABLED;
	DebugSettings.DebugTextInfoPreset = 0;
	DebugSettings.FPSCounter = 0;
	DebugSettings.CameraInfo = 0;
	DebugSettings.DebugOverlay = 0;
	DebugSettings.SoundInfo = 0;
	DebugSettings.showEvents = false;
	DebugSettings.showSceneActions = DEBUG_MODE ? true : false;
	DebugSettings.showSpriteset = false;
	DebugSettings.showErrors = DEBUG_MODE ? true : false;

	DebugSettings.consoleOpen = false;
	DebugSettings.consoleFocus = false;

	DebugSettings.PauseEngine = ENGINE_UNPAUSED;

	DebugSettings.noclip = false;

	memset(&DebugSettings.DebugFont, 0, sizeof(Font));
    DebugSettings.DebugFont.font = TTF_OpenFont(DEBUG_FONT, DebugSettings.DebugTextPointSize);
    DebugSettings.DebugFont.deleteWhenUnused = false;
    InitialiseTextList(&DebugSettings.DebugTextList);
}


int SetGravity(World *GameWorld, float force, float directionDegrees)
{
	if (GameWorld == NULL)
	{
		return MISSING_DATA;
	}


	double directionRadian = directionDegrees * DEGREE_TO_RADIAN_PI;

	double sinVal = sin(directionRadian);
	double cosVal = cos(directionRadian);

	GameWorld->GlobalGravityX = (float)(force * sinVal);
	GameWorld->GlobalGravityY = (float)(force * cosVal);

	if (fabs(GameWorld->GlobalGravityX) < 0.01)
	{
		GameWorld->GlobalGravityX = 0.0;
	}

	if (fabs(GameWorld->GlobalGravityY) < 0.01)
	{
		GameWorld->GlobalGravityY = 0.0;
	}


	return LEMON_SUCCESS;
}


// Utility functions
int clamp(int input, int lowerBound, int upperBound)
{
	if (lowerBound > upperBound)
	{
		return input;
	}

	if (input < lowerBound)
		return lowerBound;

	if (input > upperBound)
		return upperBound;
	
	return input;
}

double dClamp(double input, double lowerBound, double upperBound)
{
	if (lowerBound > upperBound)
	{
		return input;
	}
	
	if (input < lowerBound)
	{
		return lowerBound;
	}

	if (input > upperBound)
	{
		return upperBound;
	}

	return input;
}

float fClamp(float input, float lowerBound, float upperBound)
{
	if (lowerBound > upperBound)
	{
		return input;
	}

	if (input < lowerBound)
	{
		return lowerBound;
	}

	if (input > upperBound)
	{
		return upperBound;
	}

	return input;
}


bool inRange(int input, int low, int high)
{
	if (input < low || input > high)
	{
		return false;
	}
	else 
	{
		return true;
	}
	
}

bool inRangeExclusive(int input, int low, int high)
{
	if (input <= low || input >= high)
	{
		return false;
	}
	else 
	{
		return true;
	}
	
}

int max(int left, int right)
{
	if (left >= right)
	{
		return left;
	}
	else
	{
		return right;
	}
}

int min(int left, int right)
{
	if (left <= right)
	{
		return left;
	}
	else
	{
		return right;
	}
}

int modulo(int x, int N)
{
    return (x % N + N) % N;
}

float fModulo(float x, float N)
{
	return (x - (N * floor(x/N)));   
}


void StringToUpper(char input[], int capacity)
{
	int i = 0;

	while (input[i] != '\0' && i < capacity - 1)
	{
		input[i] = toupper(input[i]);
		
		i++;
	}

	return;
}

void StringToLower(char input[], int capacity)
{
	int i = 0;

	while (input[i] != '\0' && i < capacity - 1)
	{
		input[i] = tolower(input[i]);
		
		i++;
	}

	return;
}

int LemonStrncpy(char dest[], const char source[], int capacity)	// safer version of strncpy; always guarantees that string is null-terminated
{
	if (capacity < 2 || source == NULL)
	{
		return 0;
	}

	int i = 0;
	while (source[i] != '\0' && i < capacity - 1)
	{
		dest[i] = source[i];
		i++;
	}

	dest[i] = '\0';

	return i;
}

int LemonStrcat(char dest[], const char attach[], int capacity)
{
	if (capacity < 2)
	{
		return 0;
	}

	int i = 0;
	while (dest[i] != '\0' && i < capacity - 1)
	{
		i++;
	}

	if (i == capacity - 1)
	{
		return i;
	}

	int attachIndex = 0;
	while (i < capacity - 1 && attach[attachIndex] != '\0')
	{
		dest[i] = attach[attachIndex];
		attachIndex++;
		i++;
	}

	dest[i] = '\0';

	return i;
}

void RemoveChar(char string[], char remove, int capacity)
{
	if (string == NULL || remove == '\0' || capacity < 2)
	{
		return;
	}
				
	int newIndex = 0;
	int oldIndex = 0;
	while (oldIndex < capacity - 1 && string[oldIndex] != '\0')
	{
		if (string[oldIndex] != remove)
		{
			string[newIndex] = string[oldIndex];		
			newIndex++;
		}


		oldIndex++;
	}

	string[newIndex] = '\0';

	return;
}

bool StringEquals(const char *first, const char *second)
{
	int i = 0;
	while (first[i] != '\0' && first[i] == second[i])
	{
		i++;
	}

	return (first[i] == second[i]);
}

bool StringContains(const char string[], char input)
{
	int i = 0;
	while (string[i] != '\0' && string[i] != input)
	{
		i++;
	}

	return (string[i] == input);
}

int StringLineCount(const char *input, int capacity)
{
	if (input == NULL || input[0] == '\0')
	{
		return 0;
	}

	int count = 1;

	for (int i = 0; i < capacity && input[i] != '\0'; i++)
	{
		if (input[i] == '\n')
		{
			count++;
		}
	}

	return count;
}

void CopyStringLines(const char *source, char *dest, int lineCount, int capacity)
{
	if (lineCount < 1 || source[0] == '\0')
	{
		return;
	}

	int i = 0; 
	while (i < capacity)
	{
		if (source[i] == '\0')
		{
			dest[i] = '\0';
			return;
		}

		if (source[i] == '\n')
		{
			lineCount--;
		}

		if (lineCount == 0)
		{
			dest[i] = '\0';
			return;
		}

		dest[i] = source[i];

		i++;
	}

	dest[capacity - 1] = '\0';
	return;
}

void CopyStringLinesFromEnd(const char *source, char *dest, int lineCount, int capacity)
{
	if (lineCount < 1 || source[0] == '\0')
	{
		return;
	}

	int count = 0;
	int i = capacity - 1; 
	while (i > 0 && count < lineCount)
	{
		if (source[i - 1] == '\n')
		{
			count++;
		}

		if (count < lineCount)
		{
			i--;
		}
	}

	int destIndex = 0;
	while(i < capacity)
	{
		if (source[i] == '\0')
		{
			dest[destIndex] = '\0';
			return;
		}

		dest[destIndex] = source[i];

		i++;
		destIndex++;
	}

	dest[capacity - 1] = '\0';
	return;
}

int CopyStringUntil(const char source[], char dest[], char stopPoint, int capacity)
{
	if (source == NULL || dest == NULL)
	{
		return 0;
	}

	int i = 0;
	while (source[i] != '\0' && source[i] != stopPoint && i < capacity - 1)
	{
		dest[i] = source[i];
		i++;
	}

	dest[i] = '\0';

	return i;
}

void SwapStrings(char *first, char *second, int capacity)
{
	char buffer[capacity];
	memcpy(buffer, second, capacity);
	memcpy(second, first, capacity);
	memcpy(first, buffer, capacity);

	return;
}


int PickRandomIntBetween(int low, int high)
{
	if (low >= high)
	{
		return 0;
	}

	int range = high - low;

	return (rand() % range) + low;
}

float PickRandomFloatBetween(float low, float high)
{
	if (low >= high)
	{
		return 0.0;
	}
	
	float range = (high - low);
	float val = (((float)rand()/(float)(RAND_MAX)) * range) + low;
	return val;
}


int stackAdd(int input, StackArray *List)
{
	if (List == NULL || List->storedElements >= STACKARRAY_LENGTH)
	{
		return -1;
	}

	List->array[List->storedElements] = input;
	List->storedElements++;

	return input;
}

int stackPop(StackArray *List)
{
	if (List == NULL || List->storedElements == 0)
	{
		return 0;
	}

	List->storedElements--;

	return List->array[List->storedElements];
}

int stackGet(StackArray *List)
{
	if (List == NULL || List->storedElements == 0)
	{
		return 0;
	}

	return List->array[List->storedElements - 1];
}
