#include "LemonEngine.h"


SpriteSet* loadSpriteSetFromFile(const char FileName[], SpriteSetList *setList, int desiredID)
{
	if (setList == NULL || FileName == NULL)
	{
		return NULL;
	}

	LemonFile file;
	bool success = openFile(FileName, ANIMATION_FILE, &file);
	if (!success)
	{
		return NULL;
	}

	SpriteSet *newSet = createNewSpriteSet(setList, desiredID);

	if (newSet == NULL)
	{
		closeFile(&file);
		return NULL;
	}

	char argBuffer[MAX_LEN] = {0};
	Animation *newAnimation = NULL;

	while (!EndOfFile(&file))
	{
		getNextArg(&file, argBuffer, MAX_LEN);
		StringToLower(argBuffer, MAX_LEN);

		if (strcmp(argBuffer, "newanimation:") == 0 || strcmp(argBuffer, "addanimation:") == 0)
		{
			char inputName[MAX_LEN] = {0};
			getNextArg(&file, inputName, MAX_LEN);

			float frameRate = getNextArgFloat(&file);

			newAnimation = initialiseNewAnimation(inputName, frameRate, newSet);
		}
		else if (strcmp(argBuffer, "addframe:") == 0 && newAnimation != NULL)
		{
			getNextArg(&file, argBuffer, MAX_LEN);

			AnimationFrame *newFrame = addSpriteToAnimation(argBuffer, newAnimation, newSet);

			if (NextArgStartsWith(&file, '{'))
			{
				loadFrameArguments(&file, newFrame, newAnimation);
			}
		}
		else if (strcmp(argBuffer, "addsprite:") == 0 || strcmp(argBuffer, "newsprite:") == 0)
		{
			char path[MAX_LEN];
			getNextArg(&file, path, MAX_LEN);
	
		 	int tempFilePosition = file.index;
			getNextArg(&file, argBuffer, MAX_LEN);
			

			int renderMode = GetRenderMode(argBuffer);

			if (renderMode == UNDEFINED_RENDERMODE)
			{
				// If sprite has no recognised rendermode attribute set to single
				renderMode = SINGLE;
				file.index = tempFilePosition;
			}

			Sprite *loaded = loadSpriteIntoSpriteSet(path, newSet, renderMode);

			// apply extra arguments to sprite
			if (NextArgStartsWith(&file, '{'))
			{
				loadSpriteArguments(&file, loaded);
			}
		}
		else if (strcmp(argBuffer, "copy:") == 0)
		{
			// get ID of set to copy
			int copyID;

			if (hasNextArgNumber(&file))
			{
				copyID = getNextArgInt(&file);
			}
			else
			{
				getNextArg(&file, argBuffer, MAX_LEN);
				copyID = getObjectID(argBuffer);
			}

			if (copyID >= OBJECT_TYPE_COUNT || copyID < 0)
			{
				putConsoleError("In (%s) - Cannot copy from undefined Object type", FileName);
				continue;
			}

			// if ID is current set, or current set already has some unique data loaded, ignore this instruction
			if (copyID == newSet->setID || newSet->Animations != NULL || newSet->spriteSet != NULL)
			{
				continue;
			}

			// Find set to copy from if already exists
			SpriteSet *set = getSpriteSet(setList, copyID);

			if (set == NULL)
			{
				// set doesn't exist, so load it
				set = loadSpriteSetFromFile(getObjectIDName(copyID), setList, copyID);
			
				if (set == NULL)
				{
					continue;
				}
			}

			// update copies list of source set
			int *newCopies = realloc(set->copies, (set->copyCount + 1) * sizeof(int));
			if (newCopies == NULL)
			{
				continue;
			}

			// delete set previously allocated for this object to switch to copied set
			deleteSpriteSet(newSet, setList);
			newSet = set;

			set->copies = newCopies;
			newCopies[set->copyCount] = desiredID;
			set->copyCount++;
		}
	}


	closeFile(&file);

	if (newSet->spriteSet == NULL)
	{
		loadSpriteIntoSpriteSet("Missing", newSet, TILE);
	}

	return newSet;
}

void loadFrameArguments(LemonFile *file, AnimationFrame *newFrame, Animation *anim)
{
	if (newFrame == NULL || anim->frameCount < 1)
	{
		return;
	}

	ConsumeStatementUntil(file, '{');
	char buffer[MAX_LEN] = {0};
	getNextArg(file, buffer, MAX_LEN);

	while (buffer[0] != '}' && !EndOfFile(file))
	{
		StringToLower(buffer, MAX_LEN);

		if (StringEquals(buffer, "playsound:"))
		{
			// load sound
			getNextArg(file, buffer, MAX_LEN);

			float volume = getNextArgFloat(file);
			if (volume < 0.01)
			{
				volume = 1.0;
			}

			int channel = getNextArgInt(file);

			newFrame->soundIndex = addSoundToAnimation(buffer, volume, channel, anim);
		}
		else if (StringEquals(buffer, "gameevent:"))
		{
			AnimationEvent *newList = realloc(anim->animationEvents, (anim->eventCount + 1) * sizeof(AnimationEvent));
			if (newList != NULL)
			{
				anim->animationEvents = newList;
				int prev = file->index;
				getNextArg(file, buffer, MAX_LEN);
				file->index = prev;
				getNextArgGameEvent(file, &newList[anim->eventCount].event);

				if (newFrame->eventIndex < 0)
				{
					newFrame->eventIndex = anim->eventCount;
				}
				else
				{
					int i = newFrame->eventIndex;
					while (newList[i].executeNextEvent && i < anim->eventCount)
					{
						i++;
					}

					newList[i].executeNextEvent = true;
				}
			
				newList[anim->eventCount].executeNextEvent = false;
				anim->eventCount++;
			}
		}
		else if (StringEquals(buffer, "rotation:"))
		{
			newFrame->rotation = getNextArgFloat(file);
		}
		else if (StringEquals(buffer, "xpos:") || StringEquals(buffer, "xoffset:"))
		{
			newFrame->SpriteXOffset = getNextArgFloat(file);
		}
		else if (StringEquals(buffer, "ypos:") || StringEquals(buffer, "yoffset:"))
		{
			newFrame->SpriteYOffset = getNextArgFloat(file);
		}

		getNextArg(file, buffer, MAX_LEN);
	}

	return;
}

void loadSpriteArguments(LemonFile *file, Sprite *loaded)
{
	if (loaded == NULL)
	{
		ConsumeStatementUntil(file, '}');
		return;
	}

	char argument[MAX_LEN];
	getNextArg(file, argument, MAX_LEN);

	while (argument[0] != '}' && !EndOfFile(file))
	{
		getNextArg(file, argument, MAX_LEN);

		if (StringEquals(argument, "setname"))
		{
			getNextArg(file, argument, MAX_LEN);
			CopyString(loaded->name, argument, MAX_LEN);
		}
		else if (StringEquals(argument, "pixelmode"))
		{
			SDL_SetTextureScaleMode(loaded->texture, SDL_SCALEMODE_PIXELART);
		}
		else if (StringEquals(argument, "linearmode") || StringEquals(argument, "aliasingmode"))
		{
			SDL_SetTextureScaleMode(loaded->texture, SDL_SCALEMODE_LINEAR);
		}
	}

	return;
}

FuncResult startThisAnimation(Animation *anim, DisplayData *inputData)
{
	if (anim == NULL || anim->animationData == NULL)
	{
		inputData->currentAnimation = 0;
		return MISSING_DATA;
	}
	
	inputData->frameBuffer = NULL;
	inputData->currentFrame = 0;
	inputData->animationBuffer = anim;
	inputData->currentAnimation = anim->animationID;
	
	inputData->animationTick = 0.0;
	inputData->animationLoopCount = 1;

	inputData->spriteBuffer = anim->animationData->frameSprite;
	if (inputData->spriteBuffer != NULL)
	{
		inputData->currentSprite = inputData->spriteBuffer->spriteID;
	}

	return LEMON_SUCCESS;
}

FuncResult StopAnimation(DisplayData *inputData)
{
	if (inputData == NULL || inputData->spriteSet == NULL)
	{
		return MISSING_DATA;
	}

	inputData->currentAnimation = 0;

	return LEMON_SUCCESS;
}

FuncResult SetAnimationLoopCount(int loopCount, DisplayData *input)
{
	if (input == NULL)
	{
		return MISSING_DATA;
	}

	input->animationLoopCount = loopCount;

	return LEMON_SUCCESS;
}

FuncResult PlayAnimation(const char desiredName[], DisplayData *inputData)
{
	if (inputData == NULL || inputData->spriteSet == NULL)
	{
		return MISSING_DATA;
	}

	if (inputData->spriteSet->Animations == NULL)
	{
		return EXECUTION_UNNECESSARY;
	}

	Animation *currentAnimation = inputData->spriteSet->Animations;

	int i = inputData->spriteSet->animCount;
	while (currentAnimation != NULL && !StringEquals(currentAnimation->name, desiredName) && i > 0)
	{
		currentAnimation = currentAnimation->nextAnimation;
		i--;
	}

	return startThisAnimation(currentAnimation, inputData);
}

FuncResult PlayObjectAnimation(const char desiredName[], Object *input)
{
	return PlayAnimation(desiredName, getDisplay(input));
}


Animation* getAnimationByIndex(int index, DisplayData *inputData)
{
	if (inputData == NULL || inputData->spriteSet == NULL)
	{
		return NULL;
	}

	if (index < 1 || inputData->spriteSet->Animations == NULL)
	{
		return NULL; 
	}


	Animation *currentAnimation = inputData->spriteSet->Animations;
	int i = 0;

	while (currentAnimation != NULL && index != currentAnimation->animationID && i < 9999)
	{
		currentAnimation = currentAnimation->nextAnimation;
		i++;
	}

	return currentAnimation;
}

FuncResult PlayAnimationByIndex(int index, DisplayData *inputData)
{
	if (inputData == NULL || inputData->spriteSet == NULL)
	{
		return MISSING_DATA;
	}

	return startThisAnimation(getAnimationByIndex(index, inputData), inputData);
}

FuncResult PlayObjectAnimationByIndex(int index, Object *input)
{
	return PlayAnimationByIndex(index, getDisplay(input));
}


FuncResult SwitchAnimation(const char desiredName[], DisplayData *inputData)
{
	if (inputData == NULL) { return MISSING_DATA; }
	
	if (inputData->animationBuffer != NULL && StringEquals(inputData->animationBuffer->name, desiredName))
	{
		return EXECUTION_UNNECESSARY;
	}

	return PlayAnimation(desiredName, inputData);
}


FuncResult PlayNewAnimation(const char desiredName[], DisplayData *inputData)
{
	if (inputData == NULL) { return MISSING_DATA; }
	
	if (inputData->currentAnimation != 0 && inputData->animationBuffer != NULL && StringEquals(inputData->animationBuffer->name, desiredName))
	{
		return EXECUTION_UNNECESSARY;
	}

	return PlayAnimation(desiredName, inputData);
}

int getAnimationIndex(const char animationName[], DisplayData *inputData)
{
	if (inputData == NULL || inputData->spriteSet == NULL || animationName == NULL)
	{
		return -1;
	}

	if (strlen(animationName) >= MAX_LEN || inputData->spriteSet->Animations == NULL)
	{
		return -1;
	}

	Animation *currentAnimation = inputData->spriteSet->Animations;

	int i = 1;
	while (currentAnimation != NULL && strcmp(currentAnimation->name, animationName) != 0 && i < 9999)
	{
		currentAnimation = currentAnimation->nextAnimation;
		i++;
	}

	if (currentAnimation == NULL || currentAnimation->animationData == NULL)
	{
		return -1;
	}

	return i;
}


bool PlayingAnimation(DisplayData *inputData)
{
	if (inputData == NULL)
	{
		return false;
	}

	return (inputData->currentAnimation != 0);
}

bool PlayingThisAnimation(DisplayData *inputData, const char name[])
{
	if (inputData == NULL || inputData->currentAnimation == 0 || inputData->animationBuffer == NULL)
	{
		return false;
	}
	return (strcmp(inputData->animationBuffer->name, name) == 0);
}

bool objectPlayingAnimation(Object *input)
{
	return PlayingAnimation(getDisplay(input));
}

bool objectPlayingThisAnimation(Object *input, const char name[])
{
	return PlayingThisAnimation(getDisplay(input), name);
}


FuncResult iterateAnimation(DisplayData *inputData, float deltaTime, World *GameWorld)
{
	// loop count decrements every time animation loops; if == 0, then animation value is 0, which stops the animation. 
	// If value is started on <= 0, then on animation end value will be less than 0, and it will loop indefinitely
	if (inputData == NULL || inputData->currentAnimation < 1)
	{
		return ACTION_DISABLED;
	}
	
	// animation pointer not set but ID is, check if ID corresponds to real animation
	if (inputData->animationBuffer == NULL)
	{
		inputData->animationBuffer = getAnimationByIndex(inputData->currentAnimation, inputData);
	}

	Animation *anim = inputData->animationBuffer;
	if (anim == NULL)
	{
		inputData->currentAnimation = 0;
		return MISSING_DATA;
	}

	if (inputData->frameBuffer == NULL)
	{
		// frameBuffer pointer is not set but currentFrame is, check if corresponds to real frame
		if (inputData->currentFrame < 0 || inputData->currentFrame >= anim->frameCount)
		{
			inputData->currentAnimation = 0;
			return INVALID_DATA;
		}

		AnimationFrame *thisFrame = &anim->animationData[inputData->currentFrame];

		inputData->frameBuffer = thisFrame;
		inputData->spriteBuffer = thisFrame->frameSprite;
		if (inputData->spriteBuffer != NULL)
		{
			inputData->currentSprite = inputData->spriteBuffer->spriteID;
		}

		ExecuteAnimationEvents(inputData, GameWorld);

		int soundIndex = inputData->frameBuffer->soundIndex;
		if (soundIndex > -1 && soundIndex < anim->soundCount)
		{
			SoundMeta *meta = &anim->animationSounds[soundIndex];
			PlaySound(meta->soundName, meta->volume, meta->channel);
		}
	}

	float frameRate = anim->frameRate;
	inputData->animationTick += inputData->animationSpeed * deltaTime;

	if (inputData->animationTick < frameRate)
	{
		return EXECUTION_UNNECESSARY;
	}

	while (inputData->animationTick >= frameRate)
	{
		inputData->currentFrame++;
		inputData->animationTick -= frameRate;

		if (inputData->currentFrame >= anim->frameCount)
		{
			// end of animation, decide to loop or end
			// a loop count of 0 means to loop indefinitely
			if (inputData->animationLoopCount != 0)
			{
				inputData->animationLoopCount--;

				if (inputData->animationLoopCount == 0)
				{
					inputData->currentAnimation = 0;
					return EXECUTION_UNNECESSARY;
				}
			}

			inputData->currentFrame = 0;
		}
				
		inputData->frameBuffer = &anim->animationData[inputData->currentFrame];

		inputData->spriteBuffer = inputData->frameBuffer->frameSprite;
		inputData->currentSprite = inputData->spriteBuffer->spriteID;

		// check for animation events
		ExecuteAnimationEvents(inputData, GameWorld);
	}

	// check for animation sound
	int soundIndex = inputData->frameBuffer->soundIndex;
	if (soundIndex > -1 && soundIndex < anim->soundCount)
	{
		SoundMeta *meta = &anim->animationSounds[soundIndex];
		PlaySound(meta->soundName, meta->volume, meta->channel);
	}
	
	return LEMON_SUCCESS;
}

FuncResult ExecuteAnimationEvents(DisplayData *input, World *GameWorld)
{
	int eventIndex = input->frameBuffer->eventIndex;
	Animation *anim = input->animationBuffer;
	if (eventIndex > -1)
	{
		AnimationEvent *list = anim->animationEvents;

		do
		{
			if (Networking.connectMode != CLIENT || list[eventIndex].event.clientID == LOCAL_CLIENT_ID)
			{
				triggerGameEvent(&list[eventIndex].event, GameWorld);
			}

			eventIndex++;
		} while (eventIndex < anim->eventCount && list[eventIndex - 1].executeNextEvent);
	}

	return LEMON_SUCCESS;
}


Animation* initialiseNewAnimation(const char animationName[], float frameRate, SpriteSet *inputSet)
{
	if (inputSet == NULL)
	{
		putConsoleError("Missing SpriteSet for new animation!");
		return NULL;
	}

	Animation *newAnimation = malloc(sizeof(Animation));

	if (newAnimation == NULL)
	{
		return NULL;
	}


	int i = 1;

	if (inputSet->Animations == NULL)
	{
		inputSet->Animations = newAnimation;
	}
	else
	{
		i = 2;
		Animation *currentAnimation = inputSet->Animations;

		while (currentAnimation->nextAnimation != NULL)
		{
			currentAnimation = currentAnimation->nextAnimation;
			i++;
		}

		currentAnimation->nextAnimation = newAnimation;
	}

	inputSet->animCount++;

	newAnimation->nextAnimation = NULL;
	newAnimation->animationData = NULL;
	newAnimation->frameCount = 0;

	newAnimation->animationSounds = NULL;
	newAnimation->soundCount = 0;

	newAnimation->animationEvents = NULL;
	newAnimation->eventCount = 0;

	frameRate = fClamp(frameRate, 0.1, 1000.0);	
	newAnimation->frameRate = 1.0 / frameRate;

	newAnimation->animationID = i;
	memset(newAnimation->name, 0, MAX_LEN);
	CopyStringSafe(newAnimation->name, animationName, MAX_LEN);

	return newAnimation;
}


int addSoundToAnimation(const char name[], float volume, int channel, Animation *anim)
{
	if (anim == NULL)
	{
		return -1;
	}

	if (anim->animationSounds != NULL)
	{
		SoundMeta *list = anim->animationSounds;
		for (int i = 0; i < anim->soundCount; i++)
		{
			if (strcmp(list[i].soundName, name) == 0 && list[i].channel == channel && fabs(list[i].volume - volume) < 0.01)
			{
				return i;
			}
		}
	}
	
	SoundMeta *newList = realloc(anim->animationSounds, (anim->soundCount + 1) * sizeof(SoundMeta));
	if (newList == NULL)
	{
		return -1;
	}

	anim->animationSounds = newList;

	int index = anim->soundCount;
	anim->soundCount++;

	newList[index].volume = volume;
	newList[index].channel = channel;
	strcpy(newList[index].soundName, name);

	return index;
}


AnimationFrame* addSpriteToAnimation(const char spriteName[], Animation *inputAnimation, SpriteSet *sourceSet)
{
	if (sourceSet == NULL || inputAnimation == NULL || spriteName == NULL)
	{
		return NULL;
	}

	Sprite *currentSprite = getSprite(spriteName, sourceSet);

	if (currentSprite == NULL)
	{
		putConsoleError("Could not find sprite for animation: %s", spriteName);
		currentSprite = EngineSettings.DefaultTexture;
	}
	else if (EngineSettings.DefaultTexture != NULL && strcmp(spriteName, EngineSettings.DefaultTexture->name) == 0)
	{
		currentSprite = EngineSettings.DefaultTexture;
	}

	int newCount = inputAnimation->frameCount + 1;
	AnimationFrame *frameList = realloc(inputAnimation->animationData, sizeof(AnimationFrame) * newCount);

	if (frameList == NULL)
	{
		return NULL;
	}

	inputAnimation->animationData = frameList;
	AnimationFrame *newFrame = &frameList[inputAnimation->frameCount];
	inputAnimation->frameCount++;

	newFrame->frameSprite = currentSprite;
	newFrame->SpriteXOffset = 0;
	newFrame->SpriteYOffset = 0;
	newFrame->rotation = 0.0;
	newFrame->soundIndex = -1;
	newFrame->eventIndex = -1;

	return newFrame;
}


AnimationFrame* addSpriteToAnimationWithAttributes(const char spriteName[], Animation *inputAnimation, SpriteSet *sourceSet, float XOffset, float YOffset, float rotation)
{
	AnimationFrame *createdFrame = addSpriteToAnimation(spriteName, inputAnimation, sourceSet);

	if (createdFrame != NULL)
	{
		createdFrame->SpriteXOffset = XOffset;
		createdFrame->SpriteYOffset = YOffset;
		createdFrame->rotation = rotation;
	}

	return createdFrame;
}


int deleteFirstAnimation(SpriteSet *inputSet)
{
	if (inputSet == NULL || inputSet->Animations == NULL)
	{
		return MISSING_DATA;
	}

	Animation *deleteAnimation = inputSet->Animations;
	inputSet->Animations = deleteAnimation->nextAnimation;
	inputSet->animCount--;

	AnimationFrame *frameList = deleteAnimation->animationData;
	free(frameList);

	if (deleteAnimation->animationSounds != NULL)
	{
		free(deleteAnimation->animationSounds);
	}

	if (deleteAnimation->animationEvents != NULL)
	{
		free(deleteAnimation->animationEvents);
	}

	free(deleteAnimation);

	return LEMON_SUCCESS;
}


int makeNewBackgroundTileMap(TilePlane *input, int gridWidth, int gridHeight)
{
	if (input == NULL)
	{
		return MISSING_DATA;
	}

	if (input->tiles)
	{
		free(input->tiles);
	}

	input->tiles = calloc(gridWidth * gridHeight, 1);

	if (input->tiles == NULL)
	{
		return LEMON_ERROR;
	}

	input->GridWidth = gridWidth;
	input->GridHeight = gridHeight;

	// test
	for (int i = 0; i < input->GridWidth * gridHeight; i++)
	{
		input->tiles[i] = i % 16;
	}

	return LEMON_SUCCESS;
}


int loadTileSetBackground(const char *name, int spriteSet, BackgroundData *bg)
{
	if (bg == NULL)
	{
		return MISSING_DATA;
	}

	char fileName[MAX_LEN] = {0};
	CopyStringSafe(fileName, name, MAX_LEN - 4);
	strcat(fileName, ".txt");

	LemonFile loadedFile;
	bool success = openFile(name, TILESET_FILE, &loadedFile);
	if (!success)
	{
		putConsoleError("Could find %s", name);
		return FILE_NOT_FOUND;
	}

	char arg[MAX_LEN] = {0};

	int width = getNextArgInt(&loadedFile);
	int height = getNextArgInt(&loadedFile);
	TilePlane *tPlane = &bg->tileBG;

	// default; centered
	tPlane->xPos = (-width * tPlane->tileWidth) / 2;
	tPlane->yPos = (-height * tPlane->tileHeight) / 2;


	makeNewBackgroundTileMap(tPlane, width, height);

	if (tPlane->tiles == NULL)
	{
		closeFile(&loadedFile);
		return LEMON_ERROR;
	}


	int size = width * height;
	memset(tPlane->tiles, 0, size);

	int i = 0;

	while (!EndOfFile(&loadedFile) && i < size)
	{
		if (hasNextArgNumber(&loadedFile))
		{
			tPlane->tiles[i] = getNextArgInt(&loadedFile);
			i++;
			continue;
		}
		
		getNextArg(&loadedFile, arg, MAX_LEN);
		StringToLower(arg, MAX_LEN);

		if (!strcmp("copyrow:", arg))
		{
			int startIndex = i - (i % width);
			int rowIndex = width * (getNextArgInt(&loadedFile) - 1);
			int repeat = 1;

			if (hasNextArgNumber(&loadedFile))
			{
			 	repeat = getNextArgInt(&loadedFile) * width;
			}

			if (repeat > size - startIndex || rowIndex >= startIndex)
			{
				continue;
			}

			for (int k = 0; k < repeat; k += width)
			{
				memcpy(tPlane->tiles + startIndex, tPlane->tiles + rowIndex, width);
				startIndex += width;
			}
				
			i = startIndex;
		}
		else if (!strcmp("repeat:", arg))
		{
			Uint8 val = (Uint8)getNextArgInt(&loadedFile);
			int repeat = clamp(getNextArgInt(&loadedFile), 0, size - i);

			memset(tPlane->tiles + i, val, repeat);
			i += repeat;
		}
		else if (!strcmp("fill:", arg))
		{
			Uint8 val = (Uint8)getNextArgInt(&loadedFile);

			memset(tPlane->tiles + i, val, size - i);
			i = size;
		}
		else if (!strcmp("usesprite:", arg))
		{
			getNextArg(&loadedFile, arg, MAX_LEN);

			SwitchBackGroundSpriteByName(arg, spriteSet, bg);
		}
		else if (!strcmp("xpos:", arg))
		{
			tPlane->xPos = getNextArgFloat(&loadedFile);
		}
		else if (!strcmp("ypos:", arg))
		{
			tPlane->yPos = getNextArgFloat(&loadedFile);
		}
		else if (!strcmp("pos:", arg) || !strcmp("position:", arg))
		{
			tPlane->xPos = getNextArgInt(&loadedFile);
			tPlane->yPos = getNextArgInt(&loadedFile);
		}
		else if (arg[0] == '>')
		{
			skipCommentInFile(&loadedFile);
		}
	}

	closeFile(&loadedFile);

	return LEMON_SUCCESS;
}