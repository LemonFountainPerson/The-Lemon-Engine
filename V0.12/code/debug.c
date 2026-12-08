#include "LemonEngine.h"


// Controls what colour is printed for each solid type
const Uint32 colourMap[8] = {	0x00FF00FF, 0x00FF1010, 0x00FF1010, 0x00FFAA00, 
							 	0x00F8F800, 0x000010FF, 0x00AAFF10, 0x0000DDDD};


void drawHitboxes(Camera inputCamera, World *GameWorld, SDL_Renderer *Screen)
{
	if (Screen == NULL || RenderSettings.drawHitboxes == false)
	{
		return;
	}


	Object *currentObject = GameWorld->ObjectList.firstObject;

	Camera hudCamera = {0};
	SetCameraToHUD(&hudCamera);

	while(currentObject != NULL)
	{
		if (getDisplayLayer(currentObject) == HUD)
		{
			SDL_SetRenderScale(Screen, 1.0, 1.0);
			SDL_SetRenderLogicalPresentation(Screen, hudCamera.width, hudCamera.height, SDL_LOGICAL_PRESENTATION_STRETCH);

			renderHitbox(hudCamera, getBox(currentObject), Screen);

			SDL_SetRenderScale(Screen, inputCamera.zoomX, inputCamera.zoomY);
			SDL_SetRenderLogicalPresentation(Screen, inputCamera.width, inputCamera.height, SDL_LOGICAL_PRESENTATION_STRETCH);
		}
		else
		{
			renderHitbox(inputCamera, getBox(currentObject), Screen);
		}
		
		currentObject = currentObject->nextObject;
	}


	drawPlayerHitboxes(inputCamera, GameWorld, Screen);

	return;
}

void drawPlayerHitboxes(Camera inputCamera, World *gameWorld, SDL_Renderer *Screen)
{
	if (gameWorld == NULL || Screen == NULL)
	{
		return;
	}

	PlayerData *player = &gameWorld->Player;

	renderHitbox(inputCamera, &player->InteractBox, Screen);

	return;
}

void drawHitboxCircle(SDL_Renderer *Screen, float xCoord, float yCoord, int radius)
{
	int offsetx = 0;
	int offsety = radius;
	int status = 0;

	int d = radius - 1;

    while (offsety >= offsetx) 
    {
        status += SDL_RenderPoint(Screen, xCoord + offsetx, yCoord + offsety);
        status += SDL_RenderPoint(Screen, xCoord + offsety, yCoord + offsetx);
        status += SDL_RenderPoint(Screen, xCoord - offsetx, yCoord + offsety);
        status += SDL_RenderPoint(Screen, xCoord - offsety, yCoord + offsetx);
        status += SDL_RenderPoint(Screen, xCoord + offsetx, yCoord - offsety);
        status += SDL_RenderPoint(Screen, xCoord + offsety, yCoord - offsetx);
        status += SDL_RenderPoint(Screen, xCoord - offsetx, yCoord - offsety);
        status += SDL_RenderPoint(Screen, xCoord - offsety, yCoord - offsetx);

        if (status < 0) 
        {
            status = -1;
            break;
        }

        if (d >= (2 * offsetx))
        {
            d -= (2 * offsetx) + 1;
            offsetx += 1;
        }
        else if (d < 2 * (radius - offsety)) 
        {
            d += 2 * offsety - 1;
            offsety -= 1;
        }
        else 
        {
            d += 2 * (offsety - offsetx - 1);
            offsety -= 1;
            offsetx += 1;
        }
    }

    return;
}

int renderHitbox(Camera inputCamera, PhysicsBox *inputBox, SDL_Renderer *Screen)
{
	if (inputBox == NULL)
	{
		return MISSING_DATA;
	}

	uint32_t colour = colourMap[inputBox->solid % 8];

	SDL_SetRenderDrawColor(Screen, (colour & 0x00FF0000) >> 16, (colour & 0x0000FF00) >> 8, (colour & 0x000000FF), 0xFF);
	

	float xCoord = (inputCamera.width >> 1) + inputBox->xPos - inputCamera.CameraX;
	float yCoord = inputCamera.CameraY + (inputCamera.height >> 1) - inputBox->yPos - inputBox->ySize;

	if (inputBox->shape == CIRCLE)
	{
		int radius = inputBox->ySize / 2;
		xCoord += (inputBox->xSize / 2);
		yCoord += radius;
		
		for (int i = 0; i < RenderSettings.HitboxThickness && i < 50; i++)
		{
			drawHitboxCircle(Screen, xCoord, yCoord, radius);
			radius -= 1;
		}
	
		return LEMON_SUCCESS;
	}

	SDL_FRect Hitbox;
	Hitbox.x = xCoord;
	Hitbox.y = yCoord;
	Hitbox.h = (float)inputBox->ySize;

	if (RenderSettings.HitboxThickness > 50)
	{
		Hitbox.w = (float)inputBox->xSize;
		SDL_RenderFillRect(Screen, &Hitbox);
		return EXECUTION_UNNECESSARY;
	}

	Hitbox.w = (float)clamp(RenderSettings.HitboxThickness, 0, inputBox->xSize);

	SDL_RenderFillRect(Screen, &Hitbox);

	Hitbox.x += (float)(inputBox->xSize - clamp(RenderSettings.HitboxThickness, 0, inputBox->xSize));
	SDL_RenderFillRect(Screen, &Hitbox);

	Hitbox.x = xCoord;
	Hitbox.w = (float)inputBox->xSize;
	Hitbox.h = (float)clamp(RenderSettings.HitboxThickness, 0, inputBox->ySize);
	SDL_RenderFillRect(Screen, &Hitbox);

	Hitbox.y += (float)(inputBox->ySize - clamp(RenderSettings.HitboxThickness, 0, inputBox->ySize));
	SDL_RenderFillRect(Screen, &Hitbox);

	if (inputBox->shape == FLAT_SLOPE)
	{
		float xCoord2 = xCoord + (float)inputBox->xSize;
		float yCoord2 = yCoord + (float)inputBox->ySize;

		if (inputBox->xFlip == -1)
		{
			float temp = xCoord;
			xCoord = xCoord2;
			xCoord2 = temp;
		}

		if (inputBox->yFlip == -1)
		{
			float temp = yCoord;
			yCoord = yCoord2;
			yCoord2 = temp;
		}

		SDL_RenderLine(Screen, xCoord, yCoord2, xCoord2, yCoord);
		SDL_RenderLine(Screen, xCoord, yCoord2 - 2.0, xCoord2 - 2.0, yCoord);
		SDL_RenderLine(Screen, xCoord, yCoord2 - 1.0, xCoord2 - 1.0, yCoord);
		SDL_RenderLine(Screen, xCoord + 2.0, yCoord2, xCoord2, yCoord + 2.0);
		SDL_RenderLine(Screen, xCoord + 1.0, yCoord2, xCoord2, yCoord + 1.0);
	}

	return LEMON_SUCCESS;
}


// Debug text functions
void DisplayDebugInfo(Camera renderCamera, World *GameWorld, SDL_Renderer *Screen)
{
	if (GameWorld == NULL || DebugSettings.DebugTextDisplayMode == DEBUG_TEXT_DISABLED)
	{
		return;
	}

	char text[DEBUG_TEXT_MAX_LENGTH] = {0};

	if (DebugSettings.DebugOverlay != 0)
	{
		if (DebugSettings.PauseEngine == 1)
		{
			LemonStrncpy(text, "Engine Pause Status: Paused", DEBUG_TEXT_MAX_LENGTH);
		}
		else
		{
			LemonStrncpy(text, "Engine Pause Status: Unpaused", DEBUG_TEXT_MAX_LENGTH);
		}

		snprintf(text + strlen(text), DEBUG_TEXT_MAX_LENGTH - strlen(text), "\nObject Count: %d\n level: %d\nGame Pause: %d    Game State: %d\nCutscene: '%s'    Events Pending: %d\nMouse x: %f  Mouse y: %f", 
			GameWorld->ObjectList.objectCount, GameWorld->level, GameWorld->GamePaused, GameWorld->GameState, 
			GameWorld->SceneManager.CurrentCutscene, GameWorld->GameEvents.eventsPending, 
			getMouseXCam(GameWorld->MainCamera), getMouseYCam(GameWorld->MainCamera));

		Sprite *bgSprite = GameWorld->WorldBackground.BackgroundSpriteBuffer;
		if (bgSprite != NULL)
		{
			snprintf(text + strlen(text), DEBUG_TEXT_MAX_LENGTH - strlen(text), "\nBackground sprite Name: %s \nBackground Sprite ID: %d", bgSprite->name, bgSprite->spriteID);
		}

		addDebugText(text, 16 - ScreenData.HUDWidth / 2, ScreenData.HUDHeight / 2 - 60, 0, DTFORMAT_SCREEN_RELATIVE);
	}

	DisplaySoundChannelDebugInfo(DebugSettings.SoundInfo - 1);

	// Camera Information
	switch (DebugSettings.CameraInfo)
	{
	case 1:
		sprintf(text, "Camera X: %.2f  Camera Y: %.2f", renderCamera.CameraX, renderCamera.CameraY);
		addDebugText(text, -140, ScreenData.HUDHeight / 2, 0, DTFORMAT_SCREEN_RELATIVE);
		break;

	case 2: 
		sprintf(text, "Camera X: %.2f  Camera Y: %.2f \nBuffer X: %.2f  Buffer Y: %.2f", 
			renderCamera.CameraX, renderCamera.CameraY, renderCamera.CameraXBuffer, renderCamera.CameraYBuffer);
		addDebugText(text, -140, ScreenData.HUDHeight / 2, 0, DTFORMAT_SCREEN_RELATIVE);
		break;

	case 3: 
		sprintf(text, "Camera X: %.2f  Camera Y: %.2f \nX zoom: %.2f \nY zoom: %.2f", 
			renderCamera.CameraX, renderCamera.CameraY, renderCamera.zoomX, renderCamera.zoomY);
		addDebugText(text, -140, ScreenData.HUDHeight / 2, 0, DTFORMAT_SCREEN_RELATIVE);
		break;

	default:
		break;
	}


	Object *currentObject = GameWorld->ObjectList.lastObject;
	int objCount = GameWorld->ObjectList.objectCount;

	switch(DebugSettings.DebugTextDisplayMode)
	{
		case DEBUG_TEXT_ALL_OBJECTS:	// only draws parents
			{
				Camera hudCam = {0};
				SetCameraToHUD(&hudCam);
				while (currentObject != NULL && objCount > 0)
				{	
					if (onScreen(currentObject, GameWorld))
					{
						DisplayObjectDebugInfo(currentObject, objCount, false, renderCamera, GameWorld);
					}

					currentObject = currentObject->prevObject;
					objCount--;
				}

				SDL_SetRenderScale(Screen, 1.0, 1.0);
    			SDL_SetRenderLogicalPresentation(Screen, ScreenData.screenWidth, ScreenData.screenHeight, SDL_LOGICAL_PRESENTATION_STRETCH);
			
			} break;

		case DEBUG_TEXT_ALL_PARENTS:	// only draws parents
			{
				Camera hudCam = {0};
				SetCameraToHUD(&hudCam);
				while (currentObject != NULL && objCount > 0)
				{	
					if (currentObject->Parent == NULL && onScreen(currentObject, GameWorld))
					{
						DisplayObjectDebugInfo(currentObject, objCount, false, renderCamera, GameWorld);
					}

					currentObject = currentObject->prevObject;
					objCount--;
				}

				SDL_SetRenderScale(Screen, 1.0, 1.0);
    			SDL_SetRenderLogicalPresentation(Screen, ScreenData.screenWidth, ScreenData.screenHeight, SDL_LOGICAL_PRESENTATION_STRETCH);
			
			} break;


		case DEBUG_TEXT_SINGLE_OBJECT:
			if (MouseOverlappingBox(GameWorld->Player.PlayerPtr, GameWorld->MainCamera))
			{
				currentObject = GameWorld->Player.PlayerPtr;
			}
			else
			{
				while(currentObject != NULL && objCount > 0 && !MouseOverlappingBox(currentObject, GameWorld->MainCamera))
				{
					currentObject = currentObject->prevObject;
					objCount--;
				}
			}

			if (currentObject == NULL)
			{
				break;
			}

			if (getDisplayLayer(currentObject) == HUD)
			{
				Camera hudCam = {0};
				SetCameraToHUD(&hudCam);
				SDL_SetRenderScale(Screen, 1.0, 1.0);
    			SDL_SetRenderLogicalPresentation(Screen, hudCam.width, hudCam.height, SDL_LOGICAL_PRESENTATION_STRETCH);

				renderHitbox(hudCam, getBox(currentObject), Screen);
			}
			else
			{
				SDL_SetRenderScale(Screen, renderCamera.zoomX, renderCamera.zoomY);
    			SDL_SetRenderLogicalPresentation(Screen, renderCamera.width, renderCamera.height, SDL_LOGICAL_PRESENTATION_STRETCH);

				renderHitbox(renderCamera, getBox(currentObject), ScreenData.Renderer);
			}

			SDL_SetRenderScale(Screen, 1.0, 1.0);
    		SDL_SetRenderLogicalPresentation(Screen, ScreenData.screenWidth, ScreenData.screenHeight, SDL_LOGICAL_PRESENTATION_STRETCH);
			
			DisplayObjectDebugInfo(currentObject, objCount, true, renderCamera, GameWorld);

			if (ButtonPressed(MOUSE_LEFT))
			{
				AcknowledgeButton(MOUSE_LEFT);
				toggleHidden(currentObject);
			}

			if (ButtonPressed(LMN_DELETE))
			{
				AcknowledgeButton(LMN_DELETE);
				MarkObjectForDeletion(currentObject);
			}
			break;

		default:
			break;
	}

	snprintf(text, DEBUG_TEXT_MAX_LENGTH, "%s \nTick: %llu", LEMON_VERSION, (long long unsigned int)TickNumber());
	addDebugText(text, 16 - (ScreenData.HUDWidth / 2), 48 - (ScreenData.HUDHeight / 2), 0, DTFORMAT_SCREEN_RELATIVE);

	return;
}


int DisplayObjectDebugInfo(Object *input, int objectNumber, bool goToMouse, Camera renderCamera, World *GameWorld)
{
	if (input == NULL)
	{
		return MISSING_DATA;
	}

	PhysicsBox *inputBox = getBox(input);
	DisplayData *inputDisplay = getDisplay(input);

	// Create Lines
	char text[DEBUG_TEXT_MAX_LENGTH] = {0};

	
	switch(DebugSettings.DebugTextInfoPreset)
	{
	case 1:
		snprintf(text, DEBUG_TEXT_MAX_LENGTH, 
			"XPos: %.2f xPosRight: %.2f \nYPos: %.2f yPosTop: %.2f \nPrevious XPos: %.2f \nPrevious YPos: %.2f", 
			inputBox->xPos, inputBox->xPos + inputBox->xSize, inputBox->yPos, inputBox->yPos + inputBox->ySize, 
			inputBox->prevXPos, inputBox->prevYPos);
	break;

	case 2:
		snprintf(text, DEBUG_TEXT_MAX_LENGTH, 
			"ForwardVel: %.2f \nXVel: %.2f \nYVel: %.2f \nXPos: %.2lf \nYPos: %.2lf", 
			inputBox->forwardVelocity, inputBox->xVelocity, inputBox->yVelocity, inputBox->xPos, inputBox->yPos);
		break;

	case 3:
		snprintf(text, DEBUG_TEXT_MAX_LENGTH, 
			"xFlip: %d \nyFlip: %d \nBox Direction: %.2lf \nPhysicsXVel: %.2f \nPhysicsYVel: %.2f", 
			inputBox->xFlip, inputBox->yFlip, inputBox->direction, inputBox->PhysicsXVelocity, inputBox->PhysicsYVelocity);
		break;

	case 4:
		snprintf(text, DEBUG_TEXT_MAX_LENGTH, 
			"SolidShape: %d (%s) \nSolidType: %d (%s) \nSolidFlag: %d (%s) \nCollision Layer: %d", 
			inputBox->shape, getSolidShapeName(inputBox->shape), inputBox->solid, getSolidTypeName(inputBox->solid), inputBox->flag, 
			getSolidFlagName(inputBox->flag), inputBox->collideLayer);
		break;

	case 5:
		PhysicsComponent *phys = getPhysicsComponent(input, GameWorld);

		if (phys == NULL)
		{
			snprintf(text, DEBUG_TEXT_MAX_LENGTH, "No physics component");
		}
		else if (phys->GroundBox == NULL)
		{
			snprintf(text, DEBUG_TEXT_MAX_LENGTH, "No ground detected \nIn Air: %d", phys->inAir);
		}
		else
		{
			snprintf(text, DEBUG_TEXT_MAX_LENGTH, 
			"GroundBox XPos: %.2f \nGroundBox YPos: %.2f \nGroundBox solid: %d \nGroundBox collide layer: %d \nIn Air: %d", 
			phys->GroundBox->xPos, phys->GroundBox->yPos, phys->GroundBox->solid, phys->GroundBox->collideLayer, phys->inAir);
		}
		break;


	case 6:
		if (inputDisplay->spriteBuffer == NULL)
		{
			snprintf(text, DEBUG_TEXT_MAX_LENGTH, "Sprite ID: %d\nNo Sprite in buffer", inputDisplay->currentSprite);
		}
		else
		{
			snprintf(text, DEBUG_TEXT_MAX_LENGTH, "Sprite ID: %d \nSprite name: %s \nSprite Rendermode: %s \nDisplay layer: %d (%s)", 
				inputDisplay->currentSprite, inputDisplay->spriteBuffer->name, GetRenderModeName(inputDisplay->spriteBuffer->RenderMode), 
				inputDisplay->layer, getLayerName(inputDisplay->layer));
		}
		
		break;


	case 7:
		snprintf(text, DEBUG_TEXT_MAX_LENGTH, "Rendermode Override: %s \nTransparency: %f", 
			GetRenderModeName(inputDisplay->RenderModeOverride), inputDisplay->transparency);

		int length = strlen(text);
		if (inputDisplay->hidden)
		{
			snprintf(text + length, DEBUG_TEXT_MAX_LENGTH - length, "\nHidden");
		}
		else
		{
			snprintf(text + length, DEBUG_TEXT_MAX_LENGTH - length, "\nNot Hidden");
		}

		length = strlen(text);
		SpriteSet *set = inputDisplay->spriteSet;
		if (set == NULL)
		{
			snprintf(text + length, DEBUG_TEXT_MAX_LENGTH - length, "\nNo sprite set");
		}
		else if (set->copies == NULL || set->setID == input->ObjectID)
		{
			if (set->copies != NULL && set->copyCount > 0)
			{
				snprintf(text + length, DEBUG_TEXT_MAX_LENGTH - length, "\nThis is a unique set \nUsed by: ");

				int i = 0;
				while (i < set->copyCount - 1)
				{
					length = strlen(text);
					snprintf(text + length, DEBUG_TEXT_MAX_LENGTH - length, "%d, ", set->copies[i]);
					i++;
				}

				length = strlen(text);
				snprintf(text + length, DEBUG_TEXT_MAX_LENGTH - length, "%d", set->copies[i]);
			}
			else
			{
				snprintf(text + length, DEBUG_TEXT_MAX_LENGTH - length, "\nThis is a unique set");
			}
		}
		else
		{
			snprintf(text + length, DEBUG_TEXT_MAX_LENGTH - length, "\nBased on set %d (%s)", 
				set->setID, getObjectIDName(set->setID));
		}
		break;


	case 8:
		if (inputDisplay->spriteBuffer == NULL)
		{
			snprintf(text, DEBUG_TEXT_MAX_LENGTH, "No Sprite to display");
			break;
		}
		snprintf(text, DEBUG_TEXT_MAX_LENGTH, "Sprite name: %s \nX Pos Offset: %f \nY Pos Offset: %f \nX Pixel Offset: %d \nY Pixel Offset: %d", 
				inputDisplay->spriteBuffer->name, inputDisplay->spriteXOffset, inputDisplay->spriteYOffset, inputDisplay->pixelXOffset, inputDisplay->pixelYOffset);
		break;


	case 9:
		if (inputDisplay->currentAnimation < 1 || inputDisplay->animationBuffer == NULL)
		{
			snprintf(text, DEBUG_TEXT_MAX_LENGTH, "No animation currently Playing");
			break;
		}

		if (inputDisplay->animationLoopCount == LOOP_INDEFINITELY)
		{
			snprintf(text, DEBUG_TEXT_MAX_LENGTH, 
			"Animation Name: %s \nCurrent Animation ID: %d \nFrameRate: %.2f \nAnimation Tick: %f \nLoops Remaining: Indefinite", 
			inputDisplay->animationBuffer->name, inputDisplay->currentAnimation, 
			1.0 / inputDisplay->animationBuffer->frameRate,
			inputDisplay->animationTick);
		}
		else
		{
			snprintf(text, DEBUG_TEXT_MAX_LENGTH, 
			"Animation Name: %s \nCurrent Animation ID: %d \nFrameRate: %.2f \nAnimation Tick: %f \nLoops Remaining: %d", 
			inputDisplay->animationBuffer->name, inputDisplay->currentAnimation, 
			1.0 / inputDisplay->animationBuffer->frameRate,
			inputDisplay->animationTick, inputDisplay->animationLoopCount);
		}
		break;


	case 10:
		if (inputDisplay->currentAnimation < 1 || inputDisplay->animationBuffer == NULL)
		{
			snprintf(text, DEBUG_TEXT_MAX_LENGTH, "No animation currently Playing");
			break;
		}
		snprintf(text, DEBUG_TEXT_MAX_LENGTH, 
			"Animation Name: %s \nCurrent Animation ID: %d \nFrame XPos Offset: %f \nFrame YPos Offset: %f \nFrame Rotation Offset: %.2lf", 
			inputDisplay->animationBuffer->name, inputDisplay->currentAnimation, inputDisplay->frameBuffer->SpriteXOffset,
			inputDisplay->frameBuffer->SpriteYOffset, (double)inputDisplay->frameBuffer->rotation);
		break;


	case 11:
		if (inputDisplay->currentAnimation < 1 || inputDisplay->animationBuffer == NULL)
		{
			snprintf(text, DEBUG_TEXT_MAX_LENGTH, 
			"Box Direction: %.2lf \nDisplay rotateMode: %d \nNo animation currently Playing", 
			inputBox->direction, inputDisplay->rotateMode);
		}
		else
		{
			snprintf(text, DEBUG_TEXT_MAX_LENGTH, 
			"Box Direction: %.2lf \nDisplay rotateMode: %d \nFrame XPos Offset: %f \nFrame YPos Offset: %f \nFrame Rotation Offset: %.2lf", 
			inputBox->direction, inputDisplay->rotateMode, 
			inputDisplay->frameBuffer->SpriteXOffset, inputDisplay->frameBuffer->SpriteYOffset, (double)inputDisplay->frameBuffer->rotation);
		}
		break;


	case 12:
		snprintf(text, DEBUG_TEXT_MAX_LENGTH, 
			"Object State: %d (%s) \nCurrent Action: %d \nReserved: %d \nObject List Position: %d \nIndex: %d", 
			input->State, getObjectStateName(input->State), input->Action, input->reserved, objectNumber, input->index);
		break;


	case 13:
		snprintf(text, DEBUG_TEXT_MAX_LENGTH, 
			"Arg1: %d \nArg2: %d \nArg3: %d \nArg4: %d", 
			input->arg1, input->arg2, input->arg3, input->arg4);
		break;


	case 14:
		if (input->Parent == NULL)
		{
			snprintf(text, DEBUG_TEXT_MAX_LENGTH, "ObjectID: %d \nNo Parent Object attached", input->ObjectID);
		}
		else
		{
			snprintf(text, DEBUG_TEXT_MAX_LENGTH, "ObjectID: %d \nParentID: %d \nParentLink: %x \nParent Name: %s", 
			input->ObjectID, input->Parent->ObjectID, input->ParentLink, input->Parent->name);
		}
		break;

	default:
		if (input->name[0] == '\0')
		{
			snprintf(text, DEBUG_TEXT_MAX_LENGTH, "ObjectID: %d (%s) \n<Unnamed> \nXPos: %.2f \nYPos: %.2f \nIndex: %d", 
			input->ObjectID, getObjectIDName(input->ObjectID), inputBox->xPos, inputBox->yPos, input->index);	
		}
		else
		{
			snprintf(text, DEBUG_TEXT_MAX_LENGTH, "ObjectID: %d (%s) \nObjectName: %s \nXPos: %.2f \nYPos: %.2f \nIndex: %d", 
			input->ObjectID, getObjectIDName(input->ObjectID), input->name, inputBox->xPos, inputBox->yPos, input->index);	
		}
		break;
	}
	

	if(goToMouse)
	{
		addDebugText(text, getMouseX(), getMouseY() - 16.0, 0, DTFORMAT_SCREEN_RELATIVE);
		return LEMON_SUCCESS;
	}

	if (getDisplayLayer(input) == HUD)
	{
		addDebugText(text, inputBox->xPos, inputBox->yPos, 0, DTFORMAT_SCREEN_RELATIVE);
	}
	else
	{
		addDebugText(text, inputBox->xPos, inputBox->yPos, 0, DTFORMAT_CAMERA_RELATIVE);
	}
	

	return LEMON_SUCCESS;
}


Text* addDebugText(const char inputPhrase[], float x, float y, int wrapwidth, DebugTextFormatting format)
{
	TextSystem *list = &DebugSettings.DebugTexts;
	if (inputPhrase == NULL || list->textCount >= MAX_TEXTS)
	{
		return NULL;
	}

	Text *TextsArray = list->texts; 

	int index = 0;
	while (index < MAX_TEXTS && TextsArray[index].text != NULL)
	{  
		index++;
	}

	if (index >= MAX_TEXTS)
	{
		list->textCount = MAX_TEXTS;
		return NULL;
	}
	

	list->textCount++;

    if (InitialiseDebugText(&TextsArray[index], inputPhrase, x, y, wrapwidth, format) == false)
    {
    	return NULL;
    }
    
	return &TextsArray[index];
}

bool InitialiseDebugText(Text *input, const char inputPhrase[], float x, float y, int wrapwidth, DebugTextFormatting format)
{
	if (input->text != NULL)
    {
    	return false;
    }

    Font *DebugFont = getFont("DebugFont", &DebugSettings.DebugTexts);
	if (DebugFont->font == NULL)
	{
		return false;
	}

	input->text = TTF_CreateText(ScreenData.textEngine, DebugFont->font, inputPhrase, 0);
	if (input->text == NULL)
	{
		return false;
	}

	DebugFont->textCount++;
	input->usedFont = DebugFont;
	TTF_SetTextWrapWidth(input->text, wrapwidth);
	

	if (format == DTFORMAT_LIST_SOUND)
    {
    	input->yPos = 50.0 - (y * 20.0);
    }
    else if (format == DTFORMAT_JUSTIFY_TOP)
    {
    	int height = 0;
	    TTF_GetTextSize(input->text, NULL, &height);

	    input->yPos = y + (float)height;
    }
    else
    {
    	input->yPos = y;
    }

    input->xPos = x;

    input->CameraRelative = (format == DTFORMAT_CAMERA_RELATIVE);
    ClearObjectReference(&input->attachedObject);
    memset(input->name, 0, TEXT_NAME_MAX_LEN);

    return true;
}

Text* addDebugTextWithName(const char textPhrase[], const char name[], float xPos, float yPos, int wrapWidth, DebugTextFormatting format)
{
	Text* text = getDebugTextWithName(name);

	if (text != NULL)
	{
		TTF_SetTextString(text->text, textPhrase, 0);
		text->xPos = xPos;
		text->yPos = yPos;

		if (format == DTFORMAT_JUSTIFY_TOP)
	    {
	    	int height = 0;
		    TTF_GetTextSize(text->text, NULL, &height);

		    text->yPos += (float)height;
	    }

	    TTF_SetTextWrapWidth(text->text, wrapWidth);
	}
	else
	{
		text = addDebugText(textPhrase, xPos, yPos, wrapWidth, format);

		if (text == NULL)
		{
			return NULL;
		}

		SetTextName(text, name);
	}

	return text;
}

Text* getDebugTextWithName(const char name[])
{
	Text *list = DebugSettings.DebugTexts.texts;

	for (int i = 0; i < MAX_TEXTS; i++)
	{
		if (list[i].text != NULL && strcmp(name, list[i].name) == 0)
		{
			return &list[i];
		}
	}

	return NULL;
}

int removeDebugTextWithName(const char name[])
{
	Text *input = getDebugTextWithName(name);
	if (input == NULL || input->text == NULL)
	{
		return MISSING_DATA;
	}

	RemoveText(input, &DebugSettings.DebugTexts);

	return LEMON_SUCCESS;
}

