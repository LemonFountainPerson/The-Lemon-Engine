EXPORT void InitialiseObjectManager(ObjectManager *newController);

void ClearObjectManager(ObjectManager *ObjectList);

void deleteAllObjects(ObjectManager *objectList);

void deleteLevelObjects(ObjectManager *ObjectList);

void deleteAllEnvironmentObjects(ObjectManager *ObjectList);


void InitialiseBSPTree(BSPTree *input);

void DeleteBSPNode(BSPNode *node);

int ClearBSPTree(BSPTree *input);

int BSPComparison(PhysicsBox *inputBox, BSPNode *node);

int BuildBSPTree(BSPTree *input, Object *firstObject);

BSPNode* BuildSubBSPTree(SDL_FRect nodeArea, int height, char axis, int totalObjects, Object *firstObject);

int AddObjectToBSPTree(Object *input, BSPTree *tree);

int RemoveObjectFromBSPTree(Object *input, BSPTree *tree);

void renderBSPNode(BSPNode *input, Camera inputCamera, SDL_Renderer *Screen);


// Collision Detection
Object* GetCollidingStaticObject(PhysicsBox *inputBox, ObjectManager *ObjectList);

Object* GetCollidingObject(PhysicsBox *inputBox, ObjectManager *ObjectList); // accurate to the last tick

Object* GetCollidingObjectFull(PhysicsBox *inputBox, ObjectManager *ObjectList);	// slower but technically more accurate

Object* GetOverlappingObject(PhysicsBox *inputBox, ObjectManager *ObjectList);

Object* GetOverlappingObjectType(PhysicsBox *inputBox, int overlapObjectID, ObjectManager *objectList);



int InitialiseComponents(ObjectManager *ObjectList);

void InitialiseComponentList(ComponentList *input);

int removeComponents(Object *input, ObjectManager *ObjectList);

ComponentType* addComponent(Object *input, ComponentList *List);

int removeComponent(Object *input, ObjectManager *ObjectList, ComponentList *List);

ComponentType* getComponentWithIndex(int index, ComponentList *List);
	
ComponentType* getComponent(Object *input, ComponentList *List);

int UpdateComponents(Object *input, World *GameWorld);


GameEvent* addObjectEvent(Object *input, World *GameWorld);

GameEvent* getObjectEvent(Object *input, World *GameWorld);

bool hasObjectEvent(Object *input, World *GameWorld);

void triggerObjectEvent(Object *input, World *GameWorld);

void ObjectEventTriggerOnce(Object *input, bool triggerOnce, World *GameWorld);


ConditionalStatement* addObjectCondition(Object *input, World *GameWorld);

ConditionalStatement* getObjectCondition(Object *input, World *GameWorld);

bool hasObjectCondition(Object *input, World *GameWorld);

bool ObjectConditionIsTrue(Object *input, World *GameWorld);


PhysicsComponent* addPhysics(Object *input, bool gravity, World *GameWorld);

PhysicsComponent* addPhysicsDefault(Object *input, World *GameWorld);

PhysicsComponent* getPhysicsComponent(Object *input, World *GameWorld);

bool HasPhysics(Object *input, World *GameWorld);

bool HasGravity(Object *input, World *GameWorld);

PhysicsBox* getPhysicsGroundBox(Object *input, World *GameWorld);

int getPhysicsAirTime(Object *input, World *GameWorld);

void UpdatePhysicsComponent(Object *input, World *GameWorld);


Polygon* addPolygon(Object *input, World *GameWorld, int numOfVertices, ...);

Polygon* addQuad(Object *input, World *GameWorld);

Polygon* getPolygon(Object *input, World *GameWorld);

void movePolygonVertex(Object *input, int vertex, float newX, float newY, World *GameWorld);

SDL_Vertex* getPolygonVertex(Object *input, int vertex, World *GameWorld);


ObjectHealth* addObjectHealth(Object *input, int Health, GroupType group, World *GameWorld);

ObjectHealth* addObjectHealthWithHitbox(Object *input, int Health, GroupType group, Rectangle2D rect, World *GameWorld);

ObjectHealth* getObjectHealth(Object *input, World *GameWorld);

GroupType GetGroupAffiliation(Object *input, World *GameWorld);

bool InflictDamage(int damage, Object *target, World *GameWorld);

bool IsHurt(Object *input, World *GameWorld);

int GetCurrentHealth(Object *input, World *GameWorld);


ParryAbility* addParryAbility(Object *input, int cooldown, int parryLength, World *GameWorld);

bool isParrying(Object *input, World *GameWorld);

bool ifParryingThenHitParry(Object *input, World *GameWorld);

bool hitParry(Object *input, World *GameWorld);

bool activateParry(Object *input, World *GameWorld);


HurtBox* addHurtBox(Object *input, Object *owner, int damage, int lifetime, bool piercing, bool attachToOwner, Rectangle2D rect, World *GameWorld);

void ApplyKnockBack(float force, double direction, Object *target);

void UpdateHurtBox(Object *input, World *GameWorld);


int addTileMap(Object *input, int centerTileX, int centerTileY, int tileSize, World *GameWorld);

TileMap* getTileMap(Object *input, World *GameWorld);


int startTimer(int ticks, Object *input, World *GameWorld);

int startTimerSeconds(float seconds, Object *input, World *GameWorld);

bool timerExpired(Object *input, World *GameWorld);

Uint64 checkTimer(Object *input, World *GameWorld);

Timer* getTimer(Object *input, World *GameWorld);

int endTimer(Object *input, World *GameWorld);

void pauseTimers(ComponentData *data, World *GameWorld);


int startStopWatch(Object *input, World *GameWorld);

float checkStopWatch(Object *input, World *GameWorld);

void pauseStopWatch(Object *input, World *GameWorld);

void unpauseStopWatch(Object *input, World *GameWorld);

float endStopWatch(Object *input, World *GameWorld);


ObjectNetworking* addObjectNetworking(Object *input, int TrackedID, World *GameWorld);

int getObjectTrackedID(Object *input, World *GameWorld);