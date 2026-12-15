#include "LemonEngine.h"


int CameraControl(World *GameWorld, Camera *inputCamera)
{
	if (GameWorld == NULL || inputCamera == NULL)
	{
		return MISSING_DATA;
	}

	if (GameWorld->GameState == LOADING)
	{
		return ACTION_DISABLED;
	}

	inputCamera->prevCameraX = inputCamera->CameraX;
	inputCamera->prevCameraY = inputCamera->CameraY;

	int camMode = inputCamera->CameraMode;

	// Move camera
	switch(camMode)
	{
		case FOLLOW_PLAYER:
		{
			if (GameWorld->Player.PlayerPtr == NULL)
			{
				inputCamera->CameraMode = FREE_ROAM_RESTRICTED;
				return MISSING_DATA;
			}

			PhysicsBox *PlayerBox = getBox(GameWorld->Player.PlayerPtr);

			float xDifference = PlayerBox->xPos - inputCamera->CameraX;

			inputCamera->CameraX += (xDifference / 5.0);

			if (fabs(xDifference) < 0.01)
			{
				inputCamera->CameraX = PlayerBox->xPos;
			}
			

			float yOffset = PlayerBox->yPos - inputCamera->CameraY;

			if (yOffset >= (inputCamera->height * 0.1))
			{
				float difference = yOffset - (inputCamera->height * 0.1);

				inputCamera->CameraY += (difference / 5.0);

				if (fabs(difference) < 0.01)
				{
					inputCamera->CameraY = PlayerBox->yPos - (inputCamera->height * 0.1);
				}
			}
			else if (yOffset < (inputCamera->height * -0.2))
			{
				float difference = yOffset + (inputCamera->height * 0.2);

				inputCamera->CameraY += (difference / 5.0) + 1;

				if (fabs(difference) < 0.01)
				{
					inputCamera->CameraY = PlayerBox->yPos + (inputCamera->height * 0.2);
				}
			}

			restrictCameraToBounds(inputCamera);
		} break;


		case FREE_ROAM_RESTRICTED:
		{
			restrictCameraToBounds(inputCamera);
		} break;


		default:
		break;
	}


	return LEMON_SUCCESS;
}

int restrictCameraToBounds(Camera *inputCamera)
{
	if (inputCamera == NULL)
	{
		return MISSING_DATA;
	}

	float halfWidth = (float)(inputCamera->width / 2);
	float halfHeight = (float)(inputCamera->height / 2);
	float minX = inputCamera->minCameraX + halfWidth;
	float maxX = inputCamera->maxCameraX - halfWidth;
	float minY = inputCamera->minCameraY + halfHeight;
	float maxY = inputCamera->maxCameraY - halfHeight;

	if (maxX < minX)
	{
		inputCamera->maxCameraX = inputCamera->minCameraX + inputCamera->width;
	}

	if (maxY < minY)
	{
		inputCamera->maxCameraY = inputCamera->minCameraY + inputCamera->height;
	}


	inputCamera->CameraX = fClamp(inputCamera->CameraX, minX, maxX);
	inputCamera->CameraY = fClamp(inputCamera->CameraY, minY, maxY);

	return LEMON_SUCCESS;
}

void SetCameraSize(Camera *input, int width, int height)
{
	if (width < 1 || height < 1)
	{
		return;
	}

	input->width = width / input->zoomX;
	input->height = height / input->zoomY;

	return;
}

void SetCameraZoom(Camera *input, float zoomX, float zoomY)
{
	if (zoomX < MINIMUM_ZOOM || zoomY < MINIMUM_ZOOM)
	{
		return;
	}

	input->width *= input->zoomX / zoomX;
	input->zoomX = zoomX;

	input->height *= input->zoomY / zoomY;
	input->zoomY = zoomY;

	return;
}

void ChangeCameraZoom(Camera *input, float zoomX, float zoomY)
{
	SetCameraZoom(input, input->zoomX + zoomX, input->zoomY + zoomY);
}

void enableMenuCamera(Camera *input, float xPos, float yPos)
{
	// if already on menu state, dont repeat steps
	if (input->CameraMode == MENU_CAMERA)
	{
		return;
	}

	input->CameraMode = MENU_CAMERA;
	input->CameraXBuffer = input->CameraX;
	input->CameraYBuffer = input->CameraY;

	input->CameraX = xPos;
	input->CameraY = yPos;
	input->prevCameraX = input->CameraX;
	input->prevCameraY = input->CameraY;

	return;
}

void disableMenuCamera(Camera *input, CameraState camMode)
{
	// if not on menu state, return
	if (input->CameraMode != MENU_CAMERA)
	{
		return;
	}

	input->CameraMode = camMode;
	input->CameraX = input->CameraXBuffer;
	input->CameraY = input->CameraYBuffer;
	input->prevCameraX = input->CameraX;
	input->prevCameraY = input->CameraY;

	return;
}


int drawObjects(Camera inputCamera, World *GameWorld, SDL_Renderer *Screen)
{
	if (Screen == NULL)
	{
		return MISSING_DATA;
	}

	if (RenderSettings.drawSprites == false)
	{
		return ACTION_DISABLED;
	}

	RenderSettings.drawnObjects = 0;

	Camera hudCam = {0};
	SetCameraToHUD(&hudCam);

	int *objectCount = GameWorld->ObjectList.renderCounts;
	Object *objects = GameWorld->ObjectList.Objects;

	for (Layer drawLayer = 0; drawLayer < LAYER_COUNT; drawLayer++)
	{	
		int *renderQueue = GameWorld->ObjectList.renderQueue[drawLayer];
		
		if (drawLayer == HUD)
		{
			if (RenderSettings.drawHUD == false)
			{
				continue;
			}

			SDL_SetRenderLogicalPresentation(Screen, hudCam.width, hudCam.height, SDL_LOGICAL_PRESENTATION_STRETCH);

			for (int index = 0; index < objectCount[HUD]; index++)
			{
				renderObject(hudCam, &objects[renderQueue[index]], Screen, GameWorld);
			}

			renderCameraViews(hudCam, GameWorld, Screen, HUD);

			SDL_SetRenderLogicalPresentation(Screen, inputCamera.width, inputCamera.height, SDL_LOGICAL_PRESENTATION_STRETCH);
		}
		else
		{
			if (drawLayer == PARTICLES && RenderSettings.drawParticles == false)
			{
				continue;
			}

			for (int index = 0; index < objectCount[drawLayer]; index++)
			{
				if (RenderSettings.drawnObjects < RenderSettings.maxObjects)
				{
					renderObject(inputCamera, &objects[renderQueue[index]], Screen, GameWorld);
				}
			}

			renderCameraViews(inputCamera, GameWorld, Screen, drawLayer);
		}
	}

	return LEMON_SUCCESS;
}

int renderObject(Camera inputCamera, Object *input, SDL_Renderer *Screen, World *GameWorld)
{
	DisplayData inputData = input->ObjectDisplay;
	PhysicsBox inputBox = input->ObjectBox;

	if (inputData.hidden || inputData.RenderModeOverride == DO_NOT_RENDER || inputData.spriteBuffer == NULL)
	{
		return ACTION_DISABLED;
	}

	if (inputData.transparency > 0.999)
	{
		return EXECUTION_UNNECESSARY;
	}

	const Sprite spritePtr = *inputData.spriteBuffer;


	// Locate object on screen
	if (EngineSettings.Interp && DebugSettings.PauseEngine == 0)	// object interpolation
	{
		if (inputBox.xPos != inputBox.prevXPos)
		{
			inputBox.xPos = inputBox.prevXPos + ((inputBox.xPos - inputBox.prevXPos) * RenderSettings.timeSlice);
		}

		if (inputBox.yPos != inputBox.prevYPos)
		{			
			inputBox.yPos = inputBox.prevYPos + ((inputBox.yPos - inputBox.prevYPos) * RenderSettings.timeSlice);		
		}
	}

	float screenX = (inputCamera.width >> 1) + inputBox.xPos + inputData.spriteXOffset - inputCamera.CameraX;
	float screenY = (inputCamera.height >> 1) - inputBox.yPos - inputData.spriteYOffset + inputCamera.CameraY - inputBox.ySize;
	double renderDirection = inputBox.direction;

	if (inputData.frameBuffer != NULL)
	{
		if (inputData.rotateMode == LEFT_RIGHT_ROTATION && inputBox.xFlip == -1)
		{
			renderDirection -= inputData.frameBuffer->rotation;
		}
		else 
		{
			renderDirection += inputData.frameBuffer->rotation;
		}

		screenX += inputData.frameBuffer->SpriteXOffset;
		screenY -= inputData.frameBuffer->SpriteYOffset;
	}


	if (inputData.rotateMode == DONT_ROTATE)
	{
		renderDirection = DEFAULT_DIRECTION;
	}

	// Decide how to render
	RenderMode inputRenderMode = inputData.RenderModeOverride;

	if (inputRenderMode == DEFAULT_TO_SPRITE)
	{
		inputRenderMode = spritePtr.RenderMode;
	}

	if (inputRenderMode == TILE)
	{
		goto Skip_Render_Effects;
	}

	float centerX = screenX + (inputBox.xSize / 2);
	float centerY = screenY + (inputBox.ySize / 2);

	if (inputRenderMode == SINGLE)
	{
		inputBox.xSize = (float)spritePtr.width;
		inputBox.ySize = (float)spritePtr.height;
		screenX = centerX - (inputBox.xSize / 2);
		screenY = centerY - (inputBox.ySize / 2);
	}

	if (inputData.size > 0.00001 && fabs(inputData.size - 1.0) > 0.0001)	// Modify box size/pos and rendermode if size value is set to a non 1.0 value
	{
		inputBox.xSize = (inputBox.xSize * inputData.size);
		inputBox.ySize = (inputBox.ySize * inputData.size);

		inputBox.xPos = (centerX - (inputBox.xSize / 2));
		inputBox.yPos = (centerY - (inputBox.ySize / 2));	
		screenX = centerX - (inputBox.xSize / 2);
		screenY = centerY - (inputBox.ySize / 2);

		inputRenderMode = SCALE;				
	}

	Skip_Render_Effects:

	float screenX2 = screenX + inputBox.xSize;
	float screenY2 = screenY + inputBox.ySize;

	if (screenX >= inputCamera.width || screenX2 < 0 || screenY2 < 0 || screenY >= inputCamera.height)
	{
		return INVALID_DATA;
	}


	// render polygon if it exists
	Polygon *polygon = getPolygon(input, GameWorld);

	if (polygon != NULL)
	{
		SDL_Vertex renderPoly[polygon->vertices];
		memcpy(renderPoly, polygon->vertexList, polygon->vertices * sizeof(SDL_Vertex));

		for (int i = 0; i < polygon->vertices; i++)
		{
			renderPoly[i].position.x += screenX;
			renderPoly[i].position.y += screenY;
			renderPoly[i].color.a -= inputData.transparency;
		}

		SDL_RenderGeometry(Screen, spritePtr.texture, renderPoly, polygon->vertices, polygon->indicies, 0);
		return LEMON_SUCCESS;
	}


	Uint8 alphaVal = (Uint8)fClamp((1.0 - inputData.transparency) * 255.0, 0.0, 255.0); 
	SDL_SetTextureAlphaMod(spritePtr.texture, alphaVal);

	SDL_FRect renderBox;
	renderBox.x = screenX;
	renderBox.y = screenY;
	renderBox.w = inputBox.xSize;
	renderBox.h = inputBox.ySize;

	SDL_FlipMode flip = SDL_FLIP_NONE;

	if (inputBox.xFlip == -1)
	{
		flip = SDL_FLIP_HORIZONTAL;
	}

	if (inputBox.yFlip == -1)
	{
		flip |= SDL_FLIP_VERTICAL;
	}

	if (inputRenderMode == TILE)
	{
		renderTiledSprite(Screen, inputCamera, inputData, &renderBox, getTileMap(input, GameWorld));
	}
	else if (renderDirection != DEFAULT_DIRECTION)
	{
		SDL_RenderTextureRotated(Screen, spritePtr.texture, NULL, &renderBox, renderDirection - DEFAULT_DIRECTION, NULL, flip);
	}
	else
	{
		SDL_RenderTextureRotated(Screen, spritePtr.texture, NULL, &renderBox, 0.0, NULL, flip);
	}
	
	RenderSettings.drawnObjects++;

	return LEMON_SUCCESS;
}

void cullTiledSprite(SDL_FRect *renderBox, Camera inputCamera, float sWidth, float sHeight)
{
	float calculated;
	if (renderBox->x < 0.0)
	{
		calculated = fModulo(renderBox->x, sWidth) - sWidth;	
		renderBox->w += renderBox->x - calculated;
		renderBox->x = calculated;
	}

	if (renderBox->y < 0.0)
	{
		calculated = fModulo(renderBox->y, sHeight) - sHeight;
		renderBox->h += renderBox->y - calculated;
		renderBox->y = calculated;
	}

	if ((renderBox->x + renderBox->w) > inputCamera.width)
	{
		float offset = inputCamera.width - renderBox->x;
		renderBox->w = offset + fModulo((renderBox->w + offset), sWidth); 
	}

	if ((renderBox->y + renderBox->h) > inputCamera.height)
	{
		float offset = inputCamera.height - renderBox->y;
		renderBox->h = offset + fModulo((renderBox->h + offset), sHeight); 
	}
}

int renderTiledSprite(SDL_Renderer *Screen, Camera inputCamera, DisplayData inputData, SDL_FRect *renderBox, TileMap *map)
{
	const Sprite sprite = *inputData.spriteBuffer;
	SDL_FRect spriteBox;


	if (map == NULL || sprite.width < ((int)map->tileSize * 3) || sprite.height < ((int)map->tileSize * 3))
	{
		float modPixelY = (float)modulo(inputData.pixelYOffset, sprite.height);
		float fHeight = (float)sprite.height;
		spriteBox.x = (float)inputData.pixelXOffset;
		spriteBox.w = (float)sprite.width - spriteBox.x;
		spriteBox.h = fClamp(fHeight - modPixelY, 0.0, renderBox->h);
		spriteBox.y = fHeight - fClamp((modPixelY + spriteBox.h), 0.0, fHeight);

		// cull rendered box to visible portion, as tiled sprites can be infinitely long
		cullTiledSprite(renderBox, inputCamera, spriteBox.w, spriteBox.h);

		SDL_RenderTextureTiled(Screen, sprite.texture, &spriteBox, inputData.size, renderBox);

		return LEMON_SUCCESS;
	}

	SDL_FRect tileBox;
	float renderSize = map->tileSize * inputData.size;
	float renderSize2 = renderSize * 2.0;

	// render middle chunk
	spriteBox.x = map->centerTileX;
	spriteBox.y = map->centerTileY;
	spriteBox.w = map->tileSize;
	spriteBox.h = map->tileSize;

	tileBox.x = renderBox->x + renderSize;
	tileBox.w = renderBox->w - renderSize2;
	tileBox.y = renderBox->y + renderSize;
	tileBox.h = renderBox->h - renderSize2;

	if (renderBox->w > renderSize2)
	{
		cullTiledSprite(&tileBox, inputCamera, map->tileSize, map->tileSize);
		if (renderBox->h > renderSize2)
		{
			SDL_RenderTextureTiled(Screen, sprite.texture, &spriteBox, inputData.size, &tileBox);
		}

		if (renderBox->h > renderSize)
		{
			// render middle bottom line
			spriteBox.y = map->centerTileY + map->tileSize;

			tileBox.y = renderBox->y + renderBox->h - renderSize;
			tileBox.h = renderSize;
		
			SDL_RenderTextureTiled(Screen, sprite.texture, &spriteBox, inputData.size, &tileBox);
		}

		// render top middle line
		spriteBox.y = map->centerTileY - map->tileSize;

		tileBox.y = renderBox->y;
		tileBox.h = renderSize;

		SDL_RenderTextureTiled(Screen, sprite.texture, &spriteBox, inputData.size, &tileBox);
	}

	if (renderBox->w > renderSize)
	{
		// render middle right line
		spriteBox.x = map->centerTileX + map->tileSize;
		spriteBox.y = map->centerTileY;

		tileBox.x = renderBox->x + renderBox->w - renderSize;
		tileBox.y = renderBox->y + renderSize;
		tileBox.w = renderSize;
		tileBox.h = renderBox->h - renderSize2;

		cullTiledSprite(&tileBox, inputCamera, map->tileSize, map->tileSize);

		if (renderBox->h > renderSize2)
		{
			SDL_RenderTextureTiled(Screen, sprite.texture, &spriteBox, inputData.size, &tileBox);
		}

		if (renderBox->h > renderSize)
		{
			// render bottom right corner
			spriteBox.y = map->centerTileY + map->tileSize;

			tileBox.y = renderBox->y + renderBox->h - renderSize;
			tileBox.h = renderSize;
		
			SDL_RenderTextureTiled(Screen, sprite.texture, &spriteBox, inputData.size, &tileBox);
		}
		

		// render top right corner
		spriteBox.y = map->centerTileY - map->tileSize;

		tileBox.y = renderBox->y;
		tileBox.h = renderSize;

	  	SDL_RenderTextureTiled(Screen, sprite.texture, &spriteBox, inputData.size, &tileBox);
	}

	// render middle left line
	spriteBox.x = map->centerTileX - map->tileSize;
	spriteBox.y = map->centerTileY;

	tileBox.x = renderBox->x;
	tileBox.y = renderBox->y + renderSize;
	tileBox.w = renderSize;
	tileBox.h = renderBox->h - renderSize2;

	cullTiledSprite(&tileBox, inputCamera, map->tileSize, map->tileSize);

	if (renderBox->h > renderSize2)
	{
		SDL_RenderTextureTiled(Screen, sprite.texture, &spriteBox, inputData.size, &tileBox);
	}

	if (renderBox->h > renderSize)
	{
		// render bottom left corner
		spriteBox.y = map->centerTileY + map->tileSize;

		tileBox.y = renderBox->y + renderBox->h - renderSize;
		tileBox.h = renderSize;

		SDL_RenderTextureTiled(Screen, sprite.texture, &spriteBox, inputData.size, &tileBox);
	}
	

	// render top left corner
	spriteBox.y = map->centerTileY - map->tileSize;

	tileBox.y = renderBox->y;
	tileBox.h = renderSize;

	SDL_RenderTextureTiled(Screen, sprite.texture, &spriteBox, inputData.size, &tileBox);


	return LEMON_SUCCESS;
}

int renderBackGroundSprite(Camera inputCamera, BackgroundData *WorldBackground, SDL_Renderer *Screen)
{
	if (Screen == NULL || WorldBackground == NULL || WorldBackground->BackgroundSpriteBuffer == NULL)
	{ 
		return MISSING_DATA;
	}

	RenderMode bgRenderMode = WorldBackground->BackgroundRenderMode;

	if (bgRenderMode == DEFAULT_TO_SPRITE)
	{
		bgRenderMode = WorldBackground->BackgroundSpriteBuffer->RenderMode;
	}

	if (RenderSettings.drawBackGround == false)
	{
		return ACTION_DISABLED;
	}


	Sprite *backGround = WorldBackground->BackgroundSpriteBuffer;
	SDL_FRect renderTarget = {0};
	

	switch (bgRenderMode)
	{
	case STATIC_BACKGROUND:
		SDL_RenderTexture(Screen, backGround->texture, NULL, NULL);
		break;

	case SINGLE_BACKGROUND:
	{	
		float XParallax = (inputCamera.CameraX * WorldBackground->bgParallax);
		float YParallax = (inputCamera.CameraY * WorldBackground->bgParallax);

		renderTarget.w = (float)backGround->width;
		renderTarget.h = (float)backGround->height;
		renderTarget.x = (inputCamera.width / 2) - (renderTarget.w / 2) - XParallax;
		renderTarget.y = (inputCamera.height / 2) - (renderTarget.h / 2) + YParallax;

		SDL_RenderTexture(Screen, backGround->texture, NULL, &renderTarget);
	} break;

	case TILE:
	case TILE_BACKGROUND:
	{
		float XParallax = (inputCamera.CameraX * WorldBackground->bgParallax);
		float YParallax = (inputCamera.CameraY * WorldBackground->bgParallax);

		renderTarget.w = (float)(ScreenData.screenWidth * 2);
		renderTarget.h = (float)(ScreenData.screenHeight * 2);
		renderTarget.x = fModulo((inputCamera.width / 2) - XParallax - (backGround->width / 2), (float)backGround->width) - backGround->width;
		renderTarget.y = fModulo((inputCamera.height / 2) + YParallax - (backGround->height / 2), (float)backGround->height) - backGround->height;

		SDL_RenderTextureTiled(Screen, backGround->texture, NULL, 1.0, &renderTarget);
	} break;

	case TILEPLANE_BACKGROUND:
		if (WorldBackground->tileBG.tiles == NULL)
		{
			break;
		}
		TilePlane *plane = &WorldBackground->tileBG;

		SDL_FRect tilePos = {0};
		tilePos.w = plane->tileWidth;
		tilePos.h = plane->tileHeight;
		renderTarget.w = tilePos.w * inputCamera.zoomX;
		renderTarget.h = tilePos.h * inputCamera.zoomY;

		int pitch = backGround->width / tilePos.w;
		int gridWidth = plane->GridWidth;
		int gridHeight = plane->GridHeight;
		int renderTilesX = (inputCamera.width / tilePos.w) + 2;
		int renderTilesY = (inputCamera.height / tilePos.h) + 2;

		Uint8 *tiles = plane->tiles;
		Uint8 tileID = 0;

		renderTarget.y = inputCamera.CameraY + (inputCamera.height >> 1) - plane->yPos - (gridHeight * tilePos.h);
		float xOrigin = -inputCamera.CameraX + plane->xPos + (inputCamera.width >> 1);

		int startIndexY = fClamp((-renderTarget.y / tilePos.h), 0, (float)gridHeight);
		renderTarget.y += startIndexY * (int)tilePos.h - (floor(inputCamera.CameraY) - inputCamera.CameraY);

		int startIndexX = fClamp((-xOrigin / tilePos.w), 0, (float)gridWidth);
		xOrigin += startIndexX * (int)tilePos.w + (floor(inputCamera.CameraX) - inputCamera.CameraX);

		int yIndex;

		for (int y = startIndexY; y < gridHeight && y < startIndexY + renderTilesY; y++)
		{
			renderTarget.x = xOrigin;

			for (int x = startIndexX; x < gridWidth && x < startIndexX + renderTilesX; x++)
			{
				tileID = tiles[(y * gridWidth) + x];
				if (tileID != 0)
				{
					yIndex = (tileID - 1) / pitch;
					tilePos.y = yIndex * tilePos.h;
					tilePos.x = ((tileID - 1) - (yIndex * pitch)) * tilePos.w;

					SDL_RenderTexture(Screen, backGround->texture, &tilePos, &renderTarget);
				}

				renderTarget.x += renderTarget.w;
			}

			renderTarget.y += renderTarget.h;
		}
		break;

	default:
		break;
	}


	return LEMON_SUCCESS;
}


int getTileAtPosition(float x, float y, TilePlane *input)
{
	if (input == NULL)
	{
		return -1;
	}

	int tileH = input->tileHeight;
	int tileW = input->tileWidth;
	int gridWidth = input->GridWidth;
	int gridHeight = input->GridHeight;

	int TileX = (int)(x - input->xPos) / tileW;
	int TileY = (int)(y - input->yPos) / tileH;

	//printf("\nxPos: %f yPos: %f  tileX: %d  tileY: %d\n", input->xPos, input->yPos, TileX, TileY);

	if (TileX < 0 || TileX >= gridWidth || TileY < 0 || TileY >= gridHeight)
	{
		return 0;
	}


	return input->tiles[(TileY * gridWidth) + TileX];
}


void RenderTextElements(Camera renderCamera, World *GameWorld, SDL_Renderer *Screen)
{
	// render in-game text (immune to camera zoom, centered on the screen)
	RenderTextSystem(&GameWorld->TextSystem, renderCamera, Screen);
	

	// load debug text to be rendered if in debug mode
	if (DebugSettings.DebugTextDisplayMode != DEBUG_TEXT_DISABLED)
    {
    	RemoveObjectDebugTexts();
    	DisplayDebugInfo(renderCamera, GameWorld, Screen);	
    }

    RenderTextSystem(&DebugSettings.DebugTexts, renderCamera, Screen);

    // render console
	if (DebugSettings.consoleOpen)
	{
		Camera hudCamera;
		SetCameraToHUD(&hudCamera);
		SDL_SetRenderLogicalPresentation(Screen, ScreenData.screenWidth, ScreenData.screenHeight, SDL_LOGICAL_PRESENTATION_STRETCH);
		renderConsole(GameWorld, Screen);	
		RenderText(&DebugSettings.ConsoleText[0], NULL, hudCamera, Screen);
		RenderText(&DebugSettings.ConsoleText[1], NULL, hudCamera, Screen);
		SDL_SetRenderLogicalPresentation(Screen, renderCamera.width, renderCamera.height, SDL_LOGICAL_PRESENTATION_STRETCH);
	}

    return;
}

void RenderText(Text *input, TextSystem *system, Camera inputCamera, SDL_Renderer *Screen)
{
	if (input->text == NULL)
	{
		return;
	}

	float correctedX = input->xPos;
	float correctedY = -input->yPos;

	Object *obj = input->attachedObject.obj;

	if (obj != NULL)
	{
		if (ObjectDeleted(input->attachedObject))
		{
			RemoveText(input, system);
			return;
		}

		if (obj->ObjectDisplay.hidden)
		{
			return;
		}
		
		// position text relative to object
		PhysicsBox *box = getBox(obj);
		float xPos = box->xPos;
		float yPos = box->yPos;
		if (EngineSettings.Interp && DebugSettings.PauseEngine == 0)
		{
			xPos = box->prevXPos + ((box->xPos - box->prevXPos) * RenderSettings.timeSlice);
		 	yPos = box->prevYPos + ((box->yPos - box->prevYPos) * RenderSettings.timeSlice);
		}

		correctedX += xPos;
		correctedY -= yPos;

		// this code and comment is no longer relevant!
		// bool objCamRelative = (getDisplayLayer(obj) != HUD);

		// // when the object changes from HUD to another layer, there will be a frame where the text will disappear to hide incorrect placement 
		// // WHY? because the RenderText function takes in a camera to render relative to for performance
		// // the other way around can be patched before rendering here by just setting the camera copy given to HUD, but the other way around is impossible
		// // ideally, this case should never trigger, as objects generally don't need to switch layers like this and its more unlikely that this object has text attached
		// if (objCamRelative != input->CameraRelative)
		// {
		// 	input->CameraRelative = objCamRelative;

		// 	if (objCamRelative)
		// 	{
		// 		return;
		// 	}
		// 	else
		// 	{
		// 		SetCameraToHUD(&inputCamera);
		// 	}			
		// }
	}

	correctedX -= inputCamera.CameraX;
	correctedY += inputCamera.CameraY;

	correctedX += (inputCamera.width / 2);
	correctedY += (inputCamera.height / 2);

	if (correctedX < -inputCamera.width || correctedY < -inputCamera.height || correctedX > inputCamera.width || correctedY > inputCamera.height)
	{
		return;
	}

	correctedX *= ScreenData.TextXRatio;
	correctedY *= ScreenData.TextYRatio;

	TTF_DrawRendererText(input->text, correctedX, correctedY);

	if (TextSettings.Typing && TextSettings.typingText == input)
	{
		SDL_FRect box;
	   	box.w = 2.0;
	   	if (system == NULL)
	   	{
	   		box.h = DebugSettings.DebugTextPointSize;
	   	}
	   	else
	   	{
	   		box.h = TextSettings.defaultTextPointSize;
	   	}
		
		box.x = correctedX + TextSettings.cursorXPos;
		box.y = correctedY + TextSettings.cursorYPos + 3.0;
		SDL_SetRenderDrawColor(Screen, 0xFF, 0xFF, 0xFF, 0xFF);
		SDL_RenderFillRect(Screen, &box);                                                            
	}

	return;
}

void RenderTextSystem(TextSystem *system, Camera inputCamera, SDL_Renderer *Screen)
{	
	if (system->textCount < 1 || Screen == NULL)
	{
		return;
	}

	SDL_SetRenderLogicalPresentation(Screen, ScreenData.screenWidth, ScreenData.screenHeight, SDL_LOGICAL_PRESENTATION_STRETCH);
	Text *array = system->texts; 

	Camera hudCamera;
	SetCameraToHUD(&hudCamera);

	for (int i = 0; i < MAX_TEXTS; i++)
	{ 
		if (array[i].text != NULL)
		{
			Object *obj = array[i].attachedObject.obj;
			if (obj != NULL)
			{
				array[i].CameraRelative = (getDisplayLayer(obj) != HUD);
			}

			if (array[i].CameraRelative)
			{
				SDL_SetRenderScale(Screen, (float)ScreenData.HUDWidth/(float)inputCamera.width, (float)ScreenData.HUDHeight/(float)inputCamera.height);
				RenderText(&array[i], system, inputCamera, Screen);
				SDL_SetRenderScale(Screen, 1.0, 1.0);
			}
			else if (RenderSettings.drawHUD == 1)
			{
				RenderText(&array[i], system, hudCamera, Screen);
			}
		}
	}

	SDL_SetRenderLogicalPresentation(Screen, inputCamera.width, inputCamera.height, SDL_LOGICAL_PRESENTATION_STRETCH);

	return;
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
					i, attached->index, views[i].cam.CameraX, views[i].cam.CameraY, views[i].ticksUntilRefresh);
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

	float halfW = (float)(mainCam.width / 2);
	float halfH = (float)(mainCam.height / 2);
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

		if (box.x > GameWorld->MainCamera.width || box.y > GameWorld->MainCamera.height || box.x + box.w < 0 || box.y + box.h < 0)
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