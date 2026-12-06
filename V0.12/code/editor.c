#include "LemonEditor.h"


SDL_Window *editorWindow = NULL;
SDL_Renderer *editorScreen = NULL;
bool fullscreen = false;
int windowWidth = 0;
int windowHeight = 0;

bool closeEditor = false;
bool showEngine = true;
bool playEngine = false;
EngineWindow engineView = {0};

 
int main(void)
{
	World *GameWorld = StartUpLemonInstance();
	if (GameWorld == NULL)
	{
		return LEMON_ERROR;
	}

	while (closeEditor == false)
	{
		getEditorExternalInput(GameWorld);

		if (GameWorld->GameState == CLOSE_GAME)
		{
			GameWorld->GameState = EMPTY_GAME;
			ClearLevelData(GameWorld);
			StartGame(GameWorld);
		}

		UpdateEngineView(GameWorld);

		RenderEditor(GameWorld);
	}

	CloseGame(GameWorld, &ScreenData);

	return 0;
}


World* StartUpLemonInstance(void)
{
	if (access("LemonEngine.dll", F_OK | R_OK) == -1)
	{
		return NULL;
	}

	if (StartUpLemonEngine() == LEMON_ERROR)
	{
		return NULL;
	}

	editorWindow = ScreenData.Window;
	editorScreen = ScreenData.Renderer;
	SDL_SetWindowResizable(editorWindow, true);

	// engine view
	engineView.width = 600;
	engineView.height = 450;
	engineView.xPos = 0;
	engineView.yPos = 0;
	engineView.focus = false;
	engineView.gameTick = 0;
	engineView.delta = 0;
    engineView.lastTime = SDL_GetTicksNS();
   	engineView.currentTime = engineView.lastTime;

	engineView.render = SDL_CreateTexture(editorScreen, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_TARGET, engineView.width, engineView.height);
	if (engineView.render == NULL)
	{
		CloseGame(NULL, &ScreenData);

		return NULL;
	}

	ScreenData.screenWidth = engineView.width;
  	ScreenData.screenHeight = engineView.height;
  	RenderSettings.timeSlice = 1.0;

	World *GameWorld = InitialiseWorld();

	if (GameWorld == NULL)
    {
    	return NULL;
    }

	StartGame(GameWorld);

	return GameWorld;
}

void RenderEditor(World *GameWorld)
{
	SDL_RenderClear(editorScreen);
	
	SDL_GetWindowSize(editorWindow, &windowWidth, &windowHeight);

	SDL_FRect renderBox;
	renderBox.w = engineView.width;
	renderBox.h = engineView.height;
	renderBox.x = (windowWidth >> 1) + engineView.xPos;
	renderBox.y = (windowHeight >> 1) - engineView.yPos - renderBox.h;

	if (showEngine)
	{
		SDL_SetRenderTarget(editorScreen, engineView.render);
		Render(GameWorld, &ScreenData);
		SDL_SetRenderTarget(editorScreen, NULL);

		SDL_RenderTexture(editorScreen, engineView.render, NULL, &renderBox);
	}

	
	SDL_RenderPresent(editorScreen);

	return;
}

void UpdateEngineView(World *GameWorld)
{
	if (MouseInput.LeftButton == BUTTON_PRESSED)
	{
		bool xOverlap = MouseInput.xPos > engineView.xPos && MouseInput.xPos < engineView.xPos + engineView.width;
		bool yOverlap = MouseInput.yPos > engineView.yPos && MouseInput.yPos < engineView.yPos + engineView.height;
		
		if (xOverlap && yOverlap)
		{
			engineView.focus = true;
		}
		else
		{
			engineView.focus = false;
		}
	}

	if (!engineView.focus)
	{
		if (ButtonPressed(LMN_GRAVE))
		{
			showEngine = !showEngine;
		}

		return;
	}

	if (ButtonPressed(LMN_GRAVE))
	{
		playEngine = !playEngine;
		engineView.lastTime = engineView.currentTime;
	}

	if (playEngine)
	{
		// Timing
		engineView.currentTime = SDL_GetTicksNS();
	    engineView.delta = (engineView.currentTime - engineView.lastTime);
	   	engineView.lastTime = engineView.currentTime;
	    deltaTime = (float)engineView.delta/(float)NS_PER_SECOND;
	    
	    engineView.gameTick += engineView.delta;
	    ScreenData.FrameTimer += engineView.delta;

	    // World updates
	    while (engineView.gameTick >= EngineSettings.TickDelta)
	    {
	    	engineView.gameTick -= EngineSettings.TickDelta;
			GameTick(GameWorld);
	    }

	    GameFrame(GameWorld);
	}
	else
	{
		EngineViewMovement(GameWorld);
	}
}

void EngineViewMovement(World *GameWorld)
{
	if (ButtonHeld(LMN_LSHIFT))
	{
		if (ButtonHeld(LMN_LEFT))
		{
			engineView.xPos -= 8.0;
		}

		if (ButtonHeld(LMN_RIGHT))
		{
			engineView.xPos += 8.0;
		}

		if (ButtonHeld(LMN_UP))
		{
			engineView.yPos += 8.0;
		}

		if (ButtonHeld(LMN_DOWN))
		{
			engineView.yPos -= 8.0;
		}
	}
	else
	{
		if (ButtonHeld(LMN_LEFT))
		{
			GameWorld->MainCamera.CameraX -= 8.0;
		}

		if (ButtonHeld(LMN_RIGHT))
		{
			GameWorld->MainCamera.CameraX += 8.0;
		}

		if (ButtonHeld(LMN_UP))
		{
			GameWorld->MainCamera.CameraY += 8.0;
		}

		if (ButtonHeld(LMN_DOWN))
		{
			GameWorld->MainCamera.CameraY -= 8.0;
		}
	}

	return;
}


int getEditorExternalInput(World *GameWorld)
{
	AcknowledgeHeldButtons();

	SDL_Event event;

    while (SDL_PollEvent(&event)) 
    {
    	switch (event.type)
    	{
    	case SDL_EVENT_TERMINATING:
    	case SDL_EVENT_QUIT:
    			closeEditor = true;
    		break;

	    case SDL_EVENT_KEY_DOWN:
	    case SDL_EVENT_KEY_UP:
    			getKeyboardInput(&event.key);
    		break;

    	case SDL_EVENT_MOUSE_BUTTON_DOWN:
    	case SDL_EVENT_MOUSE_BUTTON_UP:
    			getMouseInput(&event.button);
    		break;

    	case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
    	case SDL_EVENT_GAMEPAD_BUTTON_UP:
    			getGamepadInput(&event.gbutton);
    		break;

    	case SDL_EVENT_MOUSE_WHEEL:
    		MouseInput.wheelX = event.wheel.x;
    		if (MouseInput.wheelX > 0.00000)
    		{
    			MouseInput.wheelXDir = 1;
    		}
    		else if (MouseInput.wheelX < 0.00000)
    		{
    			MouseInput.wheelXDir = -1;
    		}

    		MouseInput.wheelY = event.wheel.y;
    		if (MouseInput.wheelY > 0.00000)
    		{
    			MouseInput.wheelYDir = 1;
    		}
    		else if (MouseInput.wheelY < 0.00000)
    		{
    			MouseInput.wheelYDir = -1;
    		}
    		break;

    	case SDL_EVENT_GAMEPAD_ADDED:
    		SDL_JoystickID new = event.gdevice.which;

    		SDL_Gamepad *newJoy = SDL_OpenGamepad(new);

    		if (newJoy != NULL)
    		{
    			if (GamePadInput.gamepad != NULL)
	    		{
	    			SDL_CloseGamepad(GamePadInput.gamepad);
	    		}

    			GamePadInput.gamepad = newJoy;
    			GamePadInput.ID = new;

    			putConsoleTS("Added gamepad with ID: %d", new);
    		}
    		else
    		{
    			putConsoleTS("Failed to open gamepad ID: %u", new);
    		}
    		break;

    	case SDL_EVENT_GAMEPAD_REMOVED:
    		SDL_JoystickID which = event.gdevice.which;

    		if (which == GamePadInput.ID && GamePadInput.gamepad != NULL)
    		{
	    		SDL_CloseGamepad(GamePadInput.gamepad);
	    		
	    		putConsoleTS("Removed gamepad with ID: %d", GamePadInput.ID);

    			GamePadInput.gamepad = NULL;
    			GamePadInput.ID = 0;
    		}
    		break;

    	case SDL_EVENT_GAMEPAD_AXIS_MOTION:
    		updateGamepadAxis(&event.gaxis);
    		break;

    	case SDL_EVENT_WINDOW_ENTER_FULLSCREEN:
    			fullscreen = true;
    		break;

    	case SDL_EVENT_WINDOW_LEAVE_FULLSCREEN:
    			fullscreen = false;
    		break;

    	case SDL_EVENT_TEXT_INPUT:
    			InputTyping(event.text.text, &TextSettings.userInput);
    		break;

    	default:
    		break;
    	}
	}

	updateCustomKeys();

	SDL_GetMouseState(&MouseInput.xPos, &MouseInput.yPos);

	MouseInput.xPos -= (windowWidth >> 1);
	MouseInput.yPos = ((windowHeight >> 1) - MouseInput.yPos);

	return LEMON_SUCCESS;
}