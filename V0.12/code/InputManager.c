#include "LemonEngine.h"


InputManagerData InputManager = {0};


int GetInput(World *GameWorld, SDL_Renderer *screen)
{
	if (GameWorld == NULL)
	{
		return MISSING_DATA;
	}

	if (InputManager.lastInputTick != TickNumber())
	{
		AcknowledgeHeldButtons();
		InputManager.lastInputTick = TickNumber();
	}

	SDL_Event event;

    while (SDL_PollEvent(&event)) 
    {
    	switch (event.type)
    	{
    	case SDL_EVENT_TERMINATING:
    	case SDL_EVENT_QUIT:
    			GameWorld->GameState = CLOSE_GAME;
    		break;

	    case SDL_EVENT_KEY_DOWN:
	    case SDL_EVENT_KEY_UP:
	    	{
    			LemonKey key = getKeyboardInput(&event.key);
    			ExecuteCustomBinding(key, &DebugSettings.bindings, GameWorld);
    		} break;

    	case SDL_EVENT_MOUSE_BUTTON_DOWN:
    	case SDL_EVENT_MOUSE_BUTTON_UP:
    		{
    			LemonKey key = getMouseInput(&event.button);
    			ExecuteCustomBinding(key, &DebugSettings.bindings, GameWorld);
    		} break;

    	case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
    	case SDL_EVENT_GAMEPAD_BUTTON_UP:
    		{
    			LemonKey key = getGamepadInput(&event.gbutton, &InputManager.GamePadInput);
    			ExecuteCustomBinding(key, &DebugSettings.bindings, GameWorld);
    		} break;

    	case SDL_EVENT_MOUSE_WHEEL:
    		InputManager.MouseInput.wheelX = event.wheel.x;
    		InputManager.MouseInput.wheelY = event.wheel.y;
    		break;

    	case SDL_EVENT_GAMEPAD_ADDED:
    		{
	    		SDL_JoystickID newGamepad = event.gdevice.which;

	    		SDL_Gamepad *newJoy = SDL_OpenGamepad(newGamepad);

	    		if (newJoy != NULL)	
	    		{
	    			if (InputManager.GamePadInput.gamepad != NULL)
		    		{
		    			// to handle multiple controllers at once, deal with it here; the default behaviour is to have one controller at a time
		    			SDL_CloseGamepad(InputManager.GamePadInput.gamepad);
		    		}

	    			InputManager.GamePadInput.gamepad = newJoy;
	    			InputManager.GamePadInput.ID = newGamepad;

	    			putConsoleTS("Added gamepad with ID: %d", newGamepad);
	    		}
	    		else
	    		{
	    			putConsoleTS("Failed to open gamepad ID: %u", newGamepad);
	    		}
    		} break;

    	case SDL_EVENT_GAMEPAD_REMOVED:
    		{
	    		SDL_JoystickID which = event.gdevice.which;

	    		if (which == InputManager.GamePadInput.ID && InputManager.GamePadInput.gamepad != NULL)
	    		{
		    		SDL_CloseGamepad(InputManager.GamePadInput.gamepad);
		    		
		    		putConsoleTS("Removed gamepad with ID: %d", InputManager.GamePadInput.ID);

	    			InputManager.GamePadInput.gamepad = NULL;
	    			InputManager.GamePadInput.ID = 0;
	    		}
    		} break;

    	case SDL_EVENT_GAMEPAD_AXIS_MOTION:
    		updateGamepadAxis(&event.gaxis, &InputManager.GamePadInput);
    		break;

    	case SDL_EVENT_WINDOW_ENTER_FULLSCREEN:
    			ScreenData.Fullscreen = true;
    		break;

    	case SDL_EVENT_WINDOW_LEAVE_FULLSCREEN:
    			ScreenData.Fullscreen = false;
    		break;

    	case SDL_EVENT_TEXT_INPUT:
    			InputTyping(event.text.text, &TextSettings.userInput);
    		break;

    	default:
    		break;
    	}
	}

	updateCustomKeys();
	updateMousePos();

	UpdateConsole(ScreenData.Window, &TextSettings.userInput, GameWorld);
	UpdateTyping(ScreenData.Window, &TextSettings.userInput, GameWorld);

	MasterControls(GameWorld, ScreenData.Window);

	return LEMON_SUCCESS;
}

LemonKey getKeyboardInput(SDL_KeyboardEvent *key)
{
	if (key->repeat && !TextSettings.Typing)
	{
		return 0;
	}

	LemonKey keyCode = 0;

	switch (key->scancode)
	{
		case SDL_SCANCODE_ESCAPE:
			keyCode = LMN_ESCAPE;
			break;

		case SDL_SCANCODE_LCTRL:
			keyCode = LMN_LCONTROL;
			break;

		case SDL_SCANCODE_RCTRL:
			keyCode = LMN_RCONTROL;
			break;

		case SDL_SCANCODE_LALT:
			keyCode = LMN_ALT;
			break;

		case SDL_SCANCODE_SPACE:
			keyCode = LMN_SPACE;
			break;

		case SDL_SCANCODE_BACKSPACE:
			keyCode = LMN_BACKSPACE;
			break;

		case SDL_SCANCODE_KP_ENTER:
		case SDL_SCANCODE_RETURN:
			keyCode = LMN_ENTER;
			break;

		case SDL_SCANCODE_TAB:
			keyCode = LMN_TAB;
			break;

		case SDL_SCANCODE_DELETE:
			keyCode = LMN_DELETE;
			break;

		case SDL_SCANCODE_LSHIFT:
			keyCode = LMN_LSHIFT;
			break;

		case SDL_SCANCODE_RSHIFT:
			keyCode = LMN_RSHIFT;
			break;

		case SDL_SCANCODE_GRAVE:
			keyCode = LMN_GRAVE;
			break;

		case SDL_SCANCODE_COMMA:
			keyCode = LMN_COMMA;
			break;

		case SDL_SCANCODE_PERIOD:
			keyCode = LMN_PERIOD;
			break;

		case SDL_SCANCODE_SLASH:
			keyCode = LMN_SLASH;
			break;

		case SDL_SCANCODE_LEFT:
			keyCode = LMN_LEFTARROW;
			break;

		case SDL_SCANCODE_RIGHT:
			keyCode = LMN_RIGHTARROW;
			break;

		case SDL_SCANCODE_UP:
			keyCode = LMN_UPARROW;
			break;

		case SDL_SCANCODE_DOWN:
			keyCode = LMN_DOWNARROW;
			break;

		case SDL_SCANCODE_0:
			keyCode = '0';
			break;

		default:
			if (key->scancode >= SDL_SCANCODE_A && key->scancode <= SDL_SCANCODE_Z)
			{
				keyCode = 'A' + key->scancode - SDL_SCANCODE_A;
			}
			else if (key->scancode >= SDL_SCANCODE_1 && key->scancode <= SDL_SCANCODE_9)
			{
				keyCode = '1' + key->scancode - SDL_SCANCODE_1;
			}
			else
			{
				return INPUT_COUNT;	// return INPUT_COUNT to indicate no key pressed
			}
			break;
	}

	InputManager.Buttons[keyCode] = key->down;

	if (key->down == 1)
	{
		return keyCode;
	}
	
	return INPUT_COUNT;
}


LemonKey getMouseInput(SDL_MouseButtonEvent *event)
{
	LemonKey key = 0;
	switch(event->button)
	{	
		case SDL_BUTTON_LEFT:
			InputManager.MouseInput.LeftButton = event->down;
			key = MOUSE_LEFT;
			break;

		case SDL_BUTTON_RIGHT:
			InputManager.MouseInput.RightButton = event->down;
			key = MOUSE_RIGHT;
			break;

		case SDL_BUTTON_MIDDLE:
			InputManager.MouseInput.MiddleButton = event->down;
			key = MOUSE_MIDDLE;
			break;

		case SDL_BUTTON_X1:
			InputManager.MouseInput.SideButton1 = event->down;
			key = MOUSE_SIDE1;
			break;

		case SDL_BUTTON_X2:
			InputManager.MouseInput.SideButton2 = event->down;
			key = MOUSE_SIDE2;
			break;

		default:
		break;
	}

	if (key != 0)
	{
		InputManager.Buttons[key] = event->down;

		if (event->down == 1)
		{
			return key;
		}
	}

	return 0;
}

LemonKey getGamepadInput(SDL_GamepadButtonEvent *event, GamePadData *gamePad)
{
	LemonKey key = 0;
	switch(event->button)
	{	
		case SDL_GAMEPAD_BUTTON_SOUTH:
			gamePad->southButton = event->down;
			key = GAMEPAD_SOUTH;
			break;

		case SDL_GAMEPAD_BUTTON_NORTH:
			gamePad->northButton = event->down;
			key = GAMEPAD_NORTH;
			break;

		case SDL_GAMEPAD_BUTTON_EAST:
			gamePad->eastButton = event->down;
			key = GAMEPAD_EAST;
			break;

		case SDL_GAMEPAD_BUTTON_WEST:
			gamePad->westButton = event->down;
			key = GAMEPAD_WEST;
			break;

		case SDL_GAMEPAD_BUTTON_BACK:
			gamePad->back = event->down;
			key = GAMEPAD_BACK;
			break;

		case SDL_GAMEPAD_BUTTON_START:
			gamePad->start = event->down;
			key = GAMEPAD_START;
			break;

		case SDL_GAMEPAD_BUTTON_GUIDE:
			gamePad->guide = event->down;
			key = GAMEPAD_GUIDE;
			break;

		case SDL_GAMEPAD_BUTTON_DPAD_UP:
			gamePad->dPadUp = event->down;
			key = GAMEPAD_DPAD_UP;
			break;

		case SDL_GAMEPAD_BUTTON_DPAD_DOWN:
			gamePad->dPadDown = event->down;
			key = GAMEPAD_DPAD_DOWN;
			break;

		case SDL_GAMEPAD_BUTTON_DPAD_LEFT:
			gamePad->dPadLeft = event->down;
			key = GAMEPAD_DPAD_LEFT;
			break;

		case SDL_GAMEPAD_BUTTON_DPAD_RIGHT:
			gamePad->dPadRight = event->down;
			key = GAMEPAD_DPAD_RIGHT;
			break;

		case SDL_GAMEPAD_BUTTON_LEFT_SHOULDER:
			gamePad->leftShoulder = event->down;
			key = GAMEPAD_LEFT_SHOULDER;
			break;

		case SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER:
			gamePad->rightShoulder = event->down;
			key = GAMEPAD_RIGHT_SHOULDER;
			break;

		case SDL_GAMEPAD_BUTTON_LEFT_STICK:
			gamePad->leftStick = event->down;
			key = GAMEPAD_LEFT_STICK;
			break;

		case SDL_GAMEPAD_BUTTON_RIGHT_STICK:
			gamePad->rightStick = event->down;
			key = GAMEPAD_RIGHT_STICK;
			break;

		default:
		break;
	}


	if (key != 0)
	{
		InputManager.Buttons[key] = event->down;

		if (event->down == 1)
		{
			return key;
		}
	}

	return 0;
}


void keyPressedWhen(int key, bool keyMap)
{
	if (keyMap == false)
	{
		InputManager.Buttons[key] = BUTTON_RELEASED;
	}
	else if (InputManager.Buttons[key] == BUTTON_RELEASED)
	{
		InputManager.Buttons[key] = BUTTON_PRESSED;
	}

	return;
}

void updateCustomKeys(void)
{
	ButtonState *Buttons = InputManager.Buttons;
	MouseData Mouse = InputManager.MouseInput;
	GamePadData GamePad = InputManager.GamePadInput;

	keyPressedWhen(LMN_LEFT, Buttons['A'] || Buttons[LMN_LEFTARROW] || GamePad.dPadLeft || (GamePad.leftStickX < -0.9));
	keyPressedWhen(LMN_RIGHT, Buttons['D'] || Buttons[LMN_RIGHTARROW] || GamePad.dPadRight || (GamePad.leftStickX > 0.9));
	keyPressedWhen(LMN_UP, Buttons['W'] || Buttons[LMN_UPARROW] || GamePad.dPadUp || (GamePad.leftStickY > 0.9));
	keyPressedWhen(LMN_DOWN, Buttons['S'] || Buttons[LMN_DOWNARROW] || GamePad.dPadDown || (GamePad.leftStickY < -0.9));

	keyPressedWhen(LMN_JUMP, Buttons[LMN_SPACE] || GamePad.southButton);
	keyPressedWhen(LMN_INTERACT, Buttons['Z'] || Buttons['E'] || GamePad.westButton);
	keyPressedWhen(LMN_INTERACT2, Buttons['X'] || Buttons['F'] || GamePad.eastButton);
	keyPressedWhen(LMN_INTERACT3, Buttons['C'] || Mouse.RightButton || GamePad.northButton);

	keyPressedWhen(LMN_TEXT_SKIP, Buttons[LMN_INTERACT2] || Mouse.RightButton || Buttons[LMN_LSHIFT]);
	keyPressedWhen(LMN_TEXT_CONFIRM, Buttons[LMN_INTERACT] || Mouse.LeftButton || Buttons[LMN_ENTER]);
	keyPressedWhen(LMN_MENU_CONFIRM, Buttons[LMN_INTERACT] || Buttons[LMN_JUMP] || Buttons[LMN_ENTER]);
	keyPressedWhen(LMN_MENU_BACK, Buttons[LMN_INTERACT2]);

	keyPressedWhen(LMN_MENU_OPEN, Buttons[LMN_ESCAPE] || GamePad.start);

	keyPressedWhen(LMN_CONSOLE_OPEN, Buttons[LMN_GRAVE] || GamePad.back);

	keyPressedWhen(LMN_TYPING_END, Buttons[LMN_ENTER] || GamePad.northButton);

	return;
}

bool ButtonPressed(LemonKey key)
{
	if (key >= INPUT_COUNT || InputManager.InputLevel != 0)
	{
		return false;
	}

	return (InputManager.Buttons[key] == BUTTON_PRESSED);
}

bool KeyPressed(LemonKey key)
{
	return ButtonPressed(key);
}

bool ButtonHeld(LemonKey key)
{
	if (key >= INPUT_COUNT || InputManager.InputLevel != 0)
	{
		return false;
	}

	return (InputManager.Buttons[key] != BUTTON_RELEASED);
}

bool KeyHeld(LemonKey key)
{
	return ButtonHeld(key);
}

ButtonState CheckButton(LemonKey key)
{
	if (key >= INPUT_COUNT || InputManager.InputLevel != 0)
	{
		return false;
	}

	return InputManager.Buttons[key];
}

void DisableInput(int level)
{
	if (level < InputManager.InputLevel || level < 1 || level > MAX_INPUT_LEVEL)
	{
		return;
	}

	InputManager.InputFocuses[level - 1]++;

	int inputLevel = 0;
	for (int i = MAX_INPUT_LEVEL - 1; i >= 0 && inputLevel == 0; i--)
	{
		if (InputManager.InputFocuses[i] != 0)
		{
			inputLevel = i + 1;
		}
	}
	
	InputManager.InputLevel = inputLevel;

	return;
}

void EnableInput(int level)
{
	if (level < InputManager.InputLevel || level < 1 || level > MAX_INPUT_LEVEL)
	{
		return;
	}

	InputManager.InputFocuses[level - 1]++;
	InputManager.InputLevel = 0;

	return;
}

void RestoreInputLevel(int level)
{
	if (level < InputManager.InputLevel || level < 1 || level > MAX_INPUT_LEVEL || InputManager.InputFocuses[level - 1] <= 0)
	{
		return;
	}

	InputManager.InputFocuses[level - 1]--;

	int inputLevel = 0;
	for (int i = MAX_INPUT_LEVEL - 1; i >= 0 && inputLevel == 0; i--)
	{
		if (InputManager.InputFocuses[i] != 0)
		{
			inputLevel = i + 1;
		}
	}

	InputManager.InputLevel = inputLevel;	

	return;
}

void ClearInput(void)
{
	InputManager.InputLevel = 0;
	for (int i = 0; i < INPUT_COUNT; i++)
	{
		InputManager.Buttons[i] = BUTTON_RELEASED;	
	}

	float xPos = InputManager.MouseInput.xPos;
	float yPos = InputManager.MouseInput.yPos;
	memset(&InputManager.MouseInput, 0, sizeof(MouseData));
	InputManager.MouseInput.xPos = xPos;
	InputManager.MouseInput.yPos = yPos;

	memset(&InputManager.GamePadInput, 0, sizeof(GamePadData));

	return;
}

void AcknowledgeHeldButtons(void)
{
	for (int i = 0; i < INPUT_COUNT; i++)
	{
		if (InputManager.Buttons[i] == BUTTON_PRESSED)
		{
			InputManager.Buttons[i] = BUTTON_HELD;
		}
	}

	// Mouse buttons will be 1 when they are first clicked, then set to 2 automatically here 
	// (MouseInput.LeftButton != 0 => Mouse held down)  (MouseInput.LeftButton == 1 => Mouse just clicked)
	AcknowledgeMouse();
	AcknowledgeGamePad();

	return;
}

void AcknowledgeMouse(void)
{
	AcknowledgeButton(MOUSE_LEFT);
	AcknowledgeButton(MOUSE_RIGHT);
	AcknowledgeButton(MOUSE_MIDDLE);
	AcknowledgeButton(MOUSE_SIDE1);
	AcknowledgeButton(MOUSE_SIDE2);
	
	InputManager.MouseInput.wheelX = 0.0;
	InputManager.MouseInput.wheelY = 0.0;

	return;
}

void AcknowledgeGamePad(void)
{
	if (InputManager.GamePadInput.gamepad == NULL)
	{
		return;
	}

	AcknowledgeButton(GAMEPAD_WEST);
	AcknowledgeButton(GAMEPAD_EAST);
	AcknowledgeButton(GAMEPAD_NORTH);
	AcknowledgeButton(GAMEPAD_SOUTH);
	AcknowledgeButton(GAMEPAD_DPAD_LEFT);
	AcknowledgeButton(GAMEPAD_DPAD_RIGHT);
	AcknowledgeButton(GAMEPAD_DPAD_UP);
	AcknowledgeButton(GAMEPAD_DPAD_DOWN);
	AcknowledgeButton(GAMEPAD_START);
	AcknowledgeButton(GAMEPAD_BACK);
	AcknowledgeButton(GAMEPAD_GUIDE);
	AcknowledgeButton(GAMEPAD_LEFT_SHOULDER);
	AcknowledgeButton(GAMEPAD_RIGHT_SHOULDER);
	AcknowledgeButton(GAMEPAD_LEFT_STICK);
	AcknowledgeButton(GAMEPAD_RIGHT_STICK);

	return;
}

void AcknowledgeButton(LemonKey Key)
{
	if (Key >= INPUT_COUNT || Key < 0)
	{
		return;
	}

	if (InputManager.Buttons[Key] != BUTTON_PRESSED)
	{
		return;
	}
	
	InputManager.Buttons[Key] = BUTTON_HELD;

	switch (Key)
	{
		case MOUSE_LEFT:
			InputManager.MouseInput.LeftButton = BUTTON_HELD;
			break;

		case MOUSE_RIGHT:
			InputManager.MouseInput.RightButton = BUTTON_HELD;
			break;

		case MOUSE_MIDDLE:
			InputManager.MouseInput.MiddleButton = BUTTON_HELD;
			break; 

		case MOUSE_SIDE1:
			InputManager.MouseInput.SideButton1 = BUTTON_HELD;
			break;

		case MOUSE_SIDE2:
			InputManager.MouseInput.SideButton2 = BUTTON_HELD;
			break;

		case GAMEPAD_WEST:
			InputManager.GamePadInput.westButton = BUTTON_HELD;
			break;

		case GAMEPAD_EAST:
			InputManager.GamePadInput.eastButton = BUTTON_HELD;
			break;

		case GAMEPAD_NORTH:
			InputManager.GamePadInput.northButton = BUTTON_HELD;
			break;

		case GAMEPAD_SOUTH:
			InputManager.GamePadInput.southButton = BUTTON_HELD;
			break;

		case GAMEPAD_DPAD_UP:
			InputManager.GamePadInput.dPadUp = BUTTON_HELD;
			break;

		case GAMEPAD_DPAD_DOWN:
			InputManager.GamePadInput.dPadDown = BUTTON_HELD;
			break;

		case GAMEPAD_DPAD_LEFT:
			InputManager.GamePadInput.dPadLeft = BUTTON_HELD;
			break;

		case GAMEPAD_DPAD_RIGHT:
			InputManager.GamePadInput.dPadRight = BUTTON_HELD;
			break;

		case GAMEPAD_START:
			InputManager.GamePadInput.start = BUTTON_HELD;
			break;

		case GAMEPAD_GUIDE:
			InputManager.GamePadInput.guide = BUTTON_HELD;
			break;

		case GAMEPAD_BACK:
			InputManager.GamePadInput.back = BUTTON_HELD;
			break;

		case GAMEPAD_LEFT_SHOULDER:
			InputManager.GamePadInput.leftShoulder = BUTTON_HELD;
			break;

		case GAMEPAD_RIGHT_SHOULDER:
			InputManager.GamePadInput.rightShoulder = BUTTON_HELD;
			break;

		case GAMEPAD_LEFT_STICK:
			InputManager.GamePadInput.leftStick = BUTTON_HELD;
			break;

		case GAMEPAD_RIGHT_STICK:
			InputManager.GamePadInput.rightStick = BUTTON_HELD;
			break;

		default:
			break;
	}

	return;
}

void updateMousePos()
{
	InputManager.MouseInput.prevXPos = InputManager.MouseInput.xPos;
	InputManager.MouseInput.prevYPos = InputManager.MouseInput.yPos;
	float newX = 0.0;
	float newY = 0.0;

	SDL_GetMouseState(&newX, &newY);

	InputManager.MouseInput.xPos = (newX - (ScreenData.screenWidth >> 1));

	InputManager.MouseInput.yPos = ((ScreenData.screenHeight >> 1) - newY);

	return;
}

// Get mouse position corrected for camera position and zoom (HUD layer is immune to this already, so this is only for other layers)
float getMouseXCam(Camera inputCamera)
{
	return (InputManager.MouseInput.xPos * ((float)inputCamera.width / (float)ScreenData.screenWidth)) + inputCamera.CameraX;
}

float getMouseYCam(Camera inputCamera)
{
	return (InputManager.MouseInput.yPos * ((float)inputCamera.height / (float)ScreenData.screenHeight)) + inputCamera.CameraY;
}

float getMouseX()
{
	return InputManager.MouseInput.xPos * ((float)ScreenData.HUDWidth / (float)ScreenData.screenWidth);
}

float getMouseY()
{
	return InputManager.MouseInput.yPos * ((float)ScreenData.HUDHeight / (float)ScreenData.screenHeight);
}

float getMouseXMotion()
{
	return (InputManager.MouseInput.xPos - InputManager.MouseInput.prevXPos) * ((float)ScreenData.HUDWidth / (float)ScreenData.screenWidth);
}

float getMouseYMotion()
{
	return (InputManager.MouseInput.yPos - InputManager.MouseInput.prevYPos) * ((float)ScreenData.HUDHeight / (float)ScreenData.screenHeight);
}

float getMouseWheelX(void)
{
	return InputManager.MouseInput.wheelX;
}

float getMouseWheelY(void)
{
	return InputManager.MouseInput.wheelY;
}

float getGamePadLeftStickX(void)
{
	return InputManager.GamePadInput.leftStickX;
}

float getGamePadLeftStickY(void)
{
	return InputManager.GamePadInput.leftStickY;
}

float getGamePadRightStickX(void)
{
	return InputManager.GamePadInput.rightStickX;
}

float getGamePadRightStickY(void)
{
	return InputManager.GamePadInput.rightStickY;
}

float getGamePadRightTrigger(void)
{
	return InputManager.GamePadInput.rightTrigger;
}

float getGamePadLeftTrigger(void)
{
	return InputManager.GamePadInput.leftTrigger;
}

void updateGamepadAxis(SDL_GamepadAxisEvent *event, GamePadData *gamePad)
{
	float value;

	if (abs(event->value) > 8000)	// SDL3 notes that gamepads consider < 8000 to be the deadzone
	{
		value = fClamp(((float)event->value) / 32767.0, -1.0, 1.0);
	}
	else
	{
		value = 0.0;
	}

	switch(event->axis)
	{
	case SDL_GAMEPAD_AXIS_LEFTX:
		gamePad->leftStickX = value;
		break;

	case SDL_GAMEPAD_AXIS_RIGHTX:
		gamePad->rightStickX = value;
		break;

	case SDL_GAMEPAD_AXIS_LEFTY:
		gamePad->leftStickY = -value;
		break;

	case SDL_GAMEPAD_AXIS_RIGHTY:
		gamePad->rightStickY = -value;
		break;

	case SDL_GAMEPAD_AXIS_LEFT_TRIGGER:
		gamePad->leftTrigger = value;
		break;

	case SDL_GAMEPAD_AXIS_RIGHT_TRIGGER:
		gamePad->rightTrigger = value;
		break;

	default:
		break;
	}

	return;
}


void MasterControls(World *GameWorld, SDL_Window *window)
{
	if (GameWorld == NULL)
	{
		return;
	}

	EnableInput(1);
	if (ButtonPressed(LMN_MENU_OPEN))
	{
		AcknowledgeButton(LMN_MENU_OPEN);

		if (GameWorld->GamePaused == 0)
		{
			PauseGame(GameWorld);
		}
		else if (GameWorld->GamePaused == 1)
		{
			ResumeGame(GameWorld);
		}
	}
	RestoreInputLevel(1);

	if (!DEBUG_MODE || TextSettings.Typing)
	{
		return;
	}

	if (InputManager.Buttons[LMN_RSHIFT] == BUTTON_PRESSED && DebugSettings.PauseEngine == ENGINE_PAUSED)
	{
		AcknowledgeButton(LMN_RSHIFT);
		GameWorld->MainCamera.CameraMode = FREE_ROAM;
		DebugSettings.PauseEngine = ENGINE_SINGLE_TICK;
		GameTick(GameWorld);
		GameFrame(GameWorld);
		DebugSettings.PauseEngine = ENGINE_PAUSED;	
		GameWorld->MainCamera.CameraMode = FOLLOW_PLAYER;
		return;	
	}
	
	if (InputManager.Buttons[LMN_LSHIFT] == BUTTON_RELEASED)
	{
		return;
	}

	EnableInput(10);


	if (ButtonPressed('1'))
	{
		AcknowledgeButton('1');
		DebugSettings.DebugTextDisplayMode = (DebugSettings.DebugTextDisplayMode + 1) % DEBUG_TEXT_MODE_COUNT;
		RemoveObjectDebugTexts();
		putConsole("\nToggling draw Debug Text: %d", DebugSettings.DebugTextDisplayMode);
	}

	if (ButtonPressed('2'))
	{
		AcknowledgeButton('2');
    	DebugSettings.PauseEngine = (DebugSettings.PauseEngine + 1) % 2;
		putConsole("\nToggling Pause: %d", DebugSettings.PauseEngine);
    }

	if (DebugSettings.DebugTextDisplayMode)
	{
		if (ButtonPressed(LMN_COMMA))
		{
			AcknowledgeButton(LMN_COMMA);
			DebugSettings.DebugTextInfoPreset = modulo(DebugSettings.DebugTextInfoPreset - 1, 15);
		}
		
		if (ButtonPressed(LMN_PERIOD))
		{
			AcknowledgeButton(LMN_PERIOD);
			DebugSettings.DebugTextInfoPreset = (DebugSettings.DebugTextInfoPreset + 1) % 15;
		}

		if (ButtonPressed('4'))
		{
			AcknowledgeButton('4');
			DebugSettings.CameraInfo = (DebugSettings.CameraInfo + 1) % 4;
		}

		if (ButtonPressed('5'))
		{
			AcknowledgeButton('5');
			DebugSettings.DebugOverlay = (DebugSettings.DebugOverlay + 1) % 2;
		}

		if (ButtonPressed('7'))
		{
			AcknowledgeButton('7');
			DebugSettings.SoundInfo = (DebugSettings.SoundInfo + 1) % (CHANNEL_COUNT + 1);
		}
	}

	if (DebugSettings.PauseEngine == ENGINE_PAUSED || GameWorld->Player.PlayerRef.obj == NULL)
	{
		float speed = 512.0 * DeltaTime();
		if (ButtonHeld(LMN_LEFT))
		{
			GameWorld->MainCamera.CameraX -= speed;
		}

		if (ButtonHeld(LMN_RIGHT))
		{
			GameWorld->MainCamera.CameraX += speed;
		}

		if (ButtonHeld(LMN_UP))
		{
			GameWorld->MainCamera.CameraY += speed;
		}

		if (ButtonHeld(LMN_DOWN))
		{
			GameWorld->MainCamera.CameraY -= speed;
		}
	}

	if (ButtonPressed(LMN_UPARROW) && RenderSettings.drawHitboxes == 1)
	{ 
		AcknowledgeButton(LMN_UPARROW);
		RenderSettings.HitboxThickness++;
	}

	if (ButtonPressed(LMN_DOWNARROW) && RenderSettings.drawHitboxes == 1)
	{
		AcknowledgeButton(LMN_DOWNARROW);
		RenderSettings.HitboxThickness--;
	}

	if (ButtonPressed('R'))
	{
		AcknowledgeButton('R');
		setCameraPos(&GameWorld->MainCamera, 0.0, 0.0);
	}

	if (ButtonPressed('I'))
	{
		AcknowledgeButton('I');
		if (GameWorld->PhysicsType == PLATFORMER)
		{
			GameWorld->PhysicsType = TOP_DOWN;
		}
		else
		{
			GameWorld->PhysicsType = PLATFORMER;
		}
	}

	if (ButtonPressed('O'))
	{
		AcknowledgeButton('O');
		AddObject(GameWorld, UI_ELEMENT, 0, 0, LEVEL_FADE, 0, 0);
	}

	RestoreInputLevel(10);

    return;
}


