#include "LemonEngine.h"


Object* AddObject(World *GameWorld, int objectID, float xPos, float yPos, int arg1, int arg2, int arg3)
{
	if (GameWorld == NULL)
	{
		return NULL;
	}

	Object *newObject = getNewObject(objectID, &GameWorld->ObjectList);
	
	if (newObject == NULL)
	{
		return NULL;
	}

	newObject->ObjectBox.xPos = xPos;
	newObject->ObjectBox.yPos = yPos;

	InitialiseObject(newObject, arg1, arg2, arg3, GameWorld);
	
	return newObject;
}

void InitialiseObject(Object *newObject, int arg1, int arg2, int arg3, World *GameWorld)
{
	ObjectManager *ObjectList = &GameWorld->ObjectList;
	PhysicsBox *newBox = getBox(newObject);
	float xPos = newBox->xPos;
	float yPos = newBox->yPos;
	newObject->arg1 = arg1;
	newObject->arg2 = arg2;
	newObject->arg3 = arg3;
	
	// Set Object parameters
	switch (newObject->ObjectID)
	{
	case HITBOX_OBJ:
		setRenderModeOverride(newObject, DO_NOT_RENDER);
		break;

	case PROJECTILE:		
		newBox->forwardVelocity = 20.0;
		GoToObject(newObject, newObject->Parent);
		newBox->solid = BODY;
		newBox->shape = CIRCLE;

		Rectangle2D hurtBox = {0, 0, 12, 12};
		HurtBox *bulletHurtBox = addHurtBox(newObject, newObject->Parent, arg1, arg2, true, false, hurtBox, GameWorld);
		if (bulletHurtBox != NULL)
		{
			bulletHurtBox->knockBack = 12.0;
		 	bulletHurtBox->impactParticle = SPARKLE;
		}
		break;


	case PLAYER_OBJECT:
		InitialisePlayerObject(newObject, GameWorld);
		break;

	case LEVEL_DOOR:
		newBox->solid = JUMP_THROUGH;
		newBox->xSize = X_TILESCALE * 2;
		newBox->ySize = Y_TILESCALE * 3;
		break;

	case DOOR:
		newBox->solid = JUMP_THROUGH;
		newBox->xSize = X_TILESCALE * 2;
		newBox->ySize = Y_TILESCALE * 3;

		if (newObject->Parent == NULL)
		{
			newObject->Parent = AddObjectWithParent(GameWorld, newObject, DOOR, (float)arg1, (float)arg2, (int)xPos, (int)yPos, 0);
		}
		
	break;

	case SOLID_BLOCK:
		snapPositionToTileGrid(newObject);

		if (arg1 < 1 || arg2 < 1)
		{
			arg1 = 1;
			arg2 = 1;
		}
		
		newBox->xSize = arg1 * X_TILESCALE;
		newBox->ySize = arg2 * Y_TILESCALE;
		newBox->solid = SOLID;
		newObject->State = STATIC_STATE;
		addTileMap(newObject, 32, 32, 32, GameWorld);
		
		if (arg3 >= 0)
		{
			switchObjectSprite(arg3, newObject);
		}
		else
		{
			setRenderModeOverride(newObject, DO_NOT_RENDER);
		}
		break;


	case FLAT_SLOPE_FLOOR:
	//Angle: Y = (X * ySize/xSize)
	//Angle: X = (Y / (ySize/xSize))
		snapPositionToTileGrid(newObject);
		newBox->shape = FLAT_SLOPE;
		newBox->solid = SOLID;
		newObject->State = STATIC_STATE;
		newBox->xSize = arg1;
		newBox->ySize = arg2;

		// switch out for higher resolution sprites if size is bigger
		if (arg1 + arg2 > 256)
		{
			switchObjectSprite(3, newObject);
		}
		else if (arg1 + arg2 > 128)
		{
			switchObjectSprite(2, newObject);
		}
		break;


	case JUMP_THRU_BLOCK:
		snapPositionToTileGrid(newObject);
		newBox->solid = JUMP_THROUGH;
		newBox->xSize = arg1 * X_TILESCALE;
		newBox->ySize = arg2 * Y_TILESCALE;
		newObject->State = STATIC_STATE;
		break;

	case COIN:
	// Coin
		newObject->arg1 = arg1;
		newObject->arg2 = arg2;
		newObject->arg3 = 1;
		PlayObjectAnimation("Coin_Spin", newObject);
		SetAnimationLoopCount(0, &newObject->ObjectDisplay);
		snapPositionToTileGrid(newObject);
		break;

	
	case SPRING:
	// spring
		newObject->arg1 = arg1;
		SetObjectDirection(newObject, (DEFAULT_DIRECTION + (double)arg2));
		snapPositionToTileGrid(newObject);
		break;


	case VERTICAL_GATE:
	case HORIZONTAL_GATE:
		newBox->flag = IGNORE_SOLID;
		newBox->solid = SOLID;
		newObject->arg3 = yPos;
		newObject->Action = IDLE;
		if (newObject->ObjectID == VERTICAL_GATE)
		{
			newBox->xSize = 2 * X_TILESCALE;
			newBox->ySize = 4 * Y_TILESCALE;
		}
		else
		{
			newBox->xSize = 4 * X_TILESCALE;
			newBox->ySize = 2 * Y_TILESCALE;
		}
		
		addPhysics(newObject, false, GameWorld);
		snapPositionToTileGrid(newObject);
		SwitchSpriteByName("Measure32px", USE_CURRENT_SPRITESET, &newObject->ObjectDisplay);
		break;


	case GATE_SWITCH:
	case GATE_SWITCH_TIMED:
	// switch for gate - arg1 is gate ID, arg2 denotes type of switch (0 = or switch, 1 = and switch) 
		if (newObject->ObjectID == GATE_SWITCH)
		{
			newObject->Action = arg3;
		}
		
		snapPositionToTileGrid(newObject);

		toggleGateSwitch(newObject, GameWorld);
		break;


	case MOVING_PLATFORM_VER:
	case MOVING_PLATFORM_HOR:
		InitialiseMovingPlatform(newObject, arg1, arg2, arg3, GameWorld);
		break;


	case PARTICLE:
		// Do not modify! (Unless you wish to alter rendermode)
		InitialiseParticle(newObject, arg1, arg2, GameWorld);
		break;


	case LEVEL_FLAG_OBJ:
	// Like particles, arg1 defines the subtype of the level flag object
		InitialiseLevelFlag(newObject, ObjectList);
		break;


	case UI_TEXT:
		InitialiseUIText(newObject, GameWorld);
		break;


	case UI_ELEMENT:
		InitialiseUIElement(newObject, GameWorld);
		break;


	case BASIC_ENEMY:
		newBox->solid = BODY;
		newBox->forwardVelocity = 3.0;
		newBox->xSize = 40;
		newBox->ySize = 60;
		Rectangle2D hitbox = {0, -14, 32, 32};
		addObjectHealthWithHitbox(newObject, 1000, GROUP_HOSTILE, hitbox, GameWorld);
		addPhysics(newObject, true, GameWorld);
		break;


	case PUSHABLE_BOX:
		newBox->solid = PUSHABLE_SOLID;
		newBox->xSize = arg1;
		newBox->ySize = arg2;
		addPhysics(newObject, true, GameWorld);
		break;


	default:
		#ifdef LEMON_USE_CUSTOM_CALLBACKS
		InitialiseCustomObject(newObject, GameWorld);
		#endif
		break;
	}

	newBox->prevXPos = newBox->xPos;
	newBox->prevYPos = newBox->yPos;

	UpdateObjectDisplay(newObject, 0.0, GameWorld);

	if (newObject->State == STATIC_STATE)
	{
		AddObjectToBSPTree(newObject, &ObjectList->staticGeometry);
	}

	return;
}

Object* AddNamedObject(World *GameWorld, const char name[], int objectID, float xPos, float yPos)
{
	if (name == NULL || strlen(name) >= OBJECT_NAME_LENGTH)
	{
		return NULL;
	}

	Object *newObject = getNewObject(objectID, &GameWorld->ObjectList);

	if (newObject == NULL)
	{
		return NULL;
	}

	newObject->ObjectBox.xPos = xPos;
	newObject->ObjectBox.yPos = yPos;

	strcpy(newObject->name, name);

	InitialiseObject(newObject, 0, 0, 0, GameWorld);

	return newObject;
}

Object* AddObjectWithParent(World *GameWorld, Object *ParentObject, int objectID, float xPos, float yPos, int arg1, int arg2, int arg3)
{
	Object *newObject = getNewObject(objectID, &GameWorld->ObjectList);

	if (newObject == NULL)
	{
		return NULL;
	}

	newObject->Parent = ParentObject;

	newObject->ObjectBox.xPos = xPos;
	newObject->ObjectBox.yPos = yPos;
	
	InitialiseObject(newObject, arg1, arg2, arg3, GameWorld);

	UpdateParentChildLink(newObject);

	return newObject;
}

Object* AddParticle(World *GameWorld, ParticleSubType animation, float xPos, float yPos, int particleLifeTime)
{
	return AddObject(GameWorld, PARTICLE, xPos, yPos, animation, particleLifeTime, 0);
}

Object* AddParticleOnObject(World *GameWorld, ParticleSubType animation, Object *input, float xPos, float yPos, int particleLifeTime)
{
	Object *particle = AddObject(GameWorld, PARTICLE, 0.0, 0.0, animation, particleLifeTime, 0);

	if (particle != NULL)
	{
		GoToObject(particle, input);
		particle->ObjectBox.xPos += xPos;
		particle->ObjectBox.yPos += yPos;
		ResetPreviousPosition(particle);
	}

	return particle;
}

Object* cloneObject(Object *input, World *GameWorld)
{
	if (input == NULL)
	{
		return NULL;
	}

	Object *newObject = AddObject(GameWorld, input->ObjectID, 0, 0, 0, 0, 0);

	if (newObject == NULL)
	{
		return NULL;
	}


	memcpy(getBox(newObject), getBox(input), sizeof(PhysicsBox));

	newObject->Action = input->Action;
	newObject->arg1 = input->arg1;
	newObject->arg2 = input->arg2;
	newObject->arg3 = input->arg3;
	newObject->arg4 = input->arg4;
	newObject->Parent = input->Parent;
	newObject->ParentLink = input->ParentLink;
	newObject->State = input->State;
	SetObjectName(newObject, "Clone");

	return newObject;
}


Object* getNewObject(ObjectType objectID, ObjectManager *ObjectList)
{
	if (ObjectList == NULL || ObjectList->availableSlots == NULL)
	{
		return NULL;
	}

	if (objectID >= OBJECT_TYPE_COUNT || objectID < LEVEL_FLAG_OBJ)
	{
		putConsole("\nThis object is not defined! Type: %d", objectID);
		return NULL;
	}

	// find new slot
	Object *newObject = ObjectList->availableSlots;
	ObjectList->availableSlots = newObject->nextObject;

	if (ObjectList->availableSlots != NULL)
	{
		ObjectList->availableSlots->prevObject = NULL;
	}

	newObject->nextObject = NULL;

	InitialiseGenericObject(newObject, objectID, ObjectList);

	return newObject;
}

int InitialiseGenericObject(Object *inputObject, ObjectType objectID, ObjectManager *ObjectList)
{
	if (inputObject == NULL || ObjectList == NULL)
	{
		return MISSING_DATA;
	}

	Object *currentObject = ObjectList->lastObject;

	if (currentObject != NULL)
	{
		inputObject->prevObject = currentObject;
		currentObject->nextObject = inputObject;
	}
	else
	{
		inputObject->prevObject = NULL;
		ObjectList->firstObject = inputObject;
	}

	inputObject->nextObject = NULL;

	ObjectList->lastObject = inputObject;
	ObjectList->objectCount++;

	// initialise data
	resetPhysicsBox(getBox(inputObject));

	DisplayData *display = getDisplay(inputObject);
	resetDisplayData(display);
	display->spriteSet = loadSpriteSet(ObjectList, objectID);
	
	
	inputObject->Parent = NULL;
	inputObject->ParentLink = DEFAULT_LINK;
	inputObject->reserved = RFLAG_DEFAULT;
	inputObject->name[0] = '\0';
	inputObject->ObjectID = objectID;
	inputObject->State = DEFAULT_STATE;
	inputObject->Action = IDLE;
	inputObject->arg1 = 0;
	inputObject->arg2 = 0;
	inputObject->arg3 = 0;
	inputObject->arg4 = 0;

	inputObject->instanceNumber++;	// counts how many times this slot was used

	// Debug
	//putConsoleTS("Created object ---- ID: %d (%s) ", objectID, getObjectIDName(objectID));

	return LEMON_SUCCESS;
}

void clearObjectData(Object *input)
{
	if (input == NULL)
	{
		return;
	}

	PhysicsBox *box = getBox(input);

	resetPhysicsBox(box);
	resetDisplayData(getDisplay(input));

	memset(input->name, 0, OBJECT_NAME_LENGTH);
	input->ObjectID = 0;
	input->Action = IDLE;
	input->reserved = RFLAG_DEFAULT;
	input->Parent = NULL;
	input->ParentLink = 0;
	input->nextObject = NULL;
	input->prevObject = NULL;

	input->State = EMPTY_OBJECT;

	return;
}


SpriteSet* loadSpriteSet(ObjectManager *ObjectList, int ObjectID)
{
	if (ObjectID <= LEVEL_FLAG_OBJ || ObjectID >= OBJECT_TYPE_COUNT)
	{
		return NULL;
	}

	// Check for pre-existing spriteset
	SpriteSet *newSet = getSpriteSet(&ObjectList->spriteSets, ObjectID);

	if (newSet != NULL)
	{
		return newSet;
	}

	// Fill sprite set with sprites/animations	
	newSet = loadSpriteSetFromFile(getObjectIDName(ObjectID), &ObjectList->spriteSets, ObjectID);

	// No such file exists, initialise with empty spriteset
	if (newSet == NULL)
	{
		newSet = createNewSpriteSet(&ObjectList->spriteSets, ObjectID);
	}

	newSet->useCount++;

	return newSet;
} 


int SetObjectName(Object *inputObject, const char name[])
{
	if (name == NULL || inputObject == NULL)
	{
		return MISSING_DATA;
	}

	int length = strlen(name);
	if (length >= OBJECT_NAME_LENGTH)
	{
		return INVALID_DATA;
	}


	strcpy(inputObject->name, name);

	return LEMON_SUCCESS;
}

Object* FindObject(const char name[], World *GameWorld)
{
	if (name == NULL || strlen(name) >= OBJECT_NAME_LENGTH)
	{
		return NULL;
	}

	Object *currentObj = GameWorld->ObjectList.firstObject;

	while (currentObj != NULL)
	{
		if (currentObj->name[0] != '\0' && StringEquals(currentObj->name, name))
		{
			return currentObj;
		}

		currentObj = currentObj->nextObject;
	}

	return currentObj;
}


Object* GetObjectWithIndex(int index, World *GameWorld)
{
	if (GameWorld == NULL || index < 0 || index >= MAX_OBJECTS)
	{
		return NULL;
	}

	return &GameWorld->ObjectList.Objects[index];
}


void InitialiseObjectCache(ObjectReferenceCache *input, const char name[])
{
	if (input == NULL)
	{
		return;
	}

	ClearObjectReference(&input->cache);
	LemonStrncpy(input->name, name, OBJECT_NAME_LENGTH);

	return;
}

Object* FindObjectWithCache(ObjectReferenceCache *input, World *GameWorld)
{
	if (ObjectDeleted(input->cache))
	{
		Object *found = FindObject(input->name, GameWorld);
		SetObjectReference(&input->cache, found);

		return found;
	}
	else
	{
		return GetObject(input->cache);
	}
}


int snapPositionToTileGrid(Object *input)
{
	if (input == NULL)
	{
		return MISSING_DATA;
	}

	PhysicsBox *myBox = getBox(input);

	float xPos = myBox->xPos;
	float yPos = myBox->yPos;
	
	myBox->xPos = (floor(xPos) - fmodf(xPos, X_TILESCALE));
	myBox->yPos = (floor(yPos) - fmodf(yPos, Y_TILESCALE));
	
	return LEMON_SUCCESS;
}


// unused
PhysicsBox* createPhysicsBox(SolidType inputSolid)
{
	PhysicsBox *newRect = malloc(sizeof(PhysicsBox));

	if (newRect == NULL)
	{
		return NULL;
	}

	resetPhysicsBox(newRect);
	newRect->solid = inputSolid;

	return newRect;
}


int resetPhysicsBox(PhysicsBox *input)
{
	if (input == NULL)
	{
		return MISSING_DATA;
	}

	input->xPos = 0.0;
	input->yPos = 0.0;
	input->prevXPos = 0.0;
	input->prevYPos = 0.0;
	input->xSize = X_TILESCALE;
	input->ySize = Y_TILESCALE;
	input->xFlip = 1;
	input->yFlip = 1;
	input->direction = DEFAULT_DIRECTION;

	input->shape = RECTANGLE;
	input->solid = UNSOLID;
	input->flag = DEFAULT_SOLIDFLAG;
	input->collideLayer = MIDDLEGROUND;
	input->xVelocity = 0.0;
	input->yVelocity = 0.0;
	input->PhysicsXVelocity = 0.0;
	input->PhysicsYVelocity = 0.0;
	input->parentXOffset = 0.0;
	input->parentYOffset = 0.0;
	input->forwardVelocity = 0.0;
	input->crouch = false;

	return LEMON_SUCCESS;
}

PhysicsBox* getBox(Object *input)
{
	return &input->ObjectBox;
}

bool setCollideLayer(Object *input, Layer newLayer)
{
	if (input == NULL)
	{
		return false;
	}

	input->ObjectBox.collideLayer = newLayer;

	return true;
}

// unused
DisplayData* createDisplayData(RenderMode startRenderMode)
{
	DisplayData *newDisplay = malloc(sizeof(DisplayData));

	if (newDisplay == NULL)
	{
		return NULL;
	}

	resetDisplayData(newDisplay);
	newDisplay->RenderModeOverride = startRenderMode;

	return newDisplay;
}


int resetDisplayData(DisplayData *input)
{
	if (input == NULL)
	{
		return MISSING_DATA;
	}

	input->currentSprite = 1;
	input->spriteBuffer = NULL;
	input->spriteSet = NULL;
	input->RenderModeOverride = DEFAULT_TO_SPRITE;
	input->animationSpeed = 1.0;

	input->size = 1.0;
	input->rotateMode = NORMAL_ROTATION;
	input->spriteXOffset = 0.0;
	input->spriteYOffset = 0.0;
	input->pixelXOffset = 0;
	input->pixelYOffset = 0;

	input->currentAnimation = 0;
	input->currentFrame = 0;
	input->frameBuffer = NULL;
	input->animationBuffer = NULL;
	input->animationTick = 0.0;
	input->animationLoopCount = 0;
	input->transparency = 0.0;
	input->hidden = false;
	input->layer = MIDDLEGROUND;

	return LEMON_SUCCESS;
}


DisplayData* getDisplay(Object *input)
{
	return &input->ObjectDisplay;
}

inline Layer getDisplayLayer(Object *input)
{
	if (input == NULL)
	{
		return UNDEFINED_LAYER;
	}

	return input->ObjectDisplay.layer;
}

bool setDisplayLayer(Object *input, Layer newLayer)
{
	if (input == NULL)
	{
		return false;
	}

	input->ObjectDisplay.layer = newLayer;

	return true;
}

RenderMode getRenderModeOverride(Object *input)
{
	if (input == NULL)
	{
		return UNDEFINED_RENDERMODE;
	}

	return input->ObjectDisplay.RenderModeOverride;
}

RenderMode getRenderMode(Object *input)
{
	if (input == NULL)
	{
		return UNDEFINED_RENDERMODE;
	}
	DisplayData *display = getDisplay(input);

	if (display->spriteBuffer == NULL || display->RenderModeOverride != DEFAULT_TO_SPRITE)
	{
		return display->RenderModeOverride;
	}

	return display->spriteBuffer->RenderMode;
}

bool setRenderModeOverride(Object *input, RenderMode newMode)
{
	if (input == NULL)
	{
		return false;
	}

	input->ObjectDisplay.RenderModeOverride = newMode;

	return true;
}

double getDisplayDirection(Object *input)
{
	if (input == NULL)
	{
		return 0.0;
	}

	DisplayData *display = getDisplay(input);

	if (display->currentAnimation != 0 && display->frameBuffer != NULL)
	{
		return input->ObjectBox.direction + display->frameBuffer->rotation;
	}

	return input->ObjectBox.direction;
}

bool setTransparency(Object *input, float transparency)
{
	if (input == NULL)
	{
		return false;
	}

	input->ObjectDisplay.transparency = fClamp(transparency, 0.0, 1.0);

	return true;
}

bool changeTransparency(Object *input, float transparency)
{
	if (input == NULL)
	{
		return false;
	}

	input->ObjectDisplay.transparency = fClamp(input->ObjectDisplay.transparency + transparency, 0.0, 1.0);

	return true;
}

float getTransparency(Object *input)
{
	DisplayData *display = getDisplay(input);
	if (display == NULL)
	{
		return -1.0;
	}

	return display->transparency;
}

bool hideObject(Object *input)
{
	if (input == NULL)
	{
		return false;
	}

	input->ObjectDisplay.hidden = true;

	return true;
}

bool showObject(Object *input)
{
	if (input == NULL)
	{
		return false;
	}
	
	input->ObjectDisplay.hidden = false;

	return true;
}

bool toggleHidden(Object *input)
{
	if (input == NULL)
	{
		return false;
	}

	DisplayData *display = getDisplay(input);

	display->hidden = !display->hidden;

	return true;
}

bool setRotateMode(Object *input, RotationMode mode)
{
	if (input == NULL)
	{
		return false;
	}

	input->ObjectDisplay.rotateMode = mode;

	return true;
}


int getSubType(Object *input)
{
	if (input == NULL)
	{
		return -1;
	}

	switch (input->ObjectID)
	{
		case UI_ELEMENT:
		case UI_TEXT:
		case LEVEL_FLAG_OBJ:
			return input->arg1;

		default:
			return -1;
	}
}

int setSubType(Object *input, int subType)
{
	if (input == NULL)
	{
		return UNDEFINED_OBJECT;
	}

	if (getSubType(input) == -1)
	{
		return INVALID_DATA;
	}

	input->arg1 = subType;

	return LEMON_SUCCESS;
}


// These are convienience functions shorthand for calling the normal SwitchSprite functions without switching spriteset
int switchObjectSprite(int spriteID, Object *inputObject)
{
	DisplayData *ObjectDisplay = getDisplay(inputObject);

	if (ObjectDisplay == NULL)
	{
		return MISSING_DATA;
	}

	if (inputObject->ObjectID == LEVEL_FLAG_OBJ || (ObjectDisplay->spriteBuffer != NULL && ObjectDisplay->spriteBuffer->spriteID == spriteID) )
	{
		ObjectDisplay->currentSprite = spriteID;
		return EXECUTION_UNNECESSARY;
	}


	SwitchSprite(spriteID, USE_CURRENT_SPRITESET, ObjectDisplay);
		
	return LEMON_SUCCESS;
}

int switchObjectSpriteByName(const char spriteName[], Object *inputObject)
{
	DisplayData *ObjectDisplay = getDisplay(inputObject);

	if (ObjectDisplay == NULL)
	{
		return MISSING_DATA;
	}

	if (ObjectDisplay->spriteBuffer != NULL && strcmp(ObjectDisplay->spriteBuffer->name, spriteName) == 0)
	{
		return EXECUTION_UNNECESSARY;
	}

	SwitchSpriteByName(spriteName, USE_CURRENT_SPRITESET, ObjectDisplay);

	return LEMON_SUCCESS;
}


Object* deleteObject(Object *input, ObjectManager *ObjectList)
{
	if (input == NULL || ObjectList == NULL)
	{
		return NULL;
	}

	ObjectList->objectCount--;
	Object *prevObject = input->prevObject;
	Object *nextObject = input->nextObject;


	if (nextObject != NULL)
	{
		nextObject->prevObject = prevObject;
	}
	else
	{
		ObjectList->lastObject = prevObject;
	}

	if (prevObject != NULL)
	{
		prevObject->nextObject = nextObject;
	}
	else
	{
		ObjectList->firstObject = nextObject;
	}
	
	
	// delete associated data
	deleteAssociatedFrameFunction(input, ObjectList);
	removeComponents(input, ObjectList);
	RemoveObjectFromBSPTree(input, &ObjectList->staticGeometry);
	if (input->ObjectDisplay.spriteSet != NULL)
	{
		input->ObjectDisplay.spriteSet->useCount--;
	}
	
	if (ObjectList->availableSlots != NULL)
	{
		ObjectList->availableSlots->prevObject = input;
	}

	input->nextObject = ObjectList->availableSlots;
	ObjectList->availableSlots = input;
	input->State = EMPTY_OBJECT;
	input->Parent = NULL;

	//putConsoleTS("Deleted object ---- ID: %d (%s)  Name: '%s'", input->ObjectID, getObjectIDName(input->ObjectID), input->name);

	return nextObject;
}

void deleteAssociatedFrameFunction(Object *input, ObjectManager *ObjectList)
{
	if (input == NULL || ObjectList == NULL)
	{
		return;
	}

	FrameUpdateFunction *CurrentFunction = ObjectList->FrameUpdates;
	FrameUpdateFunction *DeleteFunction = NULL;
	FrameUpdateFunction *prevFunction = NULL;

	while (CurrentFunction != NULL)
	{
		if (CurrentFunction->inputObject == input)
		{
			DeleteFunction = CurrentFunction;
			CurrentFunction = CurrentFunction->nextFunction;

			if (prevFunction != NULL)
			{
				prevFunction->nextFunction = CurrentFunction;
			}
			else 
			{
				ObjectList->FrameUpdates = CurrentFunction;
			}

			free(DeleteFunction);
		}
		else
		{
			prevFunction = CurrentFunction;
			CurrentFunction = CurrentFunction->nextFunction;
		}
	}

	return;
}

void deleteAllObjects(ObjectManager *ObjectList)
{
	if (ObjectList == NULL)
	{
		return;
	}

	while (ObjectList->firstObject != NULL)
	{
		deleteObject(ObjectList->firstObject, ObjectList);
	}
	
	ObjectList->objectCount = 0;
	ObjectList->firstObject = NULL;
	ObjectList->lastObject = NULL;

	return;
}

void deleteLevelObjects(ObjectManager *ObjectList)
{
	if (ObjectList == NULL)
	{
		return;
	}

	Object *current = ObjectList->firstObject;
	Object *cache = NULL;
	while (current != NULL)
	{
		cache = current;
		current = current->nextObject;
		
		if ((cache->reserved & RFLAG_PRESERVE_OBJECT) == 0)
		{
			deleteObject(cache, ObjectList);
		}
		else if ((cache->reserved & RFLAG_PRESERVE_ONCE) == RFLAG_PRESERVE_ONCE)
		{
			cache->reserved &= (~RFLAG_PRESERVE_ONCE);	// remove 'RFLAG_PRESERVE_ONCE' and 'RFLAG_PRESERVE_OBJECT' flags at same time
			printf("\n %s is preserved", cache->name);
		}
	}

	return;
}


int MarkObjectForDeletion(Object *inputObject)
{
	if (inputObject == NULL)
	{
		return MISSING_DATA;
	}

	if ((inputObject->reserved & RFLAG_TO_BE_DELETED) || inputObject->State == EMPTY_OBJECT)
	{
		return INVALID_DATA;
	}

	inputObject->reserved |= RFLAG_TO_BE_DELETED;

	return LEMON_SUCCESS;
}

int MarkObjectReferenceForDeletion(ObjectReference input)
{
	Object *referencedObject = GetObject(input);
	if (referencedObject == NULL)
	{
		return MISSING_DATA;
	}

	referencedObject->reserved |= RFLAG_TO_BE_DELETED;

	return LEMON_SUCCESS;
}

bool ObjectDeleted(ObjectReference input)
{
	if (input.obj == NULL)
	{
		return true;
	}

	return (input.obj->State == EMPTY_OBJECT || input.obj->instanceNumber != input.recordedInstance);
}

bool ObjectMatchesReference(ObjectReference ref, Object *compare)
{
	if (compare == NULL)
	{
		return false;
	}

	return (ref.obj == compare && ref.recordedInstance == compare->instanceNumber);
}

void SetObjectReference(ObjectReference *input, Object *obj)
{
	if (input == NULL || obj == NULL)
	{
		return;
	}

	input->obj = obj;
	input->recordedInstance = obj->instanceNumber;

	return;
}

void ClearObjectReference(ObjectReference *input)
{
	if (input == NULL)
	{
		return;
	}

	input->obj = NULL;
	input->recordedInstance = 0;

	return;
}

Object* GetObject(ObjectReference input)
{
	if (ObjectDeleted(input))
	{
		return NULL;
	}
	else
	{
		return input.obj;
	}
}


// These functions can be safely called from anywhere, however due to the fact that they modify the order of the object list itself they may
// produce unintended behaviour. Eg: incrementing skips an object in the list, decrementing repeats the previous object, SetToBack 
// skips the rest of the objects in the list and essentially ends that frame's behaviour excecution and SetToFront repeats execution for all objects.
// This may or may not be significant, so when wanting to modify what is rendered above, it is recommended to simplify modify the layer variable
// BASICALLY, unless you know what your doing, avoid using these functions and just use the layer system
void IncrementDrawPriority(ObjectManager *ObjectList, Object *input)
{
	if (ObjectList == NULL || input == NULL)
	{
		return;
	}

	Object *nextPtr = input->nextObject;

	Object *prevPtr = input->prevObject;

	if (nextPtr == NULL || ObjectList->lastObject == ObjectList->firstObject)
	{
		return;
	}
	
	if (prevPtr == NULL)
	{
		if (ObjectList->firstObject != input)
		{
			return;
		}

		ObjectList->firstObject = nextPtr;
	}
	else
	{
		prevPtr->nextObject = nextPtr;
	}

	if (nextPtr->nextObject == NULL)
	{
		if (ObjectList->lastObject != nextPtr)
		{
			prevPtr->nextObject = input;
			return;
		}

		ObjectList->lastObject = input;
	}
	
	input->nextObject = nextPtr->nextObject;
	input->prevObject = nextPtr;
	nextPtr->prevObject = prevPtr;
	nextPtr->nextObject = input;

	return;
}


void DecrementDrawPriority(ObjectManager *ObjectList, Object *input)
{
	if (ObjectList == NULL || input == NULL)
	{
		return;
	}

	Object *nextPtr = input->nextObject;

	Object *prevPtr = input->prevObject;

	if (prevPtr == NULL || ObjectList->lastObject == ObjectList->firstObject)
	{
		return;
	}
	
	if (nextPtr == NULL)
	{
		if (ObjectList->lastObject != input)
		{
			return;
		}

		ObjectList->lastObject = prevPtr;
	}
	else
	{
		nextPtr->prevObject = prevPtr;
	}
	
	if (prevPtr->prevObject == NULL)
	{
		if (ObjectList->firstObject != prevPtr)
		{
			nextPtr->prevObject = input;
			return;
		}

		ObjectList->firstObject = input;
	}

	input->prevObject = prevPtr->prevObject;
	input->nextObject = prevPtr;
	prevPtr->nextObject = nextPtr;
	prevPtr->prevObject = input;

	return;
}


void SetDrawPriorityToFront(ObjectManager *ObjectList, Object *input)
{
	if (ObjectList == NULL || input == NULL)
	{
		return;
	}

	if (input->nextObject == NULL)
	{
		return;
	}

	Object *nextPtr = input->nextObject;

	Object *prevPtr = input->prevObject;


	nextPtr->prevObject = prevPtr;
	
	if (prevPtr == NULL)
	{
		ObjectList->firstObject = nextPtr;
	}
	else
	{
		prevPtr->nextObject = nextPtr;
	}
	
	if (ObjectList->lastObject != NULL)
	{
		ObjectList->lastObject->nextObject = input;
	}

	input->prevObject = ObjectList->lastObject;
	ObjectList->lastObject = input;
	input->nextObject = NULL;

	return;
}


void SetDrawPriorityToBack(ObjectManager *ObjectList, Object *input)
{
	if (ObjectList == NULL || input == NULL)
	{
		return;
	}
	
	Object *nextPtr = input->nextObject;

	Object *prevPtr = input->prevObject;

	if (prevPtr == NULL)
	{
		return;
	}


	prevPtr->nextObject = nextPtr;
	
	if (nextPtr == NULL)
	{
		ObjectList->lastObject = prevPtr;
	}
	else
	{
		nextPtr->prevObject = prevPtr;
	}
	
	if (ObjectList->firstObject != NULL)
	{
		ObjectList->firstObject->prevObject = input;
	}

	input->nextObject = ObjectList->firstObject;
	ObjectList->firstObject = input;
	input->prevObject = NULL;

	return;
}


static const char ObjectNames[OBJECT_TYPE_COUNT][64] = {
	[LEVEL_FLAG_OBJ] = "LevelFlag",
	[SOLID_BLOCK] = "SolidBlock",
	[FLAT_SLOPE_FLOOR] = "FlatSlopeFloor",
	[JUMP_THRU_BLOCK] = "JumpThroughPlatform",
	[PLAYER_OBJECT] = "PlayerObject",
	[UI_ELEMENT] = "UIElement",
	[UI_TEXT] = "UIText",
	[PARTICLE] = "Particle",
	[HITBOX_OBJ] = "HitBox",
	[COIN] = "Coin",
	[SPRING] = "Spring",
	[MOVING_PLATFORM_HOR] = "MovingPlatform_Horizontal",
	[MOVING_PLATFORM_VER] = "MovingPlatform_Vertical",
	[GATE_SWITCH] = "GateSwitch",
	[GATE_SWITCH_TIMED] = "GateSwitchTimed",
	[VERTICAL_GATE] = "VerticalGate",
	[HORIZONTAL_GATE] = "HorizontalGate",
	[DOOR] = "Door",
	[LEVEL_DOOR] = "LevelDoor",
	[PUSHABLE_BOX] = "PushableBox",
	[PROJECTILE] = "Projectile",
	[BASIC_ENEMY] = "BasicEnemy"
};

int getObjectID(const char entry[])
{
	if (entry[0] >= '0' && entry[0] <= '9')
	{
		return convertStrToInt(entry, 6);
	}

	for (int i = 0; i < OBJECT_TYPE_COUNT; i++)
	{
		if (strcmp(entry, ObjectNames[i]) == 0)
		{
			return i;
		}
	}	

	return UNDEFINED_OBJECT;
}

const char* getObjectIDName(ObjectType input)
{
	if (input >= OBJECT_TYPE_COUNT || input < 0)
	{
		return "Undefined";
	}

	return ObjectNames[input];
}

const char* getObjectStateName(ObjectState input)
{
	switch (input)
	{
	case DEFAULT_STATE:
		return "Default State";

	case EMPTY_OBJECT:
		return "Empty Object";

	case STATIC_STATE:
		return "Static";

	case ACTOR_STATE:
		return "Actor";

	default:
		return "Undefined State";
	}
}

const char* getSolidShapeName(SolidShape input)
{
	switch(input)
	{
	case RECTANGLE:
		return "Rectangle";

	case FLAT_SLOPE:
		return "Flat Slope";

	case CIRCLE:
		return "Circle";

	default:
		return "Undefined";
	}
}

const char* getSolidTypeName(SolidType input)
{
	switch(input)
	{
	case SOLID:
		return "Solid";

	case UNSOLID:
		return "Unsolid";

	case BODY:
		return "Body";

	case JUMP_THROUGH:
		return "Jump-Through Solid";

	case PUSHABLE_SOLID:
		return "Pushable Solid";

	default:
		return "Undefined";
	}
}

const char* getSolidFlagName(SolidFlag input)
{
	switch(input)
	{
	case ONLY_BODIES:
		return "Only bodies";

	case IGNORE_SOLID:
		return "Ignore solid";

	case IGNORE_SELF:
		return "Ignore self";

	case GET_IGNORED:
		return "Get ignored";

	case IMPACT_COLLISION:
		return "Only Impact collision";

	case PUSH_COLLISION:
		return "Only Push collision";

	case DEFAULT_SOLIDFLAG:
		return "No flag";

	default:
		return "Undefined";
	}	

}


const char* getLayerName(Layer input)
{
	switch(input)
	{
	case BACKGROUND:
		return "Background";

	case MIDDLEGROUND:
		return "Middleground";

	case MIDDLEGROUND_2:
		return "Middleground 2";

	case FOREGROUND:
		return "Foreground";

	case HUD:
		return "HUD layer";

	case FRONT_LAYER:
		return "Front layer";

	case PARTICLES:
		return "Particle layer";

	default:
		return "Undefined";
	}
}


// Updates all objects in GameWorld
FuncResult UpdateObjects(World *GameWorld)
{
	if (GameWorld == NULL)
	{
		return MISSING_DATA;
	}

	if (GameWorld->GameState == LOADING)
	{
		return ACTION_DISABLED;
	}

	ObjectManager *ObjectList = &GameWorld->ObjectList;

	if (ObjectList->firstObject == NULL)
	{
		return MISSING_DATA;
	}

	Object *currentObject = ObjectList->firstObject;
	while(currentObject != NULL)
	{
		ObjectBehaviour(GameWorld, currentObject);
		
		currentObject = currentObject->nextObject;
	}

	// Update object state - parent-child links, deletion, etc.
	updateObjectsState(ObjectList, GameWorld);

	return LEMON_SUCCESS;
}


#define cannotUpdateObject(x) (x->State == STATIC_STATE || (GameWorld->GamePaused != 0 && x->ObjectID != UI_ELEMENT && Networking.connectMode == OFFLINE))

int ObjectBehaviour(World *GameWorld, Object *inputObject)
{
	if (inputObject == NULL)
	{
		return MISSING_DATA;
	}

	if (cannotUpdateObject(inputObject))
	{
		return EXECUTION_UNNECESSARY;
	}

	bool gameStateDisable = (GameWorld->GameState == CUTSCENE && (inputObject->reserved & RFLAG_CUTSCENE_IMMUNITY) == 0); 

	if (gameStateDisable || inputObject->State == ACTOR_STATE)
	{
		return ACTION_DISABLED;
	}

	#ifndef LEMON_USE_CUSTOM_CALLBACKS
	if (inputObject == GameWorld->Player.PlayerPtr)
	{
		UpdatePlayer(GameWorld);
	}

	switch (inputObject->ObjectID)
	{
		case UI_ELEMENT:
			UpdateUIElement(GameWorld, inputObject);
			break;


		case UI_TEXT:
			UpdateUIText(GameWorld, inputObject);
			break;


		case PARTICLE:
			UpdateParticle(GameWorld, inputObject);
			break;


		case LEVEL_FLAG_OBJ:
			UpdateFlagObject(inputObject, GameWorld);
			break;


		case MOVING_PLATFORM_HOR:
			UpdateHorizontalPlatform(inputObject, GameWorld);
		 	break;


		case MOVING_PLATFORM_VER:
			UpdateVerticalPlatform(inputObject, GameWorld);
			break;

		case PROJECTILE:
			{
				Object *collide = GetCollidingObject(getBox(inputObject), &GameWorld->ObjectList);
				if (collide != NULL && collide != inputObject->Parent)
				{
					MarkObjectForDeletion(inputObject);
					AddParticleOnObject(GameWorld, inputObject->arg3, inputObject, 0.0, 0.0, 0);
				}
			} break;

		case COIN:
		{
			UpdateCoin(inputObject, GameWorld);
		} break;


		case SPRING:
		{
			UpdateSpring(inputObject, GameWorld);
		} break;


		case VERTICAL_GATE:
			UpdateVerticalGate(inputObject, GameWorld);
			break;


		case HORIZONTAL_GATE:
			UpdateHorizontalGate(inputObject, GameWorld);
			break;


		case GATE_SWITCH_TIMED:
		case GATE_SWITCH:
			UpdateGateSwitch(inputObject, GameWorld);
		break;


		case DOOR:
			UpdateDoor(inputObject, GameWorld);
			break;


		case LEVEL_DOOR:
			UpdateLevelDoor(inputObject, GameWorld);
			break;


		case BASIC_ENEMY:
			EnemyAI(inputObject, GameWorld);
			ApplyFriction(getBox(inputObject), 0.9, 0.9, 1.0);
			break;


		case PUSHABLE_BOX:
			ApplyFriction(getBox(inputObject), 0.9, 0.9, 1.0);

			PhysicsBox *PlayerBox = getBox(GameWorld->Player.PlayerPtr);
			PhysicsBox *myBox = getBox(inputObject);

			if (PlayerInteractingWithBox(myBox, GameWorld) && PlayerBox != NULL)
			{
				if (PlayerBox->xPos > myBox->xPos + (myBox->xSize / 2))
				{
					myBox->forwardVelocity = -15.0;
				}
				else
				{
					myBox->forwardVelocity = 15.0;
				}

				myBox->forwardVelocity += PlayerBox->forwardVelocity;
			}
			break;


		default:
			break;
	}
	#else
	UpdateObject(inputObject, GameWorld);
	#endif


	MoveObject(inputObject, GameWorld);

	UpdateComponents(inputObject, GameWorld);

	return LEMON_SUCCESS;
}


int updateObjectDisplays(World *GameWorld)
{
	Object *currentObject = GameWorld->ObjectList.firstObject;

	while(currentObject != NULL)
	{
		if (!cannotUpdateObject(currentObject))
		{
			UpdateObjectDisplay(currentObject, deltaTime, GameWorld);
		}
		
		currentObject = currentObject->nextObject;
	}

	return LEMON_SUCCESS;
}

int UpdateObjectDisplay(Object *inputObject, float deltaTime, World *GameWorld)
{
	if (inputObject == NULL)	{ return MISSING_DATA; }
	
	DisplayData *inputDisplay = getDisplay(inputObject);

	// inject caller object reference
	int i = 0;
	Animation *currentAnim = inputDisplay->animationBuffer;
	if (currentAnim != NULL)
	{
		while (i < currentAnim->eventCount)
		{
			addGameEventObject(&currentAnim->animationEvents[i].event, "Caller", inputObject);
			i++;
		}
	}

	iterateAnimation(inputDisplay, deltaTime, GameWorld);

	// remove object reference
	i = 0;
	if (currentAnim != NULL)
	{
		while (i < currentAnim->eventCount)
		{
			removeGameEventArg(&currentAnim->animationEvents[i].event, "Caller");
			i++;
		}
	}
	
	
	// Assign Sprite   
	if (inputDisplay->currentSprite > 0 && (inputDisplay->spriteBuffer == NULL || inputDisplay->currentSprite != inputDisplay->spriteBuffer->spriteID))
	{
		SwitchSprite(inputDisplay->currentSprite, USE_CURRENT_SPRITESET, inputDisplay);
	}

	return LEMON_SUCCESS;
}


void updatePreviousPositions(ObjectManager *ObjectList)
{
	if (ObjectList == NULL)
	{
		return;
	}

	Object *objList = ObjectList->Objects;

	ObjectList->dynamicGeometry.storedElements = 0;

	int i = 0;
	int k = 0;
	while (i < EngineSettings.MaxObjects && k < ObjectList->objectCount)
	{
		if (objList[i].State != EMPTY_OBJECT)
		{
			k++;

			PhysicsBox *myBox = getBox(&objList[i]);

			myBox->prevXPos = myBox->xPos;
			myBox->prevYPos = myBox->yPos;

			objList[i].ParentLink &= ~PARENTLINK_CONFIRM;

			if (myBox->solid != UNSOLID && objList[i].State != STATIC_STATE)
			{
				stackAdd(i, &ObjectList->dynamicGeometry);
			}
		}

		i++;
	}

	return;
}

void ResetPreviousPosition(Object *input)
{
	if (input == NULL)
	{
		return;
	}

	input->ObjectBox.prevXPos = input->ObjectBox.xPos;
	input->ObjectBox.prevYPos = input->ObjectBox.yPos;

	return;
}

void ClearObjectRenderQueue(ObjectManager *ObjectList)
{
	for (int i = 0; i < LAYER_COUNT; i++)
	{
		ObjectList->renderCounts[i] = 0;
	}

	return;
}

void AddObjectToRenderQueue(Object *input, ObjectManager *ObjectList)
{
	Layer objLayer = getDisplayLayer(input);

	if (objLayer >= LAYER_COUNT || getRenderMode(input) == DO_NOT_RENDER)
	{
		return;	
	}

	int *renderCounts = ObjectList->renderCounts;

	if (renderCounts[objLayer] < MAX_OBJECTS)
	{
		int *renderQueue = ObjectList->renderQueue[objLayer];
		renderQueue[renderCounts[objLayer]] = input->index;
		renderCounts[objLayer]++;
	}

	return;
}

int updateObjectsState(ObjectManager *ObjectList, World *GameWorld)
{
	Object *current = ObjectList->firstObject;

	ClearObjectRenderQueue(ObjectList);

	while (current != NULL)
	{	
		UpdateParentChildLink(current);	

		if (current->reserved & RFLAG_TO_BE_DELETED)
		{
			if (GameWorld->Player.PlayerPtr == current)
			{
				PlayerObjectAboutToBeDeleted(&GameWorld->Player);
			}

			current = deleteObject(current, ObjectList);
		}
		else
		{
			UpdatePhysicsState(current, GameWorld);

			AddObjectToRenderQueue(current, ObjectList);

			current = current->nextObject;
		}
	}

	ResolvePhysicsObjects(GameWorld);


	return LEMON_SUCCESS;
}


int UpdatePhysicsState(Object *inputObject, World *GameWorld)
{
	if (!LEMON_COLLISION_PHYSICS || inputObject->State != DEFAULT_STATE)
	{
		return ACTION_DISABLED;
	}

	if (cannotUpdateObject(inputObject) || !HasPhysics(inputObject, GameWorld))
	{
		return EXECUTION_UNNECESSARY;
	}

	PhysicsBox *GroundBox = getPhysicsGroundBox(inputObject, GameWorld);

	PhysicsBox *inputBox = getBox(inputObject);

	applyMagnetisation(inputBox, GroundBox, GameWorld);

	inputBox->xPos += inputBox->PhysicsXVelocity;
	inputBox->yPos += inputBox->PhysicsYVelocity;


	return LEMON_SUCCESS;
}


int applyMagnetisation(PhysicsBox *inputBox, PhysicsBox *GroundBox, World *GameWorld)
{
	if (GroundBox == NULL) 
	{
		return ACTION_DISABLED;
	}

	
	// Ensure that velocity applied is not necessary in the case of it moving against gravity
	float prevX = inputBox->xPos;
	float prevY = inputBox->yPos;

	float xChange = (GroundBox->xPos) - (GroundBox->prevXPos);
	float yChange = (GroundBox->yPos) - (GroundBox->prevYPos);

	inputBox->xPos -= xChange;

	if (!CheckBoxCollidesBox(inputBox, GroundBox))
	{	
		inputBox->PhysicsXVelocity = xChange;
	}

	inputBox->xPos = prevX;
	inputBox->yPos -= yChange;

	if (!CheckBoxCollidesBox(inputBox, GroundBox))
	{	
		inputBox->PhysicsYVelocity = yChange;
	}

	inputBox->yPos = prevY;

	
	if (fabs(inputBox->PhysicsXVelocity) < 0.0001)
	{
		inputBox->PhysicsXVelocity = 0.0;
	}

	if (fabs(inputBox->PhysicsYVelocity) < 0.0001)
	{
		inputBox->PhysicsYVelocity = 0.0;
	}

	return LEMON_SUCCESS;
}


int UpdateParentChildLink(Object *inputObject)
{
	if (inputObject->Parent == NULL || (inputObject->ParentLink & PARENTLINK_CONFIRM))
	{
		return EXECUTION_UNNECESSARY;
	}

	inputObject->ParentLink |= PARENTLINK_CONFIRM;

	Object *parent = inputObject->Parent;

	// If the parent is marked as a 'final link' then it should have no children; remove the parent-child link in this case
	if ((parent->ParentLink & FINAL_LINK) != 0)
	{
		inputObject->Parent = NULL;
		return ACTION_DISABLED;
	}

	// recursively update the parent so that position values, animations, etc are correct up to the grandest parent
	UpdateParentChildLink(parent);

	// mark this object for deletion if its parent is deleted or is marked for deletion as well 
	if (parent->State == EMPTY_OBJECT || (parent->reserved & RFLAG_TO_BE_DELETED) != 0)
	{
		MarkObjectForDeletion(inputObject);
		return ACTION_DISABLED;
	}

	if (inputObject->State == STATIC_STATE)
	{
		return ACTION_DISABLED;
	}
	
	PhysicsBox *InputBox = getBox(inputObject);
	PhysicsBox *ParentBox = getBox(parent);

	if ((inputObject->ParentLink & DIRECTION_LINK) != 0)
	{
		InputBox->xFlip = ParentBox->xFlip;
		InputBox->yFlip = ParentBox->yFlip;
		InputBox->direction = ParentBox->direction;
	}

	if ((inputObject->ParentLink & POSITION_LINK) != 0)
	{
		GoToObject(inputObject, parent);

		InputBox->xPos += InputBox->parentXOffset * ParentBox->xFlip;
		InputBox->yPos += InputBox->parentYOffset * ParentBox->yFlip;
	}

	DisplayData *InputDisplay = getDisplay(inputObject);
	DisplayData *ParentDisplay = getDisplay(parent);

	if (ParentDisplay == NULL || InputDisplay == NULL)
	{
		return MISSING_DATA;
	}

	if ((inputObject->ParentLink & SPRITE_LINK) != 0)
	{
		InputDisplay->spriteBuffer = ParentDisplay->spriteBuffer;
		InputDisplay->currentSprite = ParentDisplay->currentSprite;
	}

	if ((inputObject->ParentLink & ANIMATION_LINK) != 0)
	{
		InputDisplay->animationBuffer = ParentDisplay->animationBuffer;
		InputDisplay->frameBuffer = ParentDisplay->frameBuffer;
		InputDisplay->currentAnimation = ParentDisplay->currentAnimation;
		InputDisplay->animationTick = ParentDisplay->animationTick;
		InputDisplay->animationLoopCount = ParentDisplay->animationLoopCount;
	}

	if ((inputObject->ParentLink & TRANSPARENCY_LINK) != 0)
	{
		InputDisplay->transparency = ParentDisplay->transparency;
	}

	if ( (inputObject->ParentLink & HIDDEN_LINK) != 0)
	{
		InputDisplay->hidden = ParentDisplay->hidden;
	}

	return LEMON_SUCCESS;
}

int ResolvePhysicsObjects(World *GameWorld)
{
	if (!LEMON_COLLISION_PHYSICS || GameWorld == NULL)
	{
		return MISSING_DATA;
	}

	if (GameWorld->PhysicsType != PLATFORMER)
	{
		return ACTION_DISABLED;
	}

	Object *objList = GameWorld->ObjectList.Objects;

	ComponentList *PhysData = &GameWorld->ObjectList.objectComponents.PhysicsComponent;
	int *boxIndices = PhysData->denseID;
	// PhysicsBox *boxList = GameWorld->ObjectList.PhysicsBoxes;

	PhysicsBox *box;

	for (int i = 0; i < PhysData->storedComponents; i++)
	{
		box = &objList[boxIndices[i]].ObjectBox;

		if (fabs(box->PhysicsXVelocity) > 0.1)
		{
			float savedPos = box->yPos;
			box->yPos -= box->PhysicsYVelocity;
			ResolveAllXCollision(box, GameWorld);
			box->yPos = savedPos;
		}

		if (fabs(box->PhysicsYVelocity) > 0.1)
		{	
			ResolveAllYCollision(box, GameWorld);
		}
	}

	return LEMON_SUCCESS;
}

FuncResult updateObjectsFrame(World *GameWorld)  
{
	if (GameWorld == NULL || GameWorld->ObjectList.FrameUpdates == NULL)
	{
		return MISSING_DATA;
	}

	if (GameWorld->GameState == LOADING)
	{
		return ACTION_DISABLED;
	}

	ObjectManager *ObjectList = &GameWorld->ObjectList;
	FrameUpdateFunction *currentFunction = ObjectList->FrameUpdates;

	// Update Behaviour
	while(currentFunction != NULL)
	{
		ExecuteFrameUpdateFunction(currentFunction, GameWorld);

		currentFunction = currentFunction->nextFunction;
	}


	return LEMON_SUCCESS;
}


int ExecuteFrameUpdateFunction(FrameUpdateFunction *inputFunction, World *GameWorld)
{
	if (inputFunction == NULL || inputFunction->FunctionPointer == NULL || GameWorld == NULL || inputFunction->inputObject == NULL)
	{
		return MISSING_DATA;
	}

	(inputFunction->FunctionPointer)(inputFunction->inputObject, GameWorld);

	UpdateParentChildLink(inputFunction->inputObject);

	return LEMON_SUCCESS;
}


int AddFrameUpdateFunction(TriggerableFunction FunctionPointer, Object *inputObject, ObjectManager *ObjectList)
{
	if (inputObject == NULL || ObjectList == NULL)
	{
		return MISSING_DATA;
	}

	FrameUpdateFunction *function = malloc(sizeof(FrameUpdateFunction));

	if (function == NULL)
	{
		return LEMON_ERROR;
	}

	function->inputObject = inputObject;
	function->nextFunction = NULL;
	function->FunctionPointer = FunctionPointer;

	FrameUpdateFunction *CurrentFrameUpdate = ObjectList->FrameUpdates;

	if (CurrentFrameUpdate == NULL)
	{
		ObjectList->FrameUpdates = function;
	}
	else
	{
		while (CurrentFrameUpdate->nextFunction != NULL)
		{
			CurrentFrameUpdate = CurrentFrameUpdate->nextFunction;
		}

		CurrentFrameUpdate->nextFunction = function;
	}
	
	return LEMON_SUCCESS;
}


int deleteAllFrameUpdateFunctions(ObjectManager *ObjectList)
{
	if (ObjectList == NULL || ObjectList->FrameUpdates == NULL)
	{
		return MISSING_DATA;
	}	

	FrameUpdateFunction *currentFunction = ObjectList->FrameUpdates;
	FrameUpdateFunction *DeleteFunction = currentFunction;

	while (currentFunction != NULL)
	{
		currentFunction = currentFunction->nextFunction;

		free(DeleteFunction);
		DeleteFunction = currentFunction;
	}

	ObjectList->FrameUpdates = NULL;

	return LEMON_SUCCESS;
}


int EnemyAI(Object *enemy, World *GameWorld)
{
	Object *Player = GameWorld->Player.PlayerPtr;
	if (Player == NULL)
	{
		return MISSING_DATA;
	}

	


	return LEMON_SUCCESS;
}

int UpdateCoin(Object *coin, World *GameWorld)
{
	if (coin == NULL || GameWorld == NULL)
	{
		return MISSING_DATA;
	}

	PlayerData *Player = &GameWorld->Player;
	PhysicsBox *coinBox = getBox(coin);

	if (coinBox == NULL || Player->PlayerPtr == NULL)
	{
		return MISSING_DATA;
	}

	if (CheckBoxOverlapsBoxBroad(getBox(Player->PlayerPtr), coinBox))
	{
		Player->coinCount++;

		char text[30];
		snprintf(text, 30, "Coin Count: %d", Player->coinCount);
		ModifyTextWithName("CoinCounter", text, GameWorld);

		AddParticleOnObject(GameWorld, SPARKLE, coin, 0.0, 0.0, 0);
		MarkObjectForDeletion(coin);
		PlaySound("Objects/Coin_Collect", 0.75, OBJECT_SFX);
	}


	if (coin->arg1 == 1 || (ButtonHeld(LMN_INTERACT2) && DistanceBetween(coin, Player->PlayerPtr) < 250.0))
	{
		coin->arg1 = 1;
		PointObjectTowards(coin, Player->PlayerPtr);
		
		if (coinBox->forwardVelocity < 13.0)
		{
			coinBox->forwardVelocity += 1.5;
		}
	}


	return LEMON_SUCCESS;
}


int UpdateSpring(Object *spring, World *GameWorld)
{
	if (spring == NULL || GameWorld == NULL || GameWorld->Player.PlayerPtr == NULL)
	{
		return MISSING_DATA;
	}

	PhysicsBox *PlayerBox = getBox(GameWorld->Player.PlayerPtr);
	PhysicsBox *springBox = getBox(spring);
	
	if (CheckBoxOverlapsBoxBroad(PlayerBox, springBox) && PlayerBox->prevYPos > springBox->yPos + springBox->ySize)
	{
		float xForce = -cos(springBox->direction * DEGREE_TO_RADIAN_PI) * spring->arg1;
		float yForce = sin(springBox->direction * DEGREE_TO_RADIAN_PI) * spring->arg1;

		if (fabs(yForce) > 0.9)
		{
			PlayerBox->yVelocity = yForce;
		}

		if (fabs(xForce) > 0.9)
		{
			PlayerBox->xVelocity = xForce;
		}
		
		PlaySound("Objects/Spring", 1.0, OBJECT_SFX);
		PlayAnimation("Bounce", getDisplay(spring));
	}

	return LEMON_SUCCESS;
}


int InitialiseParticle(Object *particle, int animation, int particleLifeTime, World *GameWorld)
{
	DisplayData *particleDisplay = getDisplay(particle);

	if (particle == NULL || particleDisplay == NULL)
	{
		return MISSING_DATA;
	}

	setDisplayLayer(particle, PARTICLES);
	particle->arg1 = particleLifeTime;
	particle->ParentLink = FINAL_LINK;
	centerOnXY(particle, particle->ObjectBox.xPos, particle->ObjectBox.yPos);
	particle->reserved |= RFLAG_CUTSCENE_IMMUNITY;

	switch (animation)
	{
	case SPARKLE:
		PlayAnimation("Sparkle", particleDisplay);
		SetObjectDirection(particle, PickRandomFloatBetween(0.0, 359.0));
		break;

	case STATIC:
		setTransparency(particle, 0.76);
	 	PlayAnimation("Static", particleDisplay);
		break;

	case EMPTY_PARTICLE:
		MarkObjectForDeletion(particle);
		break;

	default:
		PlayAnimationByIndex(animation, particleDisplay);
		break;
	}

	return LEMON_SUCCESS;
}


int UpdateParticle(World *GameWorld, Object *particle)
{
	// currentAnimation: which particle animation to play
	// arg1: particle max lifetime	(0 to simply default to deleting as soon as animation ends)
	// arg2: current particle lifetime

	if (particle == NULL)
	{
		return MISSING_DATA;
	}


	particle->arg2++;
	CustomParticleBehaviour(GameWorld, particle);


	// If arg2 exceeds maximum lifetime, mark for deletion
	if ((particle->arg1 > 0 && particle->arg2 > particle->arg1) || (particle->arg1 < 1 && !objectPlayingAnimation(particle)))
	{
		MarkObjectForDeletion(particle);
	}

	return LEMON_SUCCESS;
}


int CustomParticleBehaviour(World *GameWorld, Object *particle)
{
	DisplayData *particleDisplay = getDisplay(particle);

	if (particleDisplay == NULL)
	{
		return MISSING_DATA;
	}

	// Custom behaviour
	switch(particleDisplay->currentAnimation)
	{
		default:
		break;
	}

	return LEMON_SUCCESS;
}


int UpdateGateSwitch(Object *gateSwitch, World *GameWorld)
{
	if (gateSwitch == NULL)
	{
		return MISSING_DATA;
	}

	// arg1 = switch ID
	// arg2 = switch type (0 = or, 1 = and)
	// Action = switch off/on (0/1) state
	// arg3 = timerLength

	if (PlayerInteractingWithBox(getBox(gateSwitch), GameWorld))
	{
		gateSwitch->Action = (gateSwitch->Action + 1) % 2;

		// Update any gates
		toggleGateSwitch(gateSwitch, GameWorld);

		if (gateSwitch->Action == 1 && gateSwitch->ObjectID == GATE_SWITCH_TIMED)
		{
			startTimer(gateSwitch->arg3, gateSwitch, GameWorld);
		}
		else
		{
			endTimer(gateSwitch, GameWorld);	
			// end timer is somewhat redundant, basically ensures that after this point timerExpired is true, although that is never checked
		}

		return LEMON_SUCCESS;
	}

	if (gateSwitch->Action == 1 && gateSwitch->ObjectID == GATE_SWITCH_TIMED && timerExpired(gateSwitch, GameWorld))
	{
		gateSwitch->Action = 0;
		toggleGateSwitch(gateSwitch, GameWorld);
	}

	return LEMON_SUCCESS;
}


int toggleGateSwitch(Object *gateSwitch, World *GameWorld)
{
	gateControl(gateSwitch, &GameWorld->ObjectList);
	if (gateSwitch->Action == 0)
	{
		PlayObjectAnimation("FlipSwitchOff", gateSwitch);
	}
	else
	{
		PlayAnimation("FlipSwitchOn", getDisplay(gateSwitch));
	}
	
	PlaySound("Objects/GateSwitchToggle", 1.0, OBJECT_SFX);

	return LEMON_SUCCESS;
}

int UpdateVerticalGate(Object *gate, World *GameWorld)
{
	// arg1 = gate ID
	// arg2 = speed
	// Action = gate close/open (0/1)
	// arg3 = closed gate y position

	if (gate == NULL || GameWorld == NULL)
	{
		return MISSING_DATA;
	}

	int closedPosition = gate->arg3;
	int speed = gate->arg2;
	bool open = (gate->Action == 1);
	PhysicsBox *gateBox = getBox(gate);


	// Animation control
	switch (gate->arg4)
	{
		case 1:
		{
			float direction = (speed/abs(speed));
			gateBox->yVelocity += 0.15 * direction;

			if (fabs(gateBox->yVelocity) > abs(speed))
			{
				gateBox->yVelocity = (float)speed;
			}

			float futureYPos = gateBox->yPos + gateBox->yVelocity;
			if ((speed > 0 && futureYPos > closedPosition + gateBox->ySize) || (speed < 0 && futureYPos < closedPosition - gateBox->ySize))
			{
				gate->arg4 = 2;
				gateBox->yVelocity = 0.0;
				SetYPosition(gate, closedPosition + (gateBox->ySize * direction));
			}

		} break;


		case 2:
		{
			if (!open)
			{
				gate->arg4 = 3;
				PlayObjectAnimation("Closing", gate);
				PlaySound("Objects/GateClose", 1.0, OBJECT_SFX);
			}

		} break;


		case 3:
		{
			float direction = (speed/abs(speed));
			gateBox->yVelocity -= 0.15 * direction;

			if (fabs(gateBox->yVelocity) > abs(speed))
			{
				gateBox->yVelocity = (float)-speed;
			}

			float futureYPos = gateBox->yPos + gateBox->yVelocity;
			if ( (speed > 0 && futureYPos < closedPosition) || (speed < 0 && futureYPos > closedPosition) )
			{
				gate->arg4 = 0;
				gateBox->yVelocity = 0.0;
				SetYPosition(gate, closedPosition);
			}

		} break;


		default:
		{
			if (open)
			{
				gate->arg4 = 1;
				PlayObjectAnimation("Opening", gate);
				PlaySound("Objects/GateOpen", 1.0, OBJECT_SFX);
			}
		
		} break;
	}


	return LEMON_SUCCESS;
}


int UpdateHorizontalGate(Object *gate, World *GameWorld)
{
	// arg1 = gate ID
	// arg2 = speed
	// Action = gate close/open (0/1)
	// arg3 = closed gate x position
	
	if (gate == NULL || GameWorld == NULL)
	{
		return MISSING_DATA;
	}

	int closedPosition = gate->arg3;
	int speed = gate->arg2;
	bool open = (gate->Action == 1);
	PhysicsBox *gateBox = getBox(gate);


	// Animation control
	switch (gate->arg4)
	{
		case 1:
		{
			float direction = (speed/abs(speed));
			gateBox->xVelocity += 0.15 * direction;

			if (fabs(gateBox->yVelocity) > abs(speed))
			{
				gateBox->xVelocity = (float)speed;
			}

			float futureXPos = gateBox->xPos + gateBox->xVelocity;
			if ((speed > 0 && futureXPos > closedPosition + gateBox->xSize) || (speed < 0 && futureXPos < closedPosition - gateBox->xSize))
			{
				gate->arg4 = 2;
				gateBox->xVelocity = 0.0;
				SetXPosition(gate, closedPosition + (gateBox->xSize * direction));
			}

		} break;


		case 2:
		{
			SetXPosition(gate, closedPosition + (gateBox->xSize * (speed/abs(speed))));
			gateBox->xVelocity = 0.0;

			if (!open)
			{
				gate->arg4 = 3;
				PlayObjectAnimation("Closing", gate);
				PlaySound("Objects/GateClose", 1.0, OBJECT_SFX);
			}

		} break;


		case 3:
		{
			float direction = (speed/abs(speed));
			gateBox->xVelocity -= 0.15 * direction;

			if (fabs(gateBox->xVelocity) > abs(speed))
			{
				gateBox->xVelocity = (float)-speed;
			}

			float futureXPos = gateBox->xPos + gateBox->xVelocity;
			if ( (speed > 0 && futureXPos < closedPosition) || (speed < 0 && futureXPos > closedPosition) )
			{
				gate->arg4 = 0;
				gateBox->xVelocity = 0.0;
				SetXPosition(gate, closedPosition);
			}

		} break;


		default:
		{
			SetXPosition(gate, closedPosition);
			gateBox->xVelocity = 0.0;

			if (open)
			{
				gate->arg4 = 1;
				PlayObjectAnimation("Opening", gate);
				PlaySound("Objects/GateOpen", 1.0, OBJECT_SFX);
			}
		
		} break;
	}

	return LEMON_SUCCESS;
}


int gateControl(Object *gateSwitch, ObjectManager *ObjectList)
{
	if (gateSwitch == NULL || ObjectList == NULL || ObjectList->firstObject == NULL)
	{
		return MISSING_DATA;
	}

	Object *currentObject = ObjectList->firstObject;

	int onOrOff = -1;

	// Run through object list
	while (currentObject != NULL)
	{	
		// If a matching switch is found, evaluate whether connected gate should be open/closed, do this for every found switch
		if ((currentObject->ObjectID == GATE_SWITCH || currentObject->ObjectID == GATE_SWITCH_TIMED) && gateSwitch->arg1 == currentObject->arg1)
		{
			if (currentObject->arg2 == SINGLE_SWITCH && currentObject->Action == 1)
			{
				onOrOff = 1;
				currentObject = ObjectList->lastObject;
			} 
			else if (currentObject->arg2 == CHAIN_SWITCH)
			{
				if (onOrOff == -1)
				{
					onOrOff = currentObject->Action;
				}
				else
				{
					onOrOff = onOrOff && currentObject->Action;
				}
			}
		}
		
		currentObject = currentObject->nextObject;
	}


	currentObject = ObjectList->firstObject;

	while (currentObject != NULL)
	{	
		// If a matching gate is found, set open/closed value to onOrOff
		if ((currentObject->ObjectID == VERTICAL_GATE || currentObject->ObjectID == HORIZONTAL_GATE) && gateSwitch->arg1 == currentObject->arg1)
		{
			currentObject->Action = onOrOff;
		}
		
		currentObject = currentObject->nextObject;
	}

	return LEMON_SUCCESS;
}


Object* InitialiseMovingPlatform(Object *inputObject, int bound, int speed, int timer, World *GameWorld)
{
	if (inputObject == NULL)
	{
		return NULL;
	}

	// Default settings
	PhysicsBox *platformBox = getBox(inputObject);
	platformBox->ySize = Y_TILESCALE;
	platformBox->xSize = X_TILESCALE * 3;
	if (inputObject->ObjectID == MOVING_PLATFORM_HOR)
	{
		inputObject->arg1 = (int)platformBox->xPos;
	}
	else
	{
		inputObject->arg1 = (int)platformBox->yPos;
	}

	inputObject->arg2 = bound;

	if (inputObject->arg1 > inputObject->arg2)
	{
		inputObject->arg2 = inputObject->arg1;
		inputObject->arg1 = bound;
		inputObject->Action = 2;
	}
	else
	{
		inputObject->Action = 1;
	}

	inputObject->arg3 = abs(speed);
	inputObject->arg4 = abs(timer);
	platformBox->solid = SOLID;
	platformBox->flag = ONLY_BODIES;
	addPhysics(inputObject, false, GameWorld);

	return inputObject;
}


int UpdateHorizontalPlatform(Object *platform, World *GameWorld)
{
	PhysicsBox *platformBox = getBox(platform);
	float ease = 14.0;

	float midPoint = (float)(platform->arg1 + platform->arg2) / 2;
	float maxSpeed = (float)platform->arg3;

	float currentPos = platformBox->xPos;


	// accelerate
	if (platform->Action == 1)
	{
		platformBox->xVelocity += (maxSpeed - platformBox->xVelocity) / ease;

		if (maxSpeed - platformBox->xVelocity < 0.1 || currentPos > midPoint)
		{
			platform->Action = 3;
			platformBox->xVelocity = maxSpeed;
		}
	}
	else if (platform->Action == 2)
	{
		platformBox->xVelocity += (-maxSpeed - platformBox->xVelocity) / ease;

		if (maxSpeed + platformBox->xVelocity < 0.1 || currentPos < midPoint)
		{
			platform->Action = 4;
			platformBox->xVelocity = -maxSpeed;
		}
	}

	// wait until at destination
	if (platform->Action > 2)
	{
		float dest;
		if (platform->Action == 3)
		{
			dest = (float)platform->arg2;
		}
		else
		{
			dest = (float)platform->arg1;
		}

		platformBox->xVelocity = fClamp((dest - currentPos) / ease, -maxSpeed, maxSpeed);

		// reached dest
		if (fabs(currentPos - dest) < 0.01) 
		{
			platformBox->xPos = dest;
			platformBox->xVelocity = 0.0;
			platform->Action = 0;
			startTimer(platform->arg4, platform, GameWorld);
		}
	}

	// Wait to change direction
	if (platform->Action == 0)
	{
		if (timerExpired(platform, GameWorld))
		{
			platform->Action = (currentPos < midPoint) ? 1 : 2;
		}
	}

	return LEMON_SUCCESS;
}



int UpdateVerticalPlatform(Object *platform, World *GameWorld)
{
	PhysicsBox *platformBox = getBox(platform);
	float ease = 14.0;

	float midPoint = (float)(platform->arg1 + platform->arg2) / 2;
	float maxSpeed = (float)platform->arg3;

	float currentPos = platformBox->yPos;


	// accelerate
	if (platform->Action == 1)
	{
		platformBox->yVelocity += (maxSpeed - platformBox->yVelocity) / ease;

		if (maxSpeed - platformBox->yVelocity < 0.1 || currentPos > midPoint)
		{
			platform->Action = 3;
		}
	}
	else if (platform->Action == 2)
	{
		platformBox->yVelocity += (-maxSpeed - platformBox->yVelocity) / ease;

		if (maxSpeed + platformBox->yVelocity < 0.1 || currentPos < midPoint)
		{
			platform->Action = 4;
		}
	}

	// wait until at destination
	if (platform->Action > 2)
	{
		float dest;
		if (platform->Action == 3)
		{
			dest = (float)platform->arg2;
		}
		else
		{
			dest = (float)platform->arg1;
		}

		platformBox->yVelocity = fClamp((dest - currentPos) / ease, -maxSpeed, maxSpeed);

		// reached dest
		if (fabs(currentPos - dest) < 0.01) 
		{
			platformBox->yPos = dest;
			platformBox->yVelocity = 0.0;
			platform->Action = 0;
			startTimer(platform->arg4, platform, GameWorld);
		}
	}

	// Wait to change direction
	if (platform->Action == 0 && timerExpired(platform, GameWorld))
	{
		platform->Action = (currentPos < midPoint) ? 1 : 2;
	}

	return LEMON_SUCCESS;
}


int UpdateDoor(Object *Door, World *GameWorld)
{
	// arg1, arg2: [x/y]Pos of destination

	Object *player = GameWorld->Player.PlayerPtr;
	if (player == NULL || Door == NULL)
	{
		return MISSING_DATA;
	}

	if (PlayerInteractingWithBox(getBox(Door), GameWorld) && player->State == DEFAULT_STATE)
	{
		float savedXPos = player->ObjectBox.xPos;
		float savedYPos = player->ObjectBox.yPos;

		GoToObject(player, Door->Parent);

		if (GetCollidingObject(getBox(player), &GameWorld->ObjectList) != NULL)
		{
			SayText("The door seems to be blocked on the other side.", NO_PORTRAIT, BASIC_TEXT, GameWorld);
		}
		else
		{
			// SayTextOption("Enter the Door?", "Test_Face", BASIC_FLIP, GameWorld, 3, 
			// 	"Yes", Event_TeleportPlayerToExitDoor(Door->Parent, GameWorld), 
			// 	"No", NO_ACTION,
			// 	"hm... lemme think about it", PlayCutscene("TEST_SCENE_2", GameWorld));

			TextBox *text = SayTextOption("Enter the Door?", "Test_Face", BASIC_FLIP, GameWorld);
			AddTextOption(text, "Yes", Event_TeleportPlayerToExitDoor(Door->Parent, GameWorld), GameWorld);
			AddTextOption(text, "No", NO_ACTION, GameWorld);
			AddTextOption(text, "hm... lemme think about it", PlayCutscene("TEST_SCENE_2", GameWorld), GameWorld);
		}

		GoTo(player, savedXPos, savedYPos);
	}

	return LEMON_SUCCESS;
} 


int TeleportPlayerToExitDoor(Object *Door, World *GameWorld)
{	
	if (GameWorld == NULL || Door == NULL || GameWorld->Player.PlayerPtr == NULL)
	{
		return MISSING_DATA;
	}

	PlayerData *Player = &GameWorld->Player;

	GoToObject(Player->PlayerPtr, Door);

	PlaySound("Objects/DoorOpen", 1.0, OBJECT_SFX);
			
	ResetPlayer(Player);

	return LEMON_SUCCESS;
}


int UpdateLevelDoor(Object *Door, World *GameWorld)
{
	// arg1: Level to load
	// arg2, arg3: X/Y for Player at start of level

	Object *player = GameWorld->Player.PlayerPtr;

	if (Door == NULL || player == NULL)
	{
		return MISSING_DATA;
	}

	if (PlayerInteractingWithBox(getBox(Door), GameWorld) && player->State == DEFAULT_STATE)
	{
		SayText("It's a door... \nIt eminates a strange glow.", NO_PORTRAIT, BASIC_TEXT, GameWorld);
		char phrase[MAX_TEXT_LENGTH] = {0};
		snprintf(phrase, MAX_TEXT_LENGTH, "This Door will send you to level %d!", Door->arg1);
		SayTextAndTriggerEvent(phrase, NO_PORTRAIT, BASIC_TEXT, GameWorld, SwitchLevelAndSetPos(Door->arg1, (float)Door->arg2, (float)Door->arg3, GameWorld));
	}


	return LEMON_SUCCESS;
} 


int ApplyFriction(PhysicsBox *inputBox, float forwardFriction, float xFriction, float yFriction)
{
	if (inputBox == NULL)
	{
		return MISSING_DATA;
	}

	if (forwardFriction > 0.0)
	{
		inputBox->forwardVelocity *= forwardFriction;
	}

	if (xFriction > 0.0)
	{
		inputBox->xVelocity *= xFriction;
		inputBox->PhysicsXVelocity *= 0.98;
	}

	if (yFriction > 0.0)
	{
		inputBox->yVelocity *= yFriction;
		inputBox->PhysicsYVelocity *= 0.98;
	}

	if (fabs(inputBox->xVelocity) < 0.001)
	{
		inputBox->xVelocity = 0.0;
	}

	if (fabs(inputBox->yVelocity) < 0.001)
	{
		inputBox->yVelocity = 0.0;
	}

	if (fabs(inputBox->PhysicsXVelocity) < 0.001)
	{
		inputBox->PhysicsXVelocity = 0.0;
	}

	if (fabs(inputBox->PhysicsYVelocity) < 0.001)
	{
		inputBox->PhysicsYVelocity = 0.0;
	}

	if (fabs(inputBox->forwardVelocity) < 0.001)
	{
		inputBox->forwardVelocity = 0.0;
	}
		

	return LEMON_SUCCESS;
}


FuncResult GoTo(Object *inputObject, float destX, float destY)
{
	if (inputObject == NULL)
	{
		return MISSING_DATA;
	}

	PhysicsBox *inputBox = getBox(inputObject);

	inputBox->xPos = destX;
	inputBox->yPos = destY;
	inputBox->prevXPos = destX;
	inputBox->prevYPos = destY;
	
	return LEMON_SUCCESS;
}

FuncResult GoToObject(Object *input, Object *dest)
{
	if (input == NULL || dest == NULL)
	{
		return MISSING_DATA;
	}

	PhysicsBox *inputBox = getBox(input);
	PhysicsBox *destBox = getBox(dest);

	inputBox->xPos = destBox->xPos + ((destBox->xSize - inputBox->xSize) / 2);
	inputBox->yPos = destBox->yPos + ((destBox->ySize - inputBox->ySize) / 2);
	inputBox->prevXPos = inputBox->xPos;
	inputBox->prevYPos = inputBox->yPos;
	
	return LEMON_SUCCESS;
}


FuncResult GoToWithCollision(Object *inputObject, float destX, float destY, World *GameWorld)
{
	if (inputObject == NULL)
	{
		return MISSING_DATA;
	}


	GoTo(inputObject, destX, destY);

	PhysicsBox *inputBox = getBox(inputObject);


	if (GameWorld == NULL || inputBox->solid == UNSOLID)
	{
		return MISSING_DATA;
	}

	ResolveAllXCollision(inputBox, GameWorld);
	ResolveAllYCollision(inputBox, GameWorld);


	return LEMON_SUCCESS;
}


FuncResult SetXPosition(Object *inputObject, float newXPos)
{
	if (inputObject == NULL)
	{
		return MISSING_DATA;
	}

	PhysicsBox *inputBox = getBox(inputObject);

	inputBox->xPos = newXPos;
	inputBox->prevXPos = newXPos;

	return LEMON_SUCCESS;
}


FuncResult SetYPosition(Object *inputObject, float newYPos)
{
	if (inputObject == NULL)
	{
		return MISSING_DATA;
	}

	PhysicsBox *inputBox = getBox(inputObject);

	inputBox->yPos = newYPos;
	inputBox->prevYPos = newYPos;

	return LEMON_SUCCESS;
}

FuncResult centerOnXY(Object *input, float xPos, float yPos)
{
	if (input == NULL)
	{
		return MISSING_DATA;
	}

	PhysicsBox *inputBox = getBox(input);
	inputBox->xPos = xPos - (inputBox->xSize / 2);
	inputBox->yPos = yPos - (inputBox->ySize / 2);

	return LEMON_SUCCESS;
}

FuncResult centerOnMouse(Object *input, Camera inputCamera)
{
	if (input == NULL)
	{
		return MISSING_DATA;
	}

	PhysicsBox *inputBox = getBox(input);

	if (getDisplayLayer(input) == HUD)
	{
		inputBox->xPos = getMouseX() - (inputBox->xSize / 2);
		inputBox->yPos = getMouseY() - (inputBox->ySize / 2);
	}
	else
	{
		inputBox->xPos = getMouseXCam(inputCamera) - (inputBox->xSize / 2);
		inputBox->yPos = getMouseYCam(inputCamera) - (inputBox->ySize / 2);
	}
	
	
	return LEMON_SUCCESS;
}

FuncResult PointObjectTowards(Object *inputObject, Object *pointDestination)
{
	if (pointDestination == NULL)
	{
		return MISSING_DATA;
	}

	float destX = pointDestination->ObjectBox.xPos + (pointDestination->ObjectBox.xSize / 2);
	float destY = pointDestination->ObjectBox.yPos + (pointDestination->ObjectBox.ySize / 2);

	PointObjectToXY(inputObject, destX, destY);

	return LEMON_SUCCESS;
}


FuncResult PointObjectToMouse(Object *inputObject, World *GameWorld)
{
	if (GameWorld == NULL)
	{
		return MISSING_DATA;
	}

	if (getDisplayLayer(inputObject) == HUD)
	{
		PointObjectToXY(inputObject, getMouseX(), getMouseY());
	}
	else
	{
		PointObjectToXY(inputObject, getMouseXCam(GameWorld->MainCamera), getMouseYCam(GameWorld->MainCamera));
	}

	return LEMON_SUCCESS;
}


FuncResult PointObjectToXY(Object *inputObject, float xPos, float yPos)
{
	if (inputObject == NULL)
	{
		return MISSING_DATA;
	}

	float originX = inputObject->ObjectBox.xPos + (inputObject->ObjectBox.xSize / 2);
	float originY = inputObject->ObjectBox.yPos + (inputObject->ObjectBox.ySize / 2);

	double newDirection = atan2(xPos - originX, yPos - originY) * RADIAN_TO_DEGREE_PI;

	inputObject->ObjectBox.direction = newDirection;


	return LEMON_SUCCESS;
}


FuncResult RotateObject(Object *inputObject, float rotationDegrees)
{
	if (inputObject == NULL)
	{
		return MISSING_DATA;
	}

	float newDirection = inputObject->ObjectBox.direction + rotationDegrees;

	if (rotationDegrees >= 360.0)
	{
		rotationDegrees -= 360.0;
	}
	else if (rotationDegrees < 0.0)
	{
		rotationDegrees += 360.0;
	}


	inputObject->ObjectBox.direction = newDirection;


	return LEMON_SUCCESS;
}


FuncResult SetObjectDirection(Object *inputObject, float rotationDegrees)
{
	if (inputObject == NULL)
	{
		return MISSING_DATA;
	}

	if (rotationDegrees >= 360.0)
	{
		rotationDegrees -= 360.0;
	}
	else if (rotationDegrees < 0.0)
	{
		rotationDegrees += 360.0;
	}

	inputObject->ObjectBox.direction = rotationDegrees;

	if (fabs(DEFAULT_DIRECTION - inputObject->ObjectBox.direction) < 0.001)
	{
		inputObject->ObjectBox.direction = DEFAULT_DIRECTION;
	}

	return LEMON_SUCCESS;
}


FuncResult SetSize(Object *input, float xSize, float ySize)
{
	if (input == NULL || xSize < 0 || ySize < 0)
	{
		return INVALID_DATA;
	}

	input->ObjectBox.xSize = xSize;
	input->ObjectBox.ySize = ySize;

	return LEMON_SUCCESS;
}

// Method for centering object size increase and handling player collisions
FuncResult ChangeXSizeBy(int change, Object *inputObject, World *GameWorld)
{
	if (inputObject == NULL)
	{
		return MISSING_DATA;
	}

	PhysicsBox *inputBox = getBox(inputObject);
	float changeHalf = change / 2;

	inputBox->xSize += change;
	inputBox->xPos -= changeHalf;

	if (GameWorld == NULL || change == 0 || inputBox->solid == UNSOLID)
	{
		return EXECUTION_UNNECESSARY;
	}

	ResolveAllXCollision(inputBox, GameWorld);
	
	return LEMON_SUCCESS;
}


FuncResult ChangeYSizeBy(int change, Object *inputObject, World *GameWorld)
{
	if (inputObject == NULL)
	{
		return MISSING_DATA;
	}

	PhysicsBox *inputBox = getBox(inputObject);
	float changeHalf = change / 2;

	inputBox->ySize += change;
	inputBox->yPos -= changeHalf;

	if (GameWorld == NULL || change == 0 || inputBox->solid == UNSOLID)
	{
		return EXECUTION_UNNECESSARY;
	}


	ResolveAllYCollision(inputBox, GameWorld);
	
	return LEMON_SUCCESS;
}


FuncResult setScaleSize(Object *input, float sizePercentage)
{
	if (sizePercentage < 0.001 || sizePercentage > 100.0)		// 1.0 is normal size, 100.0 is 100 times larger
	{
		return INVALID_DATA;
	}

	DisplayData *inputDisplay = getDisplay(input);

	inputDisplay->size = sizePercentage;

	return LEMON_SUCCESS;
}

FuncResult changeScaleSize(Object *input, float sizePercentage)
{
	DisplayData *inputDisplay = getDisplay(input);

	return setScaleSize(input, sizePercentage + inputDisplay->size);
}

FuncResult smoothSizeChangeTo(Object *input, float desiredSize, float rate)
{
	DisplayData *inputDisplay = getDisplay(input);

	if (rate < 0.1 || desiredSize < 0.0001)
	{
		return INVALID_DATA;
	}

	if (fabs(inputDisplay->size - desiredSize) < 0.001)
	{
		inputDisplay->size = desiredSize;
		return EXECUTION_UNNECESSARY;
	}

	return changeScaleSize(input, (desiredSize - inputDisplay->size) / rate);
}

FuncResult matchBoxToDisplayDimensions(Object *input)
{
	DisplayData *inputDisplay = getDisplay(input);

	Sprite *sprite = inputDisplay->spriteBuffer;

	if (sprite == NULL || sprite == EngineSettings.DefaultTexture)
	{
		return MISSING_DATA;
	}

	input->ObjectBox.xSize = (int)(sprite->width * inputDisplay->size);
	input->ObjectBox.ySize = (int)(sprite->height * inputDisplay->size);

	return LEMON_SUCCESS;
}


float DistanceBetween(Object *Source, Object *Target)
{
	if (Source == NULL || Target == NULL)
	{
		return -1.0;
	}

	PhysicsBox *box1 = getBox(Source);
	PhysicsBox *box2 = getBox(Target);

	float xDiff = (box2->xPos + (box2->xSize / 2)) - (box1->xPos + (box1->xSize / 2));
	float yDiff = (box2->yPos + (box2->ySize / 2)) - (box1->yPos + (box1->ySize / 2));

	return sqrt( (xDiff * xDiff) + (yDiff * yDiff));
}

float DistanceToPoint(Object *Source, float xTarget, float yTarget)
{
	if (Source == NULL)
	{
		return -1.0;
	}

	PhysicsBox *box1 = getBox(Source);

	float xDiff = xTarget - (box1->xPos + (box1->xSize / 2));
	float yDiff = yTarget - (box1->yPos + (box1->ySize / 2));

	return sqrt( (xDiff * xDiff) + (yDiff * yDiff));
}

float DistanceBetweenPoints(float xSource, float ySource, float xTarget, float yTarget)
{
	float xDiff = xTarget - xSource;
	float yDiff = yTarget - ySource;

	return sqrt( (xDiff * xDiff) + (yDiff * yDiff));
}


bool onScreen(Object *inputObject, World *GameWorld)
{
	if (inputObject == NULL || GameWorld == NULL)
	{
		return false;
	}

	float camX = -(GameWorld->MainCamera.width >> 1);
	float camY = -(GameWorld->MainCamera.height >> 1);
	PhysicsBox *objBox = getBox(inputObject);

	if (getDisplayLayer(inputObject) != HUD)
	{
		camX +=	GameWorld->MainCamera.CameraX;
		camY += GameWorld->MainCamera.CameraY;
	}

	float camXRight = camX + GameWorld->MainCamera.width;
	float camYTop = camY + GameWorld->MainCamera.height;

	if (objBox->xPos > camXRight || objBox->xPos + objBox->xSize < camX || objBox->yPos > camYTop || objBox->yPos + objBox->ySize < camY)
	{
		return false;
	}

	return true;
}


bool MouseOverlappingBox(Object *input, Camera inputCam)
{
	if (input == NULL)
	{
		return false;
	}

	PhysicsBox mouseBox = {0};

	mouseBox.xSize = 1;
	mouseBox.ySize = 1;
	
	if (getDisplayLayer(input) != HUD)
	{
		mouseBox.xPos = getMouseXCam(inputCam);
		mouseBox.yPos = getMouseYCam(inputCam);
	}
	else
	{
		mouseBox.xPos = getMouseX();
		mouseBox.yPos = getMouseY();
	}
	
	return CheckBoxOverlapsBoxBroad(getBox(input), &mouseBox);
}

bool MouseOverlappingSprite(Object *input, Camera inputCam)
{
	DisplayData *inputDisplay = getDisplay(input);

	if (inputDisplay == NULL || input == NULL || inputDisplay->spriteBuffer == NULL)
	{
		return false;
	}

	PhysicsBox inputBox = input->ObjectBox;
	int renderMode = inputDisplay->RenderModeOverride == DEFAULT_TO_SPRITE ? inputDisplay->spriteBuffer->RenderMode : inputDisplay->RenderModeOverride;

	if (renderMode == SINGLE)
	{
		inputBox.xPos = inputBox.xPos + (inputBox.xSize / 2) - (inputDisplay->spriteBuffer->width >> 1);
		inputBox.xSize = inputDisplay->spriteBuffer->width;
		inputBox.yPos = inputBox.yPos + (inputBox.ySize / 2) - (inputDisplay->spriteBuffer->height >> 1);
		inputBox.ySize = inputDisplay->spriteBuffer->height;
	}


	inputBox.xPos += inputDisplay->spriteXOffset;
	inputBox.yPos += inputDisplay->spriteYOffset;


	PhysicsBox mouseBox = {0};
	mouseBox.xSize = 1;
	mouseBox.ySize = 1;

	if (getDisplayLayer(input) != HUD)
	{
		mouseBox.xPos = getMouseXCam(inputCam);
		mouseBox.yPos = getMouseYCam(inputCam);
	}
	else
	{
		mouseBox.xPos = getMouseX();
		mouseBox.yPos = getMouseY();
	}

	return CheckBoxOverlapsBoxBroad(&inputBox, &mouseBox);
}

bool MouseClickedObject(Object *input, Camera inputCam)
{
	if (input == NULL)
	{
		return false;
	}

	return MouseOverlappingBox(input, inputCam) && (ButtonPressed(MOUSE_LEFT));
}


static int depthCounter = 0;

int MoveObject(Object *inputObject, World *GameWorld)
{
	if (inputObject == NULL || GameWorld == NULL)	
	{ 
		return MISSING_DATA; 
	}

	if ((inputObject->ParentLink & POSITION_LINK) && inputObject->Parent != NULL)	// If this object must follow its parent, there is no need to perform movement/collision
	{
		return ACTION_DISABLED;
	}

	depthCounter = 0;

	moveObjectX(inputObject, GameWorld);
	moveObjectY(inputObject, GameWorld);
	moveObjectForward(inputObject, GameWorld);

	// this is a hack, but it fixes the case where a platform is moving with gravity (eg. down) and the subject lands on the platform before it has moved for this tick
	//redoGroundCheck(inputObject, GameWorld);

	return LEMON_SUCCESS;
}


int moveObjectX(Object *input, World *GameWorld)
{
	PhysicsBox *box = getBox(input);
	
	if (fabs(box->xVelocity) < 0.0001)
	{
		return EXECUTION_UNNECESSARY;
	}

	box->xPos += box->xVelocity;

	if (box->solid != UNSOLID && HasPhysics(input, GameWorld) && LEMON_COLLISION_PHYSICS)	
	{
		ResolveAllXCollision(box, GameWorld);
	}

	
	return LEMON_SUCCESS;
}



int moveObjectY(Object *input, World *GameWorld)
{
	PhysicsBox *box = getBox(input);
	
	if (fabs(box->yVelocity) < 0.0001)
	{
		return EXECUTION_UNNECESSARY;
	}


	box->yPos += box->yVelocity;

	if (box->solid != UNSOLID && HasPhysics(input, GameWorld) && LEMON_COLLISION_PHYSICS)
	{
		ResolveAllYCollision(box, GameWorld);
	}


	return LEMON_SUCCESS;
}


int moveObjectForward(Object *input, World *GameWorld)
{
	PhysicsBox *movingBox = getBox(input);

	if (fabs(movingBox->forwardVelocity) < 0.0001)
	{
		return EXECUTION_UNNECESSARY;
	}

	// Unsolid objects do not have to do collision detection so it skips the rest of the function by moving all steps instantly
	if (!LEMON_COLLISION_PHYSICS || movingBox->solid == UNSOLID || !HasPhysics(input, GameWorld))
	{
		movingBox->xPos += (movingBox->forwardVelocity * sin(movingBox->direction * DEGREE_TO_RADIAN_PI)) + movingBox->xVelocity;
		movingBox->yPos += (movingBox->forwardVelocity * cos(movingBox->direction * DEGREE_TO_RADIAN_PI)) + movingBox->yVelocity;
		
		return LEMON_SUCCESS;
	}
	
	return resolveForwardCollision(movingBox, GameWorld);
}

bool CheckBoxOverlapsBoxBroad(PhysicsBox *inputBox, PhysicsBox *compareBox)
{
	if (inputBox == compareBox || inputBox->xSize < 1 || inputBox->ySize < 1 || compareBox->xSize < 1 || compareBox->ySize < 1)
	{
		return false;
	}

	float sizeX1 = (inputBox->xSize / 2.0);
	float sizeY1 = (inputBox->ySize / 2.0);
	float sizeX2 = (compareBox->xSize / 2.0);
	float sizeY2 = (compareBox->ySize / 2.0);
	float diffX = fabs(inputBox->xPos + sizeX1 - compareBox->xPos - sizeX2);
	float diffY = fabs(inputBox->yPos + sizeY1 - compareBox->yPos - sizeY2);
	
	return (diffX < sizeX1 + sizeX2 && diffY < sizeY1 + sizeY2);
}


bool OverlapComparison_CircleCircle(PhysicsBox *circle1, PhysicsBox *circle2)
{
	float radius = circle1->ySize / 2.0;	
	float circleCenterX = circle1->xPos + radius;
	float circleCenterY = circle1->yPos + radius;

	float compareRadius = circle2->ySize / 2.0;
	float compareCenterX = circle2->xPos + compareRadius;
	float compareCenterY = circle2->yPos + compareRadius;

	float distX = circleCenterX - compareCenterX;
  	float distY = circleCenterY - compareCenterY;
  	float distance = (distX + distY);

	if (distance >= (radius + compareRadius))
	{
		return false;
	}
	else 
	{
		return true;
	}
}

bool OverlapComparison_BoxCircle(PhysicsBox *box, PhysicsBox *circle)
{
	float radius = circle->ySize / 2.0;
	float circleCenterX = circle->xPos + radius;
	float circleCenterY = circle->yPos + radius;

	float compareEdgeX = circleCenterX;
	float compareEdgeY = circleCenterY;

	if (circleCenterX < box->xPos)         
	{
		compareEdgeX = box->xPos;     
	}
  	else if (circleCenterX > box->xPos + box->xSize) 
  	{
  		compareEdgeX = box->xPos + box->xSize;  
  	}
  	if (circleCenterY < box->yPos)         
  	{
  		compareEdgeY = box->yPos;      // top edge
  	}
  	else if (circleCenterY > box->yPos + box->ySize) 
  	{
  		compareEdgeY = box->yPos + box->ySize;   // bottom edge
  	}


 	float distX = fabs(circleCenterX - compareEdgeX);
  	float distY = fabs(circleCenterY - compareEdgeY);
  	float distance = (distX + distY);


  	if (distance <= radius) 
  	{
   	 	return true;
  	}
  	else
  	{
  		return false;
  	}
}

bool OverlapComparison_SlopeCircle(PhysicsBox *slope, PhysicsBox *circle)
{
	float radius = (float)(circle->ySize / 2);
	float circleCenterX = circle->xPos + radius;
	float circleCenterY = circle->yPos + radius;


	// check center of circle first
	if (pointOverlapsWithSlope(circleCenterX, circleCenterY, slope))
	{
		return true;
	}

	if (radius < 2)
	{
		return false;
	}

	float point1X;
	float point1Y;
	float point2X;
	float point2Y;

	if (slope->xFlip == 1)
	{
		point1X = slope->xPos + slope->xSize;
	 	point1Y = slope->yPos;
	 	point2X = slope->xPos + slope->xSize; 
		point2Y = slope->yPos + slope->ySize;
	}
	else
	{
		point1X = slope->xPos;
	 	point1Y = slope->yPos;
	 	point2X = slope->xPos; 
		point2Y = slope->yPos + slope->ySize;
	}

	if (circleOverlapsWithLine(point1X, point1Y, point2X, point2Y, circleCenterX, circleCenterY, radius))
	{
		return true;
	}

	if (slope->yFlip == 1)
	{
		point1X = slope->xPos;
	 	point1Y = slope->yPos;
	 	point2X = slope->xPos + slope->xSize; 
		point2Y = slope->yPos;
	}
	else
	{
		point1X = slope->xPos;
	 	point1Y = slope->yPos + slope->ySize;
	 	point2X = slope->xPos + slope->xSize; 
		point2Y = slope->yPos + slope->ySize;
	}

	if (circleOverlapsWithLine(point1X, point1Y, point2X, point2Y, circleCenterX, circleCenterY, radius))
	{
		return true;
	}

	if (slope->yFlip + slope->xFlip != 0)
	{
		point1X = slope->xPos;
	 	point1Y = slope->yPos;
	 	point2X = slope->xPos + slope->xSize; 
		point2Y = slope->yPos + slope->ySize;
	}
	else
	{
		point1X = slope->xPos;
	 	point1Y = slope->yPos + slope->ySize;
	 	point2X = slope->xPos + slope->xSize; 
		point2Y = slope->yPos;
	}

	if (circleOverlapsWithLine(point1X, point1Y, point2X, point2Y, circleCenterX, circleCenterY, radius))
	{
		return true;
	}

	return false;
}

bool pointOverlapsWithSlope(float x, int y, PhysicsBox *slope)
{
	float slopeRight = slope->xPos + slope->xSize;
	float slopeTop = slope->yPos + slope->ySize;

	float point1X;
	float point1Y;
	float point2X;
	float point2Y;

	if (slope->xFlip == 1)
	{
		if (x > slopeRight)
		{
			return false;
		}

		point1X = slope->xPos;
		point2X = slopeRight;
	}
	else
	{
		if (x < slope->xPos)
		{
			return false;
		}

		point1X = slopeRight;
		point2X = slope->xPos;
	}

	if (slope->yFlip == 1)
	{
		if (y < slope->yPos)
		{
			return false;
		}

		point1Y = slope->yPos;
		point2Y = slopeTop;
	}
	else
	{
		if (y > slopeTop)
		{
			return false;
		}

		point1Y = slopeTop;
		point2Y = slope->yPos;
	}

	bool isLeft = ((point2X - point1X)*(y - point1Y)) - ((point2Y - point1Y)*(x - point1X)) > 0;

	if (slope->xFlip + slope->yFlip != 0)
	{
		return !isLeft;
	}
	else
	{
		return isLeft;
	}
}

bool circleOverlapsWithLine(float x1, float y1, float x2, float y2, float circleCenterX, float circleCenterY, float radius)
{
	float distX = x1 - x2;
	float distY = y1 - y2;
	float len = sqrt( (distX*distX) + (distY*distY) );

	if (len < 0.01)
	{
		return true;
	}

	float dot = ( ((circleCenterX-x1) * (x2-x1)) + ((circleCenterY-y1) * (y2-y1)) ) / pow(len, 2);

	float closestX = x1 + (dot * (x2-x1));
	float closestY = y1 + (dot * (y2-y1));

	if ((closestX > x1) == (closestX > x2) && (closestY > y1) == (closestY > y2)) 
	{
		return false;
	}

	distX = closestX - circleCenterX;
	distY = closestY - circleCenterY;
	float distance = sqrt( (distX*distX) + (distY*distY) );

	return distance <= radius;
}



bool CheckBoxOverlapsBox(PhysicsBox *inputBox, PhysicsBox *compareBox)
{
	if (inputBox == NULL || compareBox == NULL)
	{
		return false;
	}

	if (inputBox == compareBox || inputBox->xSize < 1 || inputBox->ySize < 1 || compareBox->xSize < 1 || compareBox->ySize < 1)
	{
		return false;
	}

	if (compareBox->shape == CIRCLE)
	{
		PhysicsBox *temp = inputBox;
		inputBox = compareBox;
		compareBox = temp;
	}

	if (inputBox->shape == CIRCLE)
	{
		if (compareBox->shape == CIRCLE)
		{
			return OverlapComparison_CircleCircle(inputBox, compareBox);
		}
		else if (compareBox->shape == FLAT_SLOPE)
		{
			return OverlapComparison_SlopeCircle(compareBox, inputBox);
		}
		else
		{
			return OverlapComparison_BoxCircle(compareBox, inputBox);
		}
	}


	float inputX = inputBox->xPos;
	float inputXRight = inputBox->xPos + inputBox->xSize;
	float inputY = inputBox->yPos;
	float inputYTop = inputBox->yPos + inputBox->ySize;

	float compareX = compareBox->xPos;
	float compareXRight = compareBox->xPos + compareBox->xSize;
	float compareY = compareBox->yPos;
	float compareYTop = compareBox->yPos + compareBox->ySize;

	if (inputBox->shape == FLAT_SLOPE)
	{
		if (inputBox->xFlip == 1)
		{
			inputYTop = compareBox->xSize - inputBox->xPos + compareBox->xPos;
		}
		else
		{
			inputYTop = inputBox->xSize + inputBox->xPos - compareBox->xPos;
		}
		
		inputYTop = fClamp((inputYTop * (inputBox->ySize/inputBox->xSize)), 0, inputBox->ySize);

		if (inputBox->yFlip == -1)
		{
			inputY = inputBox->ySize - inputYTop + inputBox->yPos;
			inputYTop = inputBox->ySize;
		}
		
		inputYTop += inputBox->yPos;
	} 

	if (compareBox->shape == FLAT_SLOPE)
	{
		if (compareBox->xFlip == 1)
		{
			compareYTop = inputBox->xSize + inputBox->xPos - compareBox->xPos;
		}
		else
		{
			compareYTop = compareBox->xSize + compareBox->xPos - inputBox->xPos;
		}
		
		compareYTop = fClamp((compareYTop * (compareBox->ySize/compareBox->xSize)), 0, compareBox->ySize);

		if (compareBox->yFlip == -1)
		{
			compareY = compareBox->ySize - compareYTop + compareBox->yPos;
			compareYTop = compareBox->ySize;
		}
		
		compareYTop += compareBox->yPos;
	}


	return !(inputY >= compareYTop || inputYTop <= compareY || inputX >= compareXRight || inputXRight <= compareX);
}


bool CheckBoxCollidesBox(PhysicsBox *inputBox, PhysicsBox *compareBox)
{
	if (inputBox == NULL || compareBox == NULL)
	{
		return false;
	}

	if (compareBox->collideLayer != inputBox->collideLayer)
	{
		return false;
	}

	if (CheckBoxOverlapsBox(inputBox, compareBox) == false)
	{
		return false;
	}


	switch(inputBox->flag)
	{
		case IGNORE_SOLID:
			if (compareBox->solid == SOLID)
			{
				return false;
			}
			break;

		case IGNORE_SELF:
			if (compareBox->solid == inputBox->solid)
			{
				return false;
			}
			break;

		case ONLY_BODIES:
			if (compareBox->solid != BODY)
			{
				return false;
			}
			break;

		default:
		break;
	}

	switch(compareBox->flag)
	{
		case IGNORE_SOLID:
			if (inputBox->solid == SOLID)
			{
				return false;
			}
			break;

		case IGNORE_SELF:
			if (compareBox->solid == inputBox->solid)
			{
				return false;
			}
			break;

		case ONLY_BODIES:
			if (inputBox->solid != BODY)
			{
				return false;
			}
			break;

		case GET_IGNORED:
			return false;

		default:
		break;
	}


	switch(inputBox->solid)
	{		
		case JUMP_THROUGH:
		{
			if (compareBox->yVelocity > inputBox->yVelocity || compareBox->crouch == true || compareBox->prevYPos < (inputBox->prevYPos + inputBox->ySize - 1) )
			{
				return false;
			}
		} break;

		case UNSOLID:
		return false;

		case BODY:
		if (compareBox->solid == BODY)
		{
			return false;
		}
		break;

		default:
		break;
	}


	switch(compareBox->solid)
	{
		case JUMP_THROUGH:
		{
			if (inputBox->yVelocity > compareBox->yVelocity || inputBox->crouch == true || inputBox->prevYPos < (compareBox->prevYPos + compareBox->ySize - 1) )
			{
			 	return false;
			}
		} break;

		case UNSOLID:
		return false;
			
		default:
		break;
	}


	return true;
}


PhysicsBox* CheckForGround(Object *input, PhysicsComponent *phys, World *GameWorld)
{
	if (!LEMON_COLLISION_PHYSICS || input == NULL || input->ObjectBox.solid == UNSOLID)
	{
		return NULL;
	}

	PhysicsBox *box = getBox(input);

	float xPos = box->xPos;
	float yPos = box->yPos;
	float gravityY = GameWorld->GlobalGravityY;
	float gravityX = GameWorld->GlobalGravityX;

	bool movingAgainstGravity = (gravityY * box->yVelocity < 0.0) || (gravityX * box->xVelocity < 0.0);

	// if moving against gravity, skip checking for ground
	if (!movingAgainstGravity)
	{
		box->xPos += fClamp((gravityX * 4.0), -32.0, 32.0);
		box->yPos += fClamp((gravityY * 4.0), -32.0, 32.0);

		if (phys->GroundBox != NULL)
		{
			// if there was a ground referenced previously, move the distance it has moved to see if reconnection is possible; with a limit on distance
			PhysicsBox *prevGround = phys->GroundBox;

			// dont move if it goes against gravity
			float xDistance = fClamp((prevGround->xPos - prevGround->prevXPos), -64.0, 64.0);
			if ((xDistance < 0.0) == (gravityX < 0.0))
			{
				box->xPos += xDistance;
			}

			float yDistance = fClamp((prevGround->yPos - prevGround->prevYPos), -64.0, 64.0);
			if ((yDistance < 0.0) == (gravityY < 0.0))
			{
				box->yPos += yDistance;
			}
		}

		if (phys->GroundBox == NULL || !CheckBoxCollidesBox(box, phys->GroundBox))
		{
			Object *GroundObject = GetCollidingObject(box, &GameWorld->ObjectList);
			if (GroundObject != NULL)
			{
				phys->GroundBox = getBox(GroundObject);
			}
			else
			{
				phys->GroundBox = NULL;
			}
		}

		box->xPos = xPos;
		box->yPos = yPos;


		if (phys->GroundBox != NULL)
		{ 
			if (phys->inAir > 0)
			{
				if (fabs(box->PhysicsXVelocity) > 0.001)
				{
					box->xVelocity = 0.0;
				}

				if (fabs(box->PhysicsYVelocity) > 0.001)
				{
					box->yVelocity = 0.0;
				}
			}

			phys->inAir = 0;
			
			AssignDirection(box, phys->GroundBox);

			return phys->GroundBox;
		}
	}

	// If no ground box is detected, you are in the air

	phys->GroundBox = NULL;

	phys->inAir++;

	if (phys->inAir > 99)
	{
		phys->inAir = 100;

		// Falling for a long time!
	}

	// glide to correct direction
	box->direction += (DEFAULT_DIRECTION - box->direction) / 5.0;

	if (fabs(box->direction - DEFAULT_DIRECTION) < 0.001)
	{
		box->direction = DEFAULT_DIRECTION;
	}
	
	return NULL;
}



int AssignDirection(PhysicsBox *inputBox, PhysicsBox *compareBox)
{
	if (inputBox == NULL || compareBox == NULL)
	{
		return MISSING_DATA;
	}

	
	switch (compareBox->shape)
	{
		case FLAT_SLOPE:
		{
			if (compareBox->xSize < 1 || compareBox->ySize < 1)
			{
				inputBox->direction = DEFAULT_DIRECTION;
				break;
			}

			// Check against flat side
			int difference = (int)(inputBox->prevYPos - compareBox->yPos);

			if ( (compareBox->yFlip == 1 && difference < -inputBox->ySize + 1) || (compareBox->yFlip == -1 && difference > compareBox->ySize - 1))
			{
				inputBox->direction = DEFAULT_DIRECTION;
				break;
			}

			float slope = (float)compareBox->ySize/(float)compareBox->xSize;
			float slopeFloor;

			if (compareBox->xFlip == 1)
			{
				slopeFloor = ((inputBox->xPos + inputBox->xSize - compareBox->xPos) * slope);
			}
			else
			{
				slopeFloor = ((compareBox->xSize - (inputBox->xPos - compareBox->xPos)) * slope);
			}

			if (compareBox->yFlip == -1)
			{
				slopeFloor = compareBox->ySize - slopeFloor;
			}

			if (slopeFloor < 0.0 || slopeFloor > compareBox->ySize)
			{
				inputBox->direction = DEFAULT_DIRECTION;
				break;
			}
			
			
			inputBox->direction = (RADIAN_90 - ((atan(slope))) * compareBox->xFlip) * RADIAN_TO_DEGREE_PI;
			
		} break;


		default:
			inputBox->direction = DEFAULT_DIRECTION;
			break;
	}

	return LEMON_SUCCESS;
}


bool objectsOverlap(Object *inputObject, Object *otherObject)
{
	if (inputObject == NULL || otherObject == NULL)
	{
		return false;
	}

	return CheckBoxOverlapsBox(getBox(inputObject), getBox(otherObject));
}


int resolveForwardCollision(PhysicsBox *movingBox, World *GameWorld)
{
	ObjectManager *ObjectList = &GameWorld->ObjectList;

	// step and count set-up
	float orientation = (movingBox->forwardVelocity > 0.0) ? 1.0 : -1.0;
	double sinVal = sin(movingBox->direction * DEGREE_TO_RADIAN_PI);
	double cosVal = cos(movingBox->direction * DEGREE_TO_RADIAN_PI);

	if (fabs(sinVal) < 0.1)
	{
		sinVal = 0.0;
	}

	if (fabs(cosVal) < 0.1)
	{
		cosVal = 0.0;
	}

	float xStep = (orientation * sinVal);
	float yStep = (orientation * cosVal);
	int travelCount = (int)fabs(movingBox->forwardVelocity);
	float remnant = fabs(movingBox->forwardVelocity) - floor(fabs(movingBox->forwardVelocity));
	if (remnant > 0.001)
	{
		travelCount++;
	}

	float lastStepX, lastStepY;

	// regular collision
	Object *currentObject = NULL;
	depthCounter++;

	while (travelCount > 0)
	{
		lastStepX = movingBox->xPos;
		lastStepY = movingBox->yPos;

		if (travelCount == 1 && remnant > 0.001)
		{
			yStep *= remnant;
			xStep *= remnant;
		}

		movingBox->yPos += yStep;
		movingBox->xPos += xStep;

		currentObject = GetCollidingObject(movingBox, ObjectList);

		for (int collideCycle = 0; collideCycle < COLLISION_CYCLES && currentObject != NULL; collideCycle++)
		{
			PhysicsBox *collideBox = getBox(currentObject);

			if (evaluateIfCollidePush(movingBox, collideBox) && depthCounter < COLLISION_DEPTH)
			{
				float tempVelocity = collideBox->forwardVelocity;
				double tempDirection = collideBox->direction;
				float collideXPos = collideBox->xPos;
				float collideYPos = collideBox->yPos;

				
				collideBox->forwardVelocity = orientation * travelCount;
				collideBox->direction = movingBox->direction;

				moveObjectForward(currentObject, GameWorld);

				collideBox->direction = tempDirection;
				collideBox->forwardVelocity = tempVelocity;

				if (CheckBoxCollidesBox(movingBox, collideBox))
				{
					movingBox->yPos = lastStepY;
					movingBox->xPos = lastStepX;
					collideBox->xPos = collideXPos;
					collideBox->yPos = collideYPos;

					ApplyForwardPhysics(movingBox, collideBox);

					return LEMON_SUCCESS;
				}
			
			}
			else
			{
				// edge tolerance
				int slopeClimb = 5;

				while (slopeClimb > 0 && CheckBoxCollidesBox(movingBox, collideBox))
				{
					movingBox->xPos -= GameWorld->GlobalGravityX;
					movingBox->yPos -= GameWorld->GlobalGravityY;
					slopeClimb--;
				}

				if (CheckBoxCollidesBox(movingBox, collideBox))
				{
					movingBox->yPos = lastStepY;
					movingBox->xPos = lastStepX;

					ApplyForwardPhysics(movingBox, collideBox);

					return LEMON_SUCCESS;
				}
			}
			

			currentObject = GetCollidingObject(movingBox, ObjectList);
		}

		travelCount--;
	}

	return LEMON_SUCCESS;
}



int ApplyForwardPhysics(PhysicsBox *inputBox, PhysicsBox *physicsBox)
{
	if (inputBox == NULL || physicsBox == NULL)
	{
		return MISSING_DATA;
	}

	double sinVal = sin(inputBox->direction * DEGREE_TO_RADIAN_PI);
	double cosVal = cos(inputBox->direction * DEGREE_TO_RADIAN_PI);

	float forwardX = inputBox->forwardVelocity * sinVal;
	float forwardY = inputBox->forwardVelocity * cosVal;

	float physicsBoxXVel = physicsBox->xVelocity;
	float physicsBoxYVel = physicsBox->yVelocity;

	if (fabs(physicsBox->forwardVelocity) > 0.1)
	{
		physicsBoxXVel += physicsBox->forwardVelocity * sin(physicsBox->direction * DEGREE_TO_RADIAN_PI);
		physicsBoxYVel += physicsBox->forwardVelocity * cos(physicsBox->direction * DEGREE_TO_RADIAN_PI);
	}

	float newVelocity = 0.0;

	if (fabs(physicsBoxXVel) > 0.01 && fabs(sinVal) > 0.001 && (physicsBoxXVel > 0.1) == (forwardX > 0.1))
	{
		newVelocity += physicsBoxXVel * sinVal;
	}

	if (fabs(physicsBoxYVel) > 0.01 && fabs(cosVal) > 0.001 && (physicsBoxYVel > 0.1) == (forwardY > 0.1))
	{
		newVelocity += physicsBoxYVel * cosVal;
	}


	inputBox->forwardVelocity = newVelocity;

	return LEMON_SUCCESS;
}


int ResolveAllXCollision(PhysicsBox *movingBox, World *GameWorld)
{
	if (movingBox == NULL || GameWorld == NULL)
	{
		return MISSING_DATA;
	}


	int count = 0;
	ObjectManager *ObjectList = &GameWorld->ObjectList;

	Object *currentObject = GetCollidingObject(movingBox, ObjectList);

	while (currentObject != NULL && count < COLLISION_CYCLES)
	{
		PhysicsBox *collideBox = getBox(currentObject);
		if (evaluateIfCollidePush(movingBox, collideBox))
		{
			float prevXPos = collideBox->xPos;
			float prevYPos = collideBox->yPos;

			SolidType prevSolid = movingBox->solid;

			ResolveXCollision(collideBox, movingBox, GameWorld);

			movingBox->solid = UNSOLID;
			ResolveAllXCollision(collideBox, GameWorld);
			movingBox->solid = prevSolid;

			if (GetCollidingObject(collideBox, ObjectList) != NULL)
			{
				collideBox->xPos = prevXPos;
				collideBox->yPos = prevYPos;
				ResolveXCollision(movingBox, collideBox, GameWorld);
			}
		}
		else
		{
			ResolveXCollision(movingBox, collideBox, GameWorld);
		}
		

		currentObject = GetCollidingObject(movingBox, ObjectList);

		count++;
	}


	return LEMON_SUCCESS;
}


int ResolveXCollision(PhysicsBox *movingBox, PhysicsBox *compareBox, World *GameWorld)
{
	if (movingBox == NULL || compareBox == NULL || compareBox == movingBox)
	{
		return MISSING_DATA;
	}


	int objXRight = compareBox->xPos + compareBox->xSize;
	int ObjXCenter = compareBox->xPos + (compareBox->xSize / 2);

	int prevXPosInt = movingBox->prevXPos;

	switch(compareBox->solid)
	{
		case JUMP_THROUGH:
		case UNSOLID:
			return EXECUTION_UNNECESSARY;

		default:
			break;
	}

	switch(compareBox->shape)
	{
		case CIRCLE:
		{
			if (movingBox->shape == CIRCLE)
			{
				float radius = (float)(movingBox->ySize / 2);
				float compareRadius = (float)(compareBox->ySize / 2);

				float prevDistX = (movingBox->prevXPos + (movingBox->xSize / 2)) - (compareBox->xPos + (compareBox->xSize / 2));
				float prevDistY = (movingBox->prevYPos + (movingBox->ySize / 2)) - (compareBox->yPos + (compareBox->ySize / 2));
				float direction = atan2(prevDistX, prevDistY);

				movingBox->xPos = compareBox->xPos + ((radius + compareRadius) * sin(direction));
			}
			else
			{
				if (prevXPosInt < ObjXCenter)
				{
					movingBox->xPos = compareBox->xPos - movingBox->xSize;
				}
				else
				{
					movingBox->xPos = compareBox->xPos + compareBox->xSize;
				}
			}
		} break;

		// Y = X * (ySize/xSize)
		case FLAT_SLOPE:
		{
			if (compareBox->xFlip == 1)
			{
				if (prevXPosInt >= objXRight)
				{
					movingBox->xPos = compareBox->xPos + compareBox->xSize;
					break;
				}
			}
			else
			{
				if (prevXPosInt + movingBox->xSize <= compareBox->xPos)
				{
					movingBox->xPos = compareBox->xPos - movingBox->xSize;
					break;
				}
			}

			float slope = ((float)compareBox->ySize/(float)compareBox->xSize);
			float slopeFloor;

			if (compareBox->xFlip == 1)
			{
				slopeFloor = (movingBox->xPos + movingBox->xSize - compareBox->xPos) * slope;
			}
			else
			{
				slopeFloor = (compareBox->xSize - movingBox->xPos + compareBox->xPos) * slope;
			}

			slopeFloor = fClamp(slopeFloor, 0.0, compareBox->ySize);

			if (compareBox->yFlip == -1)
			{
				slopeFloor = compareBox->ySize - slopeFloor - movingBox->ySize;
			}

			movingBox->yPos = slopeFloor + compareBox->yPos; 


			if (GetCollidingObject(movingBox, &GameWorld->ObjectList) != NULL)
			{
				ClimbSlope(movingBox, GameWorld);
			}

			return LEMON_SUCCESS;
		} break;

		default:
		{
			if (prevXPosInt < ObjXCenter)
			{
				movingBox->xPos = compareBox->xPos - movingBox->xSize;
			}
			else
			{
				movingBox->xPos = compareBox->xPos + compareBox->xSize;
			}
		} break;
	}

	ApplyXPhysics(movingBox, compareBox);


	return LEMON_SUCCESS;
}


int ApplyXPhysics(PhysicsBox *inputBox, PhysicsBox *physicsBox)
{
	if (inputBox == NULL || physicsBox == NULL)
	{
		return MISSING_DATA;
	}

	if ((inputBox->xVelocity > 0.0) == (physicsBox->xVelocity > 0.0))
	{
		inputBox->xVelocity = physicsBox->xVelocity;
	}
	else
	{
		inputBox->xVelocity = 0.0;
	}

	inputBox->PhysicsXVelocity = 0.0;


	return LEMON_SUCCESS;
}


int ResolveAllYCollision(PhysicsBox *movingBox, World *GameWorld)
{
	if (movingBox == NULL || GameWorld == NULL)
	{
		return MISSING_DATA;
	}
	
	ObjectManager *ObjectList = &GameWorld->ObjectList;

	int count = 0;
	Object *currentObject = GetCollidingObject(movingBox, ObjectList);

	while (currentObject != NULL && count < COLLISION_CYCLES)
	{
		PhysicsBox *collideBox = getBox(currentObject);

		if (evaluateIfCollidePush(movingBox, collideBox))
		{
			float prevXPos = collideBox->xPos;
			float prevYPos = collideBox->yPos;
			SolidType prevSolid = movingBox->solid;

			ResolveYCollision(collideBox, movingBox);

			movingBox->solid = UNSOLID;
			ResolveAllYCollision(collideBox, GameWorld);
			movingBox->solid = prevSolid;

			if (GetCollidingObject(collideBox, ObjectList) != NULL)
			{
				collideBox->xPos = prevXPos;
				collideBox->yPos = prevYPos;
				ResolveYCollision(movingBox, collideBox);
			}
		}
		else
		{
			ResolveYCollision(movingBox, collideBox);
		}

		currentObject = GetCollidingObject(movingBox, ObjectList);

		count++;
	}


	return LEMON_SUCCESS;
}


int ResolveYCollision(PhysicsBox *movingBox, PhysicsBox *compareBox)
{
	if (movingBox == NULL || compareBox == NULL || movingBox == compareBox)
	{
		return MISSING_DATA;
	}


	int ObjYCenter = compareBox->yPos + (compareBox->ySize / 2);

	int prevYPosInt = movingBox->prevYPos;

	switch(compareBox->solid)
	{
		case JUMP_THROUGH:
		{
			if (movingBox->yVelocity > compareBox->yVelocity || movingBox->crouch == true)
			{
				return EXECUTION_UNNECESSARY;
			}
		} break;

		case UNSOLID:
			return EXECUTION_UNNECESSARY;

		default:
			break;
	}


	switch(compareBox->shape)
	{
		case CIRCLE:
		{
			if (movingBox->shape == CIRCLE)
			{
				float radius = (float)(movingBox->ySize / 2);
				float compareRadius = (float)(compareBox->ySize / 2);

				float prevDistX = (movingBox->prevXPos + (movingBox->xSize / 2)) - (compareBox->xPos + (compareBox->xSize / 2));
				float prevDistY = (movingBox->prevYPos + (movingBox->ySize / 2)) - (compareBox->yPos + (compareBox->ySize / 2));
				float direction = atan2(prevDistX, prevDistY);

				movingBox->yPos = compareBox->yPos + ((radius + compareRadius) * cos(direction));
			}
			else
			{
				if (prevYPosInt < ObjYCenter)
				{
					movingBox->yPos = compareBox->yPos - movingBox->ySize;
				}
				else
				{
					movingBox->yPos = compareBox->yPos + compareBox->ySize;
				}
			}
		} break;


		case FLAT_SLOPE:
		{
			if (compareBox->yFlip == 1 && prevYPosInt + movingBox->ySize < compareBox->yPos)
			{
				movingBox->yPos = (compareBox->yPos - movingBox->ySize);
				break;
			}
			else if (compareBox->yFlip == -1 && prevYPosInt >= compareBox->yPos + compareBox->ySize)
			{
				movingBox->yPos = compareBox->yPos + compareBox->ySize;
				break;
			}
		

			// If movingBox is halfway off edge, floor of slope continues to be calculated as Y = X * slope
			// So here it is reset to the expected maximum if it over
			float slope = ((float)compareBox->ySize/(float)compareBox->xSize);
			float slopeFloor;

			if (compareBox->xFlip == 1)
			{
				slopeFloor = (movingBox->xPos + movingBox->xSize - compareBox->xPos) * slope;
			}
			else
			{
				slopeFloor = (compareBox->xSize - movingBox->xPos + compareBox->xPos) * slope;
			}

			slopeFloor = clamp(slopeFloor, 0, compareBox->ySize - 1);

			if (compareBox->yFlip == -1)
			{
				slopeFloor = compareBox->ySize - slopeFloor - movingBox->ySize;
			}

			movingBox->yPos = slopeFloor + compareBox->yPos; 	
		} break;

		default:
		{
			if (prevYPosInt < ObjYCenter)
			{
				movingBox->yPos = compareBox->yPos - movingBox->ySize;
			}
			else
			{
				movingBox->yPos = compareBox->yPos + compareBox->ySize;
			}

		} break;

	}


	ApplyYPhysics(movingBox, compareBox);

	return LEMON_SUCCESS;
}


int ApplyYPhysics(PhysicsBox *inputBox, PhysicsBox *physicsBox)
{
	if (inputBox == NULL || physicsBox == NULL)
	{
		return MISSING_DATA;
	}

	if ((inputBox->yVelocity > 0.0) == (physicsBox->yVelocity > 0.0))
	{
		inputBox->yVelocity = physicsBox->yVelocity;
	}
	else 
	{	
		inputBox->yVelocity = 0.0;
	}

	inputBox->PhysicsYVelocity = 0.0;

	return LEMON_SUCCESS;
}


int ResolveAllXCollisionsByPush(PhysicsBox *movingBox, World *GameWorld)
{
	if (movingBox == NULL || GameWorld == NULL)
	{
		return MISSING_DATA;
	}

	ObjectManager *ObjectList = &GameWorld->ObjectList;
	Object *collideObject = GetCollidingObject(movingBox, ObjectList);
	int i = 0;

	while (collideObject != NULL && i < 16)
	{
		ResolveXCollision(getBox(collideObject), movingBox, GameWorld);

		collideObject = GetCollidingObject(movingBox, ObjectList);	
		i++;
	}


	return LEMON_SUCCESS;
}


int ResolveAllYCollisionsByPush(PhysicsBox *movingBox, ObjectManager *ObjectList)
{
	if (movingBox == NULL || ObjectList == NULL)
	{
		return MISSING_DATA;
	}


	Object *collideObject = GetCollidingObject(movingBox, ObjectList);
	int i = 0;

	while (collideObject != NULL && i < 16)
	{
		ResolveYCollision(getBox(collideObject), movingBox);

		collideObject = GetCollidingObject(movingBox, ObjectList);	
		i++;
	}


	return LEMON_SUCCESS;
}


bool evaluateIfCollidePush(PhysicsBox *movingBox, PhysicsBox *collideBox)
{
	if (movingBox == NULL || collideBox == NULL)
	{
		return false;
	}

	if (movingBox->flag == IMPACT_COLLISION)
	{
		return false;
	}


	int canPush = (movingBox->solid != PUSHABLE_SOLID) || (collideBox->solid != BODY);
	int collidePushable = collideBox->solid == PUSHABLE_SOLID || collideBox->solid == BODY;
	
	
	return (movingBox->flag == PUSH_COLLISION || (canPush && collidePushable) );
}


int ClimbSlope(PhysicsBox *inputBox, World *GameWorld)
{		
	if (inputBox == NULL || GameWorld == NULL)
	{
		return MISSING_DATA;
	}

	float savedForwardVelocity = inputBox->forwardVelocity;
	double savedDirection = inputBox->direction;

	float velocity = inputBox->xVelocity + inputBox->PhysicsXVelocity;

	if (fabs(velocity) < 0.1)
	{
		return EXECUTION_UNNECESSARY;
	}

	inputBox->xPos = inputBox->prevXPos;
	inputBox->yPos = inputBox->prevYPos;
	inputBox->direction = DEFAULT_DIRECTION;
	inputBox->forwardVelocity = velocity;

	resolveForwardCollision(inputBox, GameWorld);

	inputBox->forwardVelocity = savedForwardVelocity;
	inputBox->direction = savedDirection;

	return LEMON_SUCCESS;
}