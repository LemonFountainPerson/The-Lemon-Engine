EXPORT int GetInput(World *GameWorld, SDL_Renderer *screen);


EXPORT LemonKey getKeyboardInput(SDL_KeyboardEvent *key);

EXPORT LemonKey getMouseInput(SDL_MouseButtonEvent *event);

EXPORT LemonKey getGamepadInput(SDL_GamepadButtonEvent *event, GamePadData *gamePad);

EXPORT void updateCustomKeys(void);

EXPORT bool ButtonPressed(LemonKey key);

EXPORT bool KeyPressed(LemonKey key);

EXPORT bool ButtonHeld(LemonKey key);

EXPORT bool KeyHeld(LemonKey key);

EXPORT ButtonState CheckButton(LemonKey key);

void DisableInput(int level);

void EnableInput(int level);

void RestoreInputLevel(int level);

EXPORT void ClearInput(void);

EXPORT void updateMousePos();

EXPORT float getMouseXCam(Camera inputCamera);

EXPORT float getMouseYCam(Camera inputCamera);

EXPORT float getMouseX(void);

EXPORT float getMouseY(void);

EXPORT float getMouseXMotion(void);

EXPORT float getMouseYMotion(void);

EXPORT float getMouseWheelX(void);

EXPORT float getMouseWheelY(void);

EXPORT float getGamePadLeftStickX(void);

EXPORT float getGamePadLeftStickY(void);

EXPORT float getGamePadRightStickX(void);

EXPORT float getGamePadRightStickY(void);

EXPORT float getGamePadRightTrigger(void);

EXPORT float getGamePadLeftTrigger(void);

EXPORT void updateGamepadAxis(SDL_GamepadAxisEvent *event, GamePadData *gamePad);


EXPORT void AcknowledgeHeldButtons(void);

EXPORT void AcknowledgeMouse(void);

EXPORT void AcknowledgeGamePad(void);

EXPORT void AcknowledgeButton(LemonKey Key);


EXPORT int setTickRate(int desiredTickRate);


EXPORT void MasterControls(World *GameWorld, SDL_Window *window);

