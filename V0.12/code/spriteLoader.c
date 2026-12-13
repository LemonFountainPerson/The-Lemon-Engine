#include "LemonEngine.h"


int SwitchBackGroundSprite(int spriteID, int desiredSetID, BackgroundData *inputData)
{
	if (spriteID < 0 || desiredSetID < 0)
	{
		return INVALID_DATA;
	}

	SpriteSet *currentSet = getSpriteSet(&inputData->bgSpriteSets, desiredSetID);

	if (currentSet == NULL)
	{
		putConsoleError("No sprite set for Backgrounds found");
		return MISSING_DATA;
	}

	// Find correct sprite from sprite set
	if (spriteID - 1 >= currentSet->spriteCount)
	{
		putConsoleError("Sprite ID %d not within Backgrounds sprite set!", spriteID);
		return MISSING_DATA;
	}

	inputData->BackgroundSpriteBuffer = &currentSet->spriteSet[spriteID - 1];

	return LEMON_SUCCESS;
}


int SwitchBackGroundSpriteByName(const char spriteName[], int desiredSetID, BackgroundData *inputData)
{
	SpriteSet *currentSet = getSpriteSet(&inputData->bgSpriteSets, desiredSetID);

	if (currentSet == NULL)
	{
		putConsoleError("Could not find set ID %d from backgrounds", desiredSetID);
		return MISSING_DATA;
	}

	Sprite *spriteList = currentSet->spriteSet;
	int count = 0;

	while (count < currentSet->spriteCount && strcmp(spriteList[count].name, spriteName) != 0)
	{
		count++;
	}

	if (count >= currentSet->spriteCount)
	{
		putConsoleError("Could not find sprite '%s' for Background set %d", spriteName, desiredSetID);
		return MISSING_DATA;
	}


	inputData->BackgroundSpriteBuffer = &spriteList[count];
	
	return LEMON_SUCCESS;
}


void InitialiseSpriteSetList(SpriteSetList *input)
{
	if (input == NULL)
	{
		return;
	}

	input->start = NULL;
	input->SpriteSetCount = 0;

	return;
}

SpriteSet* getSpriteSet(SpriteSetList *setList, int desiredSetID)
{
	if (setList == NULL || setList->start == NULL)
	{
		return NULL;
	}

	SpriteSet *search = setList->start;

	while (search != NULL)
	{
		if (search->setID == desiredSetID)
		{
			return search;
		}

		if (search->copies != NULL)
		{
			for (int i = 0; i < search->copyCount; i++)
			{
				if (search->copies[i] == desiredSetID)
				{
					return search;
				}

				i++;
			}
		}

		search = search->nextSet;
	}

	return NULL;
}

SpriteSet* getSpriteSetFromDisplayData(DisplayData *input, int desiredSetID)
{
	if (input == NULL || input->spriteSet == NULL || desiredSetID < 1)
	{
		return NULL;
	}

	SpriteSet *search = input->spriteSet;

	if (desiredSetID == search->setID)
	{
		return search;
	}

	const bool larger = desiredSetID > search->setID;

	while (search != NULL)
	{
		if (search->copies != NULL)
		{
			for (int i = 0; i < search->copyCount; i++)
			{
				if (search->copies[i] == desiredSetID)
				{
					return search;
				}

				i++;
			}
		}

		if (larger)
		{	
			search = search->nextSet;
		}
		else
		{
			search = search->prevSet;
		}
	}

	return NULL;
}


SpriteSet* createNewSpriteSet(SpriteSetList *setList, int desiredSetID)
{
	if (setList == NULL)
	{
		return NULL;
	}

	SpriteSet *newSet = malloc(sizeof(SpriteSet));

	if (newSet == NULL)
	{
		putConsoleError("Could not allocate memory for new sprite set! %d", desiredSetID);
		return NULL;
	}

	SpriteSet *current = setList->start;

	if (current != NULL)
	{
		while (current->prevSet != NULL)
		{
			current = current->prevSet;
		}

		while (current->nextSet != NULL && current->setID < desiredSetID)
		{
			current = current->nextSet;
		}

		if (current->setID < desiredSetID)
		{
			newSet->nextSet = current->nextSet;
			newSet->prevSet = current;

			current->nextSet = newSet;
		}
		else
		{
			newSet->nextSet = current;
			newSet->prevSet = current->prevSet;

			if (current->prevSet != NULL)
			{
				current->prevSet->nextSet = newSet;
			}
			
			current->prevSet = newSet;
		}
	}
	else
	{
		newSet->nextSet = NULL;
		newSet->prevSet = NULL;
	}

	if (newSet->prevSet == NULL)
	{
		setList->start = newSet;
	}

	setList->SpriteSetCount++;
		
	// initialise new set
	newSet->setID = desiredSetID;
	newSet->spriteCount = 0;
	newSet->animCount = 0;
	newSet->spriteSet = NULL;
	newSet->Animations = NULL;
	newSet->copies = NULL;
	newSet->copyCount = 0;
	newSet->useCount = 0;
	
	if (DebugSettings.showSpriteset)
	{
		putConsoleTS("Creating new spriteset with ID: %d (%s)", desiredSetID, getObjectIDName(desiredSetID));
	}

	return newSet;
}


int loadSpriteFromPath(Sprite *inputSprite, const char inputPath[])
{
	if (inputPath == NULL || inputSprite == NULL)
	{
		return MISSING_DATA;
	}

	char path[PATH_MAX_LEN] = {0};

	int length = LemonStrncpy(path, SPRITE_ROOT, PATH_MAX_LEN);	
	length += LemonStrncpy(path + length, inputPath, PATH_MAX_LEN - length);

	if (length < PATH_MAX_LEN - 4 && !pathHasExtension(path, length))
	{
		strcpy(path + length, ".png");
	}

	inputSprite->texture = IMG_LoadTexture(ScreenData.Renderer, path);

	int result = LEMON_SUCCESS;

	if (inputSprite->texture == NULL)
	{
		// couldn't find any file
		result = FILE_NOT_FOUND;
		putConsoleError("Image load failed! %s", path);

		strcpy(path + strlen(SPRITE_ROOT), DEFAULT_TEXTURE);

		inputSprite->texture = IMG_LoadTexture(ScreenData.Renderer, path);

		if (inputSprite->texture == NULL)
		{
			putConsoleError("Object Sprite data missing. Is the default texture missing?");

			return LEMON_ERROR;
		}
	}

	//printf("\nloaded Sprite %s", path);

	inputSprite->width = inputSprite->texture->w;
	inputSprite->height = inputSprite->texture->h;

	if (inputSprite->width * inputSprite->height > 90000000)	// just in case
	{
		putConsoleError("Object Sprite too large.");
		SDL_DestroyTexture(inputSprite->texture);
		inputSprite->texture = NULL;

		return LEMON_ERROR;
	}

	SDL_SetTextureScaleMode(inputSprite->texture, DEFAULT_SCALEMODE);

	return result;
}

Sprite* loadSpriteIntoSpriteSet(const char path[], SpriteSet *inputSet, RenderMode renderMode)
{
	if (inputSet == NULL || path == NULL)
	{
		return NULL;
	}

	if (getSpriteIndex(path, inputSet) != -1)
	{
		return NULL;
	}

	if (inputSet->spriteCount < 0)
	{
		inputSet->spriteCount = 0;
	}

	Sprite textureContainer = {0};
	if (loadSpriteFromPath(&textureContainer, path) != LEMON_SUCCESS)
	{
		putConsoleError("Could not load sprite! (%s)", path);
		return NULL;
	}

	Sprite *newList = realloc(inputSet->spriteSet, sizeof(Sprite) * (inputSet->spriteCount + 1));
	if (newList == NULL)
	{
		SDL_DestroyTexture(textureContainer.texture);
		return NULL;
	}

	inputSet->spriteSet = newList;

	Sprite *newSprite = &newList[inputSet->spriteCount];
	inputSet->spriteCount++;

	newSprite->spriteID = inputSet->spriteCount;
	newSprite->texture = textureContainer.texture;
	newSprite->width = textureContainer.width;
	newSprite->height = textureContainer.height;
	newSprite->RenderMode = renderMode;

	char buffer[SPRITE_NAME_LENGTH] = {0};
	removeFileExtension(buffer, path, SPRITE_NAME_LENGTH);

	strcpy(newSprite->name, buffer);

	return newSprite;
}

// used to load a sprite outside of a spriteset
Sprite* createSprite(const char path[], RenderMode renderMode)
{
	if (path == NULL)
	{
		return NULL;
	}


	Sprite *newSprite = malloc(sizeof(Sprite));

	if (newSprite == NULL)
	{
		putConsoleError("Could not allocate memory for new sprite! (%s)", path);
		return NULL;
	}

	newSprite->texture = NULL;
	newSprite->width = 0;
	newSprite->height = 0;

	if (loadSpriteFromPath(newSprite, path) != LEMON_SUCCESS)
	{
		putConsoleError("Could not load sprite! (%s)", path);
		return NULL;
	}


	// Assign sprite values
	char buffer[SPRITE_NAME_LENGTH] = {0};
	removeFileExtension(buffer, path, SPRITE_NAME_LENGTH);

	strcpy(newSprite->name, buffer);

	newSprite->RenderMode = renderMode;
	newSprite->spriteID = 0;


	return newSprite;
}

int removeFileExtension(char input[], const char fileName[], int capacity)	// fileName is assumed to be of a size >= to input
{
	if (fileName == NULL || input == NULL)
	{
		return MISSING_DATA;
	}

	int length = strlen(fileName);
	int index = length - 2;
	while (index > 0 && fileName[index - 1] != '\\' && fileName[index - 1] != '/')
	{
		index--;
	}

	int destIndex = 0;
	while (index < length && fileName[index] != '.' && destIndex < capacity - 1)
	{
		input[destIndex] = fileName[index];
		index++;
		destIndex++;
	}

	input[destIndex] = '\0';

	return LEMON_SUCCESS;
}

Sprite* getSprite(const char spriteName[], SpriteSet *currentSet)
{
	if (currentSet == NULL || spriteName == NULL)
	{
		return NULL;
	}

	// Find correct sprite from sprite set
	Sprite *list = currentSet->spriteSet;
	int i = 0;

	while (i < currentSet->spriteCount && strcmp(list[i].name, spriteName) != 0)
	{
		i++;
	}

	if (i >= currentSet->spriteCount)
	{
		return NULL;
	}

	return &list[i];
}


int getSpriteIndex(const char spriteName[], SpriteSet *currentSet)
{
	if (currentSet == NULL || currentSet->spriteSet == NULL || spriteName == NULL)
	{
		return -1;
	}

	// Find correct sprite from sprite set
	Sprite *list = currentSet->spriteSet;
	int i = 0;

	while (i < currentSet->spriteCount && strcmp(list[i].name, spriteName) != 0)
	{
		i++;
	}


	if (i >= currentSet->spriteCount)
	{
		return -1;
	}

	return i;
}


int SwitchSprite(int spriteID, int spriteSet, DisplayData *inputData)
{
	if (inputData == NULL)
	{
		return MISSING_DATA;
	}

	if (inputData->spriteSet == NULL || spriteID < 1)
	{
		inputData->spriteBuffer = EngineSettings.DefaultTexture;
		inputData->currentSprite = -1;

		return MISSING_DATA;
	}

	if (spriteSet == USE_CURRENT_SPRITESET)
	{
		spriteSet = inputData->spriteSet->setID;
	}

	if (inputData->spriteSet->setID == spriteSet && inputData->spriteBuffer != NULL && inputData->spriteBuffer->spriteID == spriteID)
	{
		inputData->currentSprite = spriteID;
		return EXECUTION_UNNECESSARY;
	}

	// Find correct sprite set
	SpriteSet *currentSet = getSpriteSetFromDisplayData(inputData, spriteSet);
	if (currentSet == NULL)
	{
		putConsoleError("Couldn't find sprite set %d", spriteSet);
		return MISSING_DATA;
	}

	// Find correct sprite from sprite set
	Sprite *spriteList = currentSet->spriteSet;

	if (spriteID - 1 >= currentSet->spriteCount || spriteList[spriteID - 1].spriteID != spriteID)
	{
		if (spriteID != 1)
		{
			putConsoleError("Could not find sprite %d from sprite set %d", spriteID, spriteSet);
		}

		// Switch to Default if it exists
		inputData->spriteBuffer = EngineSettings.DefaultTexture;
		inputData->currentSprite = -1;

		return MISSING_DATA;
	}

	inputData->spriteBuffer = &spriteList[spriteID - 1];
	inputData->currentSprite = spriteID;
	inputData->spriteSet = currentSet;

	return LEMON_SUCCESS;
}


int SwitchSpriteByName(const char spriteName[], int spriteSet, DisplayData *inputData)
{
	if (inputData == NULL || spriteName == NULL)
	{
		return MISSING_DATA;
	}

	if (strlen(spriteName) >= PATH_MAX_LEN || spriteName[0] == '\0')
	{
		return INVALID_DATA;
	}

	if (inputData->spriteSet == NULL)
	{
		inputData->spriteBuffer = EngineSettings.DefaultTexture;
		inputData->currentSprite = -1;

		return MISSING_DATA;
	}

	if (spriteSet == USE_CURRENT_SPRITESET)
	{
		spriteSet = inputData->spriteSet->setID;
	}

	if (inputData->spriteSet->setID == spriteSet && inputData->spriteBuffer != NULL && strcmp(inputData->spriteBuffer->name, spriteName) == 0)
	{
		inputData->currentSprite = inputData->spriteBuffer->spriteID;
		return EXECUTION_UNNECESSARY;
	}


	// Find correct sprite set
	SpriteSet *currentSet = getSpriteSetFromDisplayData(inputData, spriteSet);

	if (currentSet == NULL)
	{
		putConsoleError("Couldn't find sprite set %d", spriteSet);
		return MISSING_DATA;
	}
	

	// Find correct sprite from sprite set
	Sprite *currentSprite = getSprite(spriteName, currentSet);
	
	if (currentSprite == NULL)
	{
		// Switch to Default if it exists
		putConsoleError("Could not find sprite '%s' from sprite set %d", spriteName, spriteSet);

		inputData->spriteBuffer = EngineSettings.DefaultTexture;
		inputData->currentSprite = -1;
		
		return MISSING_DATA;
	}

	inputData->spriteBuffer = currentSprite;
	inputData->currentSprite = currentSprite->spriteID;
	inputData->spriteSet = currentSet;

	return LEMON_SUCCESS;
}



int compareFileNames(const char firstInput[], const char secondInput[])
{
	if (firstInput == NULL || secondInput == NULL)
	{
		return MISSING_DATA;
	}

	char firstStr[PATH_MAX_LEN] = {0};
	char secondStr[PATH_MAX_LEN] = {0};

	removeFileExtension(firstStr, firstInput, PATH_MAX_LEN);
	removeFileExtension(secondStr, secondInput, PATH_MAX_LEN);

	return strcmp(firstStr, secondStr);
}



Sprite* loadObjectSprite(const char spriteName[], SpriteSet *inputSet, RenderMode renderMode)
{
	if (spriteName == NULL || inputSet == NULL)
	{
		return NULL;
	}

	if (inputSet->setID == PARTICLE)
	{
		char path[PATH_MAX_LEN] = "Particles/";
		strcat(path, spriteName);
		return loadSpriteIntoSpriteSet(path, inputSet, renderMode);
	}
	else if (inputSet->setID == PLAYER_OBJECT)
	{
		char path[PATH_MAX_LEN] = "Player/";
		strcat(path, spriteName);

		return loadSpriteIntoSpriteSet(path, inputSet, renderMode);
	}
	else
	{
		char path[PATH_MAX_LEN] = "Objects/";
		strcat(path, spriteName);

		return loadSpriteIntoSpriteSet(path, inputSet, renderMode);
	}
}


// only should be used for sprites allocated without a spriteset
int deleteSprite(Sprite *input)
{
	if (input == NULL)
	{
		return MISSING_DATA;
	}

	SDL_DestroyTexture(input->texture);

	free(input);

	return LEMON_SUCCESS;
}


int deleteSpriteSet(SpriteSet *inputSet, SpriteSetList *setList)
{
	if (inputSet == NULL)
	{
		return MISSING_DATA;
	}

	if (DebugSettings.showSpriteset)
	{
		putConsoleTS("Deleting spriteset with ID: %d (%s)", inputSet->setID, getObjectIDName(inputSet->setID));
	}

	Sprite *spriteList = inputSet->spriteSet;
	if (spriteList != NULL)
	{
		for (int i = 0; i < inputSet->spriteCount; i++)
		{
			SDL_DestroyTexture(spriteList[i].texture);
		}

		free(spriteList);
	}

	int check = 0;
	while (inputSet->Animations != NULL && check < 9999)
	{
		check++;
		deleteFirstAnimation(inputSet);
	}


	SpriteSet *prevSet = inputSet->prevSet;
	SpriteSet *nextSet = inputSet->nextSet;

	if (nextSet != NULL)
	{
		nextSet->prevSet = prevSet;
	}

	if (prevSet != NULL)
	{
		prevSet->nextSet = nextSet;
	}
	else if (setList != NULL)
	{
		setList->start = nextSet;
	}

	setList->SpriteSetCount--;

	free(inputSet);

	return LEMON_SUCCESS;
}

int deleteAllSpriteSets(SpriteSetList *setList)
{
	int i = 0;

	while (setList->start != NULL && i < 9999)
	{
		deleteSpriteSet(setList->start, setList);
		i++;
	}

	return LEMON_SUCCESS;
}


bool SpriteSetNotBeingUsed(SpriteSet *input)
{
	return input->useCount == 0;
}

int deleteExcessSpriteSets(ObjectManager *ObjectList, int numberToKeep)
{
	if (ObjectList == NULL || ObjectList->spriteSets.start == NULL)
	{
		return MISSING_DATA;
	}

	SpriteSetList *setList = &ObjectList->spriteSets;
	SpriteSet *currentSet = setList->start;
	int i = 0;

	while (currentSet->nextSet != NULL && i < numberToKeep)
	{
		currentSet = currentSet->nextSet;
		i++;
	}
	
	SpriteSet *delete = currentSet;
	while (currentSet != NULL && i < 9999)
	{
		i++;
		delete = currentSet;
		currentSet = currentSet->nextSet;
		
		if (delete->useCount < 1)
		{
			deleteSpriteSet(delete, setList);
		}
	}

	return LEMON_SUCCESS;
}


RenderMode GetRenderMode(const char string[])
{
	if (string == NULL || strlen(string) >= MAX_LEN)
	{
		return UNDEFINED_RENDERMODE;
	}

	if (strcmp(string, "TILE") == 0)
	{
		return TILE;
	}
	else if (strcmp(string, "SINGLE") == 0)
	{
		return SINGLE;
	}
	else if (strcmp(string, "SCALE") == 0)
	{
		return SCALE;
	}
	else if (strcmp(string, "STATIC_BACKGROUND") == 0)
	{
		return STATIC_BACKGROUND;
	}
	else if (strcmp(string, "SINGLE_BACKGROUND") == 0)
	{
		return SINGLE_BACKGROUND;
	}
	else if (strcmp(string, "TILEPLANE_BACKGROUND") == 0)
	{
		return TILEPLANE_BACKGROUND;
	}
	else if (strcmp(string, "TILE_BACKGROUND") == 0)
	{
		return TILE_BACKGROUND;
	}
	else 
	{
		return UNDEFINED_RENDERMODE;
	}
}

const char* GetRenderModeName(RenderMode input)
{
	switch (input)
	{
	case SINGLE:
		return "SINGLE";

	case TILE:
		return "TILE";

	case SCALE:
		return "SCALE";

	case STATIC_BACKGROUND:
		return "STATIC_BACKGROUND";

	case SINGLE_BACKGROUND:
		return "STATIC_BACKGROUND";

	case TILEPLANE_BACKGROUND:
		return "TILEPLANE_BACKGROUND";

	case TILE_BACKGROUND:
		return "TILE_BACKGROUND";

	case DEFAULT_TO_SPRITE:
		return "DEFAULT_TO_SPRITE";

	case DO_NOT_RENDER:
		return "DO_NOT_RENDER";

	default:
		return "UNDEFINED_RENDERMODE";
	}
}