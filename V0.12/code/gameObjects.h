// Object Creation
// Creates new instance of an object and puts at the end of the object list
Object* AddObject(World *GameWorld, int objectID, float xPos, float yPos, int arg1, int arg2, int arg3);

void InitialiseObject(Object *newObject, int arg1, int arg2, int arg3, World *GameWorld);

Object* AddNamedObject(World *GameWorld, const char name[], int objectID, float xPos, float yPos);

Object* AddObjectWithParent(World *GameWorld, Object *ParentObject, int objectID, float xPos, float yPos, int arg1, int arg2, int arg3);

Object* AddParticle(World *GameWorld, ParticleSubType animation, float xPos, float yPos, int particleLifeTime);

Object* AddParticleOnObject(World *GameWorld, ParticleSubType animation, Object *input, float xPos, float yPos, int particleLifeTime);

Object* cloneObject(Object *input, World *GameWorld);


// Initialises a new empty object to the object list
Object* getNewObject(ObjectType objectID, ObjectManager *ObjectList);

int InitialiseGenericObject(Object *inputObject, ObjectType objectID, ObjectManager *ObjectList);

void clearObjectData(Object *input);

SpriteSet* loadSpriteSet(ObjectManager *ObjectList, int ObjectID);


int SetObjectName(Object *inputObject, const char name[]);

Object* FindObject(const char name[], World *GameWorld);

Object* GetObjectWithIndex(int index, World *GameWorld);

void InitialiseObjectCache(ObjectReferenceCache *input, const char name[]);

Object* FindObjectWithCache(ObjectReferenceCache *input, World *GameWorld);


int snapPositionToTileGrid(Object *input);


PhysicsBox* createPhysicsBox(SolidType inputSolid);

PhysicsBox* getBox(Object *input);

int resetPhysicsBox(PhysicsBox *input);

bool setCollideLayer(Object *input, Layer newLayer);

DisplayData* createDisplayData(RenderMode startRenderMode);

int resetDisplayData(DisplayData *input);

DisplayData* getDisplay(Object *input);

Layer getDisplayLayer(Object *input);

bool setDisplayLayer(Object *input, Layer newLayer);

RenderMode getRenderModeOverride(Object *input);

RenderMode getRenderMode(Object *input);

bool setRenderModeOverride(Object *input, RenderMode newMode);

double getDisplayDirection(Object *input);

bool setTransparency(Object *input, float transparency);

bool changeTransparency(Object *input, float transparency);

float getTransparency(Object *input);

bool hideObject(Object *input);

bool showObject(Object *input);

bool toggleHidden(Object *input);

bool setRotateMode(Object *input, RotationMode mode);

int getSubType(Object *input);

int setSubType(Object *input, int subType);



// Helper function to set an object to a moving platform type 
Object* InitialiseMovingPlatform(Object *inputObject, int bound, int speed, int timer, World *GameWorld);

int InitialiseParticle(Object *particle, int animation, int particleLifeTime, World *GameWorld);


// Object Attribute Modifiers
int switchObjectSprite(int spriteID, Object *inputObject);

int switchObjectSpriteByName(const char spriteName[], Object *inputObject);


Object* deleteObject(Object *input, ObjectManager *objController);

void deleteAssociatedFrameFunction(Object *input, ObjectManager *ObjectList);

void deleteAllObjects(ObjectManager *objectList);

void deleteLevelObjects(ObjectManager *ObjectList);


int MarkObjectForDeletion(Object *inputObject);

int MarkObjectReferenceForDeletion(ObjectReference input);

bool ObjectDeleted(ObjectReference input);

bool ObjectMatchesReference(ObjectReference ref, Object *compare);

void SetObjectReference(ObjectReference *input, Object *obj);

void ClearObjectReference(ObjectReference *input);

Object* GetObject(ObjectReference input);


void IncrementDrawPriority(ObjectManager *objectList, Object *input);

void DecrementDrawPriority(ObjectManager *objectList, Object *input);


// Sets given object to end of object list to give it layer priority when being drawn
void SetDrawPriorityToFront(ObjectManager *objController, Object *input);

// Sets given object to start of object list to put it on the back layer when being drawn
void SetDrawPriorityToBack(ObjectManager *objController, Object *input);



// Core Object Functionality
FuncResult UpdateObjects(World *GameWorld);


int ObjectBehaviour(World *GameWorld, Object *inputObject);

int UpdateObjectDisplays(World *GameWorld, float deltaTime);

int UpdateObjectDisplay(Object *inputObject, float deltaTime, World *GameWorld);


void updatePreviousPositions(ObjectManager *ObjectList);

void ResetPreviousPosition(Object *input);

void ClearObjectRenderQueue(ObjectManager *ObjectList);

int updateObjectsState(ObjectManager *ObjectList, World *GameWorld);

int UpdatePhysicsState(Object *inputObject, World *GameWorld);

int applyMagnetisation(PhysicsBox *inputBox, PhysicsBox *GroundBox, World *GameWorld);

int ResolvePhysicsObjects(World *GameWorld);

int UpdateParentChildLink(Object *inputObject);


FuncResult UpdateObjectsFrame(World *GameWorld);

int ExecuteFrameUpdateFunction(FrameUpdateFunction *inputFunction, World *GameWorld);

int AddFrameUpdateFunction(TriggerableFunction FunctionPointer, Object *inputObject, ObjectManager *ObjectList);

int deleteAllFrameUpdateFunctions(ObjectManager *ObjectList);


int ApplyFriction(PhysicsBox *inputBox, float forwardFriction, float xFriction, float yFriction);


int MoveObject(Object *inputObject, World *GameWorld);

int moveObjectX(Object *input, World *GameWorld);

int moveObjectY(Object *input, World *GameWorld);

int moveObjectForward(Object *input, World *GameWorld);



// Object Behaviour
int EnemyAI(Object *enemy, World *GameWorld);

int UpdateCoin(Object *coin, World *GameWorld);

int UpdateSpring(Object *spring, World *GameWorld);


int UpdateParticle(World *GameWorld, Object *particle);

int CustomParticleBehaviour(World *GameWorld, Object *particle);


int UpdateGateSwitch(Object *gateSwitch, World *GameWorld);

int toggleGateSwitch(Object *gateSwitch, World *GameWorld);

int UpdateVerticalGate(Object *door, World *GameWorld);

int UpdateHorizontalGate(Object *gate, World *GameWorld);

int gateControl(Object *gate, ObjectManager *objectList);


int UpdateHorizontalPlatform(Object *platform, World *GameWorld);

int UpdateVerticalPlatform(Object *platform, World *GameWorld);


int UpdateDoor(Object *Door, World *GameWorld);

int TeleportPlayerToExitDoor(Object *Door, World *GameWorld);

int UpdateLevelDoor(Object *Door, World *GameWorld);




// Convenience Functions
FuncResult GoTo(Object *inputObject, float destX, float destY);

FuncResult GoToObject(Object *input, Object *dest);

FuncResult GoToWithCollision(Object *inputObject, float destX, float destY, World *GameWorld);

FuncResult SetXPosition(Object *inputObject, float newXPos);

FuncResult SetYPosition(Object *inputObject, float newYPos);

FuncResult centerOnXY(Object *input, float xPos, float yPos);

FuncResult centerOnMouse(Object *input, Camera inputCamera);


FuncResult PointObjectTowards(Object *inputObject, Object *pointDestination);

FuncResult PointObjectToMouse(Object *inputObject, World *GameWorld);

FuncResult PointObjectToXY(Object *inputObject, float xPos, float yPos);


FuncResult RotateObject(Object *inputObject, float rotationDegrees);

FuncResult SetObjectDirection(Object *inputObject, float rotationDegrees);


FuncResult SetSize(Object *input, float xSize, float ySize);

FuncResult ChangeXSizeBy(int change, Object *inputObject, World *GameWorld);

FuncResult ChangeYSizeBy(int change, Object *inputObject, World *GameWorld);

FuncResult setScaleSize(Object *input, float sizePercentage);

FuncResult changeScaleSize(Object *input, float sizePercentage);

FuncResult smoothSizeChangeTo(Object *input, float desiredSize, float rate);

FuncResult matchBoxToDisplayDimensions(Object *input);


float DistanceBetween(Object *Source, Object *Target);

float DistanceToPoint(Object *Source, float xTarget, float yTarget);

float DistanceBetweenPoints(float xSource, float ySource, float xTarget, float yTarget);


bool onScreen(Object *inputObject, World *GameWorld);


bool MouseOverlappingBox(Object *input, Camera inputCam);

bool MouseOverlappingSprite(Object *input, Camera inputCam);

bool MouseClickedObject(Object *input, Camera inputCam);




// Collision Detection
bool CheckBoxCollidesBox(PhysicsBox *inputBox, PhysicsBox *compareBox);

bool CheckBoxOverlapsBoxBroad(PhysicsBox *inputBox, PhysicsBox *compareBox);

bool CheckBoxOverlapsBox(PhysicsBox *inputBox, PhysicsBox *compareBox);

bool pointOverlapsWithSlope(float x, int y, PhysicsBox *slope);

bool circleOverlapsWithLine(float x1, float y1, float x2, float y2, float circleCenterX, float circleCenterY, float radius);

bool OverlapsObject(Object *inputObject, Object *otherObject);


bool evaluateIfCollidePush(PhysicsBox *movingBox, PhysicsBox *collideBox);


// Collision Resolution
int ResolveAllXCollision(PhysicsBox *movingBox, World *GameWorld);


int ResolveXCollision(PhysicsBox *movingBox, PhysicsBox *compareBox, World *GameWorld);


int ApplyXPhysics(PhysicsBox *inputBox, PhysicsBox *physicsBox);


int ResolveAllYCollision(PhysicsBox *movingBox, World *GameWorld);


int ResolveYCollision(PhysicsBox *movingBox, PhysicsBox *compareBox);


int ApplyYPhysics(PhysicsBox *inputBox, PhysicsBox *physicsBox);


int ResolveAllXCollisionsByPush(PhysicsBox *movingBox, World *GameWorld);


int ResolveAllYCollisionsByPush(PhysicsBox *movingBox, ObjectManager *ObjectList);


int resolveForwardCollision(PhysicsBox *movingBox, World *GameWorld);

int ApplyForwardPhysics(PhysicsBox *inputBox, PhysicsBox *physicsBox);


PhysicsBox* CheckForGround(Object *input, PhysicsComponent *phys, World *GameWorld);


void redoGroundCheck(Object *input, World *GameWorld);


int AssignDirection(PhysicsBox *inputBox, PhysicsBox *compareBox);


int ClimbSlope(PhysicsBox *inputBox, World *GameWorld);

