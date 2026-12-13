#include "LemonEngine.h"

void InitialiseObjectManager(ObjectManager *newController)
{
	if (newController == NULL)
	{
		return;
	}

	newController->lastObject = NULL;
	newController->firstObject = NULL;
	InitialiseSpriteSetList(&newController->spriteSets);
	newController->availableSlots = NULL;
	newController->FrameUpdates = NULL;

	InitialiseComponents(newController);
	
	Object *objects = newController->Objects;

	int i = EngineSettings.MaxObjects - 1;
	Object *newObject = NULL;

	while (i >= 0)
	{
		newObject = &objects[i];
		clearObjectData(newObject);

		// This pointer nonsense is used to circumvent the const modifier; this should not be used elsewhere as this value should not change
		*((int *)&newObject->index) = i;

		if (newController->availableSlots != NULL)
		{
			newController->availableSlots->prevObject = newObject;
		}

		newObject->nextObject = newController->availableSlots;
		newController->availableSlots = newObject;
		i--;
	}


	InitialiseBSPTree(&newController->staticGeometry);

	return;
}

void ClearObjectManager(ObjectManager *ObjectList)
{
	if (ObjectList == NULL)
	{
		return;
	}

	// texts might be attached to objects
	RemoveObjectDebugTexts();

	ClearBSPTree(&ObjectList->staticGeometry);
	deleteAllObjects(ObjectList);	

	deleteAllSpriteSets(&ObjectList->spriteSets);

	return;
}

void InitialiseBSPTree(BSPTree *input)
{
	input->nodeCount = 1;
	input->maxHeight = 1;
	input->root = NULL;

	return;
}

int ClearBSPTree(BSPTree *input)
{
	if (input == NULL)
	{
		return MISSING_DATA;
	}

	DeleteBSPNode(input->root);
	input->root = NULL;

	input->nodeCount = 0;
	input->maxHeight = 0;

	return LEMON_SUCCESS;
}

void DeleteBSPNode(BSPNode *node)
{
	if (node == NULL)
	{
		return;
	}

	if (node->left != NULL)
	{
		DeleteBSPNode(node->left);
	}

	if (node->right != NULL)
	{
		DeleteBSPNode(node->right);
	}

	if (node->objects != NULL)
	{
		free(node->objects);
	}
	
	free(node);

	return;
}


int BSPComparison(PhysicsBox *inputBox, BSPNode *node)
{
	float position;
	float size;

	if (node->axis == 'x')
	{
		position = inputBox->xPos;
		size = inputBox->xSize;
	}
	else
	{
		position = inputBox->yPos;
		size = inputBox->ySize;
	}

	if (position > node->edgePos)
	{
		return 1;
	}
	else if (position + size < node->edgePos)
	{
		return -1;
	}
	else
	{
		return 0;
	}
}


BSPNode* MakeChildNodeWithObjects(BSPNode *parent, char side, Object **list, int count)
{
	BSPNode *child = malloc(sizeof(BSPNode));
	if (child == NULL)
	{
		return NULL;
	}

	if (list != NULL && count > 0)
	{
		child->objects = malloc(sizeof(Object *) * count);
	
		if (child->objects == NULL)
		{
			free(child);
			return NULL;
		}
		
		memcpy(child->objects, list, sizeof(Object *) * count);
	}
	else
	{
		child->objects = NULL;
	}

	child->objectCount = count;
	
	child->left = NULL;
	child->right = NULL;
	child->height = parent->height + 1;
	child->xPos = parent->xPos;
	child->yPos = parent->yPos;

	if (parent->axis == 'x')
	{
		child->axis = 'y';
		child->xSize = parent->xSize / 2.0;
		child->ySize = parent->ySize;

		if (side == 'r')
		{
			child->xPos += child->xSize;
		}

		child->edgePos = child->yPos + (child->ySize / 2.0);
	}
	else
	{
		child->axis = 'x';
		child->xSize = parent->xSize;
		child->ySize = parent->ySize / 2.0;
		
		if (side == 'r')
		{
			child->yPos += child->ySize;
		}

		child->edgePos = child->xPos + (child->xSize / 2.0);
	}
 
	return child;
}

int AddObjectToBSP(Object *input, BSPNode *node)
{
	if (input == NULL || node == NULL)
	{
		return MISSING_DATA;
	}

	int threshold = GetConVarAsInt("bsp_threshold");

	// found a leaf node
	if (node->left == NULL && node->right == NULL)
	{
		int objectCount = node->objectCount;

		float newSize;
		if (node->axis == 'x')
		{
			newSize = node->ySize / 2.0;
		}
		else
		{
			newSize = node->xSize / 2.0;
		}

		if (newSize < MINIMUM_BSP_SIZE || node->height >= BSPNODE_MAX_DEPTH || objectCount < threshold)
		{
			// if cannot/shouldn't split, then add object to this node
			Object **newList = realloc(node->objects, sizeof(Object *) * (objectCount + 1));
			if (newList == NULL)
			{
				return LEMON_ERROR;
			}

			node->objects = newList;
			node->objects[objectCount] = input;
			node->objectCount++;

			return LEMON_SUCCESS;
		}
		else
		{
			// if can split, split existing node's objects among children
			int i = 0;
			int leftIndex = 0;
			int rightIndex = 0;
			Object* leftList[objectCount];
			Object* rightList[objectCount];
			Object **objList = node->objects;

			while (i < objectCount)
			{
				int comparison = BSPComparison(getBox(objList[i]), node);
				if (comparison <= 0)
				{
					leftList[leftIndex] = objList[i];
					leftIndex++;
				}

				if (comparison >= 0)
				{
					rightList[rightIndex] = objList[i];
					rightIndex++;
				}

				i++;
			}

			if (leftIndex > 0)
			{
				node->left = MakeChildNodeWithObjects(node, 'l', leftList, leftIndex);
			}

			if (rightIndex > 0)
			{
				node->right = MakeChildNodeWithObjects(node, 'r', rightList, rightIndex);
			}

			free(node->objects);
			node->objects = NULL;
			node->objectCount = 0;
		}
	}

	// try to add object to child node(s)
	int comparison = BSPComparison(getBox(input), node);
	if (comparison >= 0)
	{
		if (node->right == NULL)
		{
			node->right = MakeChildNodeWithObjects(node, 'r', &input, 1);
		}
		else
		{
			AddObjectToBSP(input, node->right);
		}
	}

	if (comparison <= 0)
	{
		if (node->left == NULL)
		{
			node->left = MakeChildNodeWithObjects(node, 'l', &input, 1);
		}
		else
		{
			AddObjectToBSP(input, node->left);
		}
	}

	return LEMON_SUCCESS;
}

int AddObjectToBSPTree(Object *input, BSPTree *tree)
{
	if (tree == NULL || input == NULL)
	{
		return MISSING_DATA;
	}

	if (input->ObjectBox.solid == UNSOLID)
	{
		return EXECUTION_UNNECESSARY;
	}

		// should only be the case if we are placing object into root node
	if (tree->root == NULL)
	{
		BSPNode *newNode = malloc(sizeof(BSPNode));
		if (newNode == NULL)
		{
			return LEMON_ERROR;
		}

		tree->root = newNode;

		newNode->left = NULL;
		newNode->right = NULL;
		newNode->height = 0;
		newNode->axis = 'x';

		float xBound = GetConVarAsFloat("bsp_rangex");
		float yBound = GetConVarAsFloat("bsp_rangey");

		newNode->xPos = -xBound / 2.0;
		newNode->xSize = xBound;
		newNode->yPos = -yBound / 2.0;
		newNode->ySize = yBound;
		newNode->edgePos = 0.0;

		newNode->objects = malloc(sizeof(Object *));
		if (newNode->objects == NULL)
		{
			free(newNode);
			return LEMON_ERROR;
		}

		newNode->objects[0] = input;
		newNode->objectCount = 1;

		return LEMON_SUCCESS;
	}
	else
	{
		return AddObjectToBSP(input, tree->root);
	}
}


BSPNode* RemoveObjectFromLeafNode(Object *input, BSPNode *node)
{
	Object **objects = node->objects;

	if (node->objects == NULL || node->objectCount < 1 || (node->objectCount == 1 && objects[0] == input))
	{
		if (objects != NULL)
		{
			free(objects);
		}
		
		free(node);
		return NULL;
	}

	int objectIndex = 0;
	while (objectIndex < node->objectCount && objects[objectIndex] != input)
	{
		objectIndex++;
	}

	if (objectIndex >= node->objectCount)
	{
		return node;
	}

	if (objectIndex < node->objectCount - 1)
	{
		objects[objectIndex] = objects[node->objectCount - 1];
	}

	node->objectCount--;

	Object **newList = realloc(node->objects, sizeof(Object *) * node->objectCount);
	if (newList == NULL)
	{
		return node;
	}

	node->objects = newList;

	return node;
}

void CombineLeafNodes(BSPNode *parent)
{
	BSPNode *left = parent->left;
	BSPNode *right = parent->right;

	int totalCount = left->objectCount + right->objectCount;
	if (left->objects == NULL || right->objects == NULL || totalCount > GetConVarAsInt("bsp_threshold"))
	{
		return;
	}

	parent->objects = realloc(left->objects, sizeof(Object *) * totalCount);
	if (parent->objects == NULL)
	{
		return;
	}
	parent->objectCount = totalCount;
	int parentIndex = left->objectCount;

	for (int rightIndex = 0; rightIndex < right->objectCount; rightIndex++, parentIndex++)
	{
		parent->objects[parentIndex] = right->objects[rightIndex];
	}

	free(left);
	parent->left = NULL;

	free(right->objects);
	free(right);
	parent->right = NULL;

	return;
}

void MoveLeafNodeUp(BSPNode *node)
{
	BSPNode *left = node->left;
	BSPNode *right = node->right;

	if (left != NULL && left->objectCount > 0)
	{
		// move left's list up to parent node
		node->objectCount = left->objectCount;
		node->objects = left->objects;
		free(left);
		node->left = NULL;
	}
	else if (right != NULL && right->objectCount > 0)
	{
		// move right's list up to parent node
		node->objectCount = right->objectCount;
		node->objects = right->objects;
		free(right);
		node->right = NULL;
	}

	return;
}

BSPNode* RemoveObjectFromBSP(Object *input, BSPNode *node)
{
	if (input == NULL || node == NULL)
	{
		return node;
	}

	PhysicsBox *box = getBox(input);
	if (node->xPos > box->xPos + box->xSize || node->xPos + node->xSize < box->xPos || node->yPos > box->yPos + box->ySize || node->yPos + node->ySize < box->yPos)
	{
		return node;
	}

	if (node->left == NULL && node->right == NULL)
	{
		return RemoveObjectFromLeafNode(input, node);
	}

	int comparison = BSPComparison(box, node);

	if (comparison == 1)
	{
		node->right = RemoveObjectFromBSP(input, node->right);
	}
	else if (comparison == -1)
	{
		node->left = RemoveObjectFromBSP(input, node->left);
	}
	else
	{
		node->right = RemoveObjectFromBSP(input, node->right);
		node->left = RemoveObjectFromBSP(input, node->left);
	}

	// if recursive steps above deleted both branches, delete this node too
	if (node->left == NULL && node->right == NULL)
	{
		free(node);
		return NULL;
	}
	
	if (node->left != NULL && node->right != NULL)
	{
		CombineLeafNodes(node);
	}
	else
	{
		// if here, then either left or right is null but not both, and the child is a leaf node
		MoveLeafNodeUp(node);
	}

	return node;
}

int RemoveObjectFromBSPTree(Object *input, BSPTree *tree)
{
	if (tree == NULL || tree->root == NULL || input == NULL)
	{
		return MISSING_DATA;
	}

	if (input->State != STATIC_STATE)
	{
		return ACTION_DISABLED;
	}

	tree->root = RemoveObjectFromBSP(input, tree->root);

	return LEMON_SUCCESS;
}


// unused; this generates a BSP from given list of objects all at once
int BuildBSPTree(BSPTree *input, Object *firstObject)
{
	if (input == NULL || firstObject == NULL)
	{
		return MISSING_DATA;
	}

	float xBound = GetConVarAsFloat("bsp_rangex");
	float yBound = GetConVarAsFloat("bsp_rangey");

	PhysicsBox area = {0};
	area.xPos = -xBound / 2.0;
	area.yPos = -yBound / 2.0;
	area.xSize = xBound;
	area.ySize = yBound;

	int objectsInArea = 0;
	Object *current = firstObject;
	while (current != NULL)
	{
		PhysicsBox *compareBox = getBox(current);
		if (CheckBoxOverlapsBoxBroad(compareBox, &area) && CheckBoxOverlapsBox(compareBox, &area))
		{
			objectsInArea++;
		}
		current = current->nextObject;
	}
	
	SDL_FRect nodeArea;
	nodeArea.x = -xBound / 2.0;
	nodeArea.y = -yBound / 2.0;
	nodeArea.w = xBound;
	nodeArea.h = yBound;

	input->root = BuildSubBSPTree(nodeArea, 0, 'x', objectsInArea, firstObject);

	return LEMON_SUCCESS;
}

BSPNode* BuildSubBSPTree(SDL_FRect nodeArea, int height, char axis, int totalObjects, Object *firstObject)
{
	if (nodeArea.w < MINIMUM_BSP_SIZE || nodeArea.h < MINIMUM_BSP_SIZE || height > BSPNODE_MAX_DEPTH)
	{
		return NULL;
	}

	PhysicsBox area = {0};
	area.xPos = nodeArea.x;
	area.yPos = nodeArea.y;
	area.xSize = (int)nodeArea.w;
	area.ySize = (int)nodeArea.h;

	int objectsInArea = 0;
	Object *current = firstObject;
	while (current != NULL)
	{
		PhysicsBox *compareBox = getBox(current);
		if (current->State != STATIC_STATE || compareBox->solid == UNSOLID)
		{
			current = current->nextObject;
			continue;
		}

		if (CheckBoxOverlapsBoxBroad(compareBox, &area) && CheckBoxOverlapsBox(compareBox, &area))
		{
			objectsInArea++;
		}

		current = current->nextObject;
	}

	if (objectsInArea < 1)
	{
		return NULL;
	}

	BSPNode *newNode = malloc(sizeof(BSPNode));
	if (newNode == NULL)
	{
		return NULL;
	}

	newNode->left = NULL;
	newNode->right = NULL;
	newNode->objectCount = 0;
	newNode->objects = NULL;
	newNode->xPos = nodeArea.x;
	newNode->yPos = nodeArea.y;
	newNode->xSize = nodeArea.w;
	newNode->ySize = nodeArea.h;
	newNode->height = height;
	newNode->axis = axis;

	if (axis == 'x')
	{	
		newNode->edgePos = nodeArea.x + (nodeArea.w / 2.0);
	}
	else
	{
		newNode->edgePos = nodeArea.y + (nodeArea.h / 2.0);
	}

	int threshold = GetConVarAsInt("bsp_threshold");
	if (objectsInArea > threshold)
	{
		SDL_FRect left, right;
		left = nodeArea;
		right = nodeArea;

		// recursively construct a smaller node, only if a smaller subset is possible
		if (axis == 'x')
		{	
			left.w = (nodeArea.w / 2.0);
			right.x += left.w;
			right.w = left.w;

			newNode->left = BuildSubBSPTree(left, height + 1, 'y', objectsInArea, firstObject);
			newNode->right = BuildSubBSPTree(right, height + 1, 'y', objectsInArea, firstObject);	
		}
		else
		{
			left.h = (nodeArea.h / 2.0);
			right.y += left.h;
			right.h = left.h;

			newNode->left = BuildSubBSPTree(left, height + 1, 'x', objectsInArea, firstObject);
			newNode->right = BuildSubBSPTree(right, height + 1, 'x', objectsInArea, firstObject);
		}

		if (newNode->left != NULL || newNode->right != NULL)
		{
			return newNode;
		}
	}

	// create object references
	newNode->objects = malloc(sizeof(Object *) * objectsInArea);
	
	if (newNode->objects == NULL)
	{
		free(newNode);
		return NULL;
	}

	memset(newNode->objects, 0, sizeof(Object *) * objectsInArea);
	
	current = firstObject;
	int i = 0;
	while (current != NULL && i < objectsInArea)
	{
		PhysicsBox *compareBox = getBox(current);
		if (current->State != STATIC_STATE || compareBox->solid == UNSOLID)
		{
			current = current->nextObject;
			continue;
		}

		if (CheckBoxOverlapsBoxBroad(compareBox, &area) && CheckBoxOverlapsBox(compareBox, &area))
		{
			newNode->objects[i] = current;
			newNode->objectCount++;
			i++;
		}

		current = current->nextObject;
	}

	return newNode;
}

void renderBSPNode(BSPNode *input, Camera inputCamera, SDL_Renderer *Screen)
{
	if (input == NULL)
	{
		return;
	}

	PhysicsBox node = {0};
	node.xPos = input->xPos;
	node.xSize = input->xSize;
	node.yPos = input->yPos;
	node.ySize = input->ySize;
	node.solid = 7;
	renderHitbox(inputCamera, &node, Screen);

	// if leaf node, render all objects referenced in its list
	if (input->left == NULL && input->right == NULL)
	{
		int i = 0; 
		while (i < input->objectCount)
		{
			if (input->objects[i] != NULL)
			{
				renderHitbox(inputCamera, getBox(input->objects[i]), Screen);
			}
			
			i++;
		}
	}
	else
	{
		renderBSPNode(input->left, inputCamera, Screen);
		renderBSPNode(input->right, inputCamera, Screen);
	}
	
	return;
}


Object* GetCollidingObjectFromBSP(PhysicsBox *inputBox, BSPNode *current)
{
	while (current != NULL && (current->left != NULL || current->right != NULL))
	{
		int comparison = BSPComparison(inputBox, current);

		if (comparison == 1)
		{
			current = current->right;
		}
		else if (comparison == -1)
		{
			current = current->left;
		}
		else
		{
			// when intersecting both?
			Object *otherPath = GetCollidingObjectFromBSP(inputBox, current->left);
			if (otherPath != NULL)
			{
				return otherPath;
			}

			current = current->right;
		}
	}

	if (current == NULL || current->objects == NULL)
	{
		return NULL;
	}

	int i = 0;
	Object **objects = current->objects;

	while (i < current->objectCount)
	{
		if (objects[i] != NULL && CheckBoxOverlapsBoxBroad(inputBox, getBox(objects[i])))
		{
			if (CheckBoxCollidesBox(inputBox, getBox(objects[i])))
			{
				return objects[i];
			}	
		}

		i++;
	}

	return NULL;
}

Object* GetCollidingStaticObject(PhysicsBox *inputBox, ObjectManager *ObjectList)
{
	return GetCollidingObjectFromBSP(inputBox, ObjectList->staticGeometry.root);
}

Object* GetCollidingObject(PhysicsBox *inputBox, ObjectManager *ObjectList)
{
	if (inputBox == NULL || inputBox->solid == UNSOLID || ObjectList == NULL)
	{
		return NULL;
	}

	// check static objects
	Object *staticCheck = GetCollidingStaticObject(inputBox, ObjectList);

	if (staticCheck != NULL)
	{
		return staticCheck;
	}


	// check dynamic objects
	int i = 0;
	StackArray *list = &ObjectList->dynamicGeometry;
	Object *objects = ObjectList->Objects;
	int index = 0;

	while (i < list->storedElements)
	{
		index = list->array[i];
		PhysicsBox *compareBox = getBox(&objects[index]);
		i++;

		if (compareBox->solid == UNSOLID || CheckBoxOverlapsBoxBroad(inputBox, compareBox) == false)
		{
			continue;
		}

		if (CheckBoxCollidesBox(inputBox, compareBox))
		{
			return &objects[index];
		}
	}

	return NULL;
}


// returns pointer of object overlapping, NULL if no object is detected; has n complexity, not great!
Object* GetCollidingObjectFull(PhysicsBox *inputBox, ObjectManager *ObjectList)
{
	if (inputBox == NULL || inputBox->solid == UNSOLID || ObjectList == NULL)
	{
		return NULL;
	}

	int i = ObjectList->objectCount;

	Object *currentObject = ObjectList->firstObject;

	while (currentObject != NULL && i > 0)
	{
		PhysicsBox *compareBox = getBox(currentObject);
		i--;

		if (compareBox->solid == UNSOLID || !CheckBoxOverlapsBoxBroad(inputBox, compareBox))
		{
			currentObject = currentObject->nextObject;
			continue;
		}

		if (CheckBoxCollidesBox(inputBox, compareBox))
		{
			return currentObject;
		}

		currentObject = currentObject->nextObject;
	}

	return NULL;
}


Object* GetOverlappingObject(PhysicsBox *inputBox, ObjectManager *ObjectList)
{
	if (inputBox == NULL || ObjectList == NULL)
	{
		return NULL;
	}

	Object *currentObject = ObjectList->firstObject;

	int i = ObjectList->objectCount;

	while(currentObject != NULL && i > 0)
	{
		PhysicsBox *compareBox = getBox(currentObject);
		i--;

		if (CheckBoxOverlapsBoxBroad(inputBox, compareBox) == false)
		{
			currentObject = currentObject->nextObject;
			continue;
		}
		
		if (CheckBoxOverlapsBox(inputBox, compareBox))
		{
			return currentObject;
		}

		currentObject = currentObject->nextObject;
	}

	return NULL;
}


Object* GetOverlappingObjectType(PhysicsBox *inputBox, int overlapObjectID, ObjectManager *ObjectList)
{
	if (inputBox == NULL || ObjectList == NULL)
	{
		return NULL;
	}

	Object *currentObject = ObjectList->firstObject;

	int i = ObjectList->objectCount;

	while(currentObject != NULL && i > 0)
	{
		PhysicsBox *compareBox = getBox(currentObject);
		if (CheckBoxOverlapsBoxBroad(inputBox, compareBox) == false)
		{
			currentObject = currentObject->nextObject;
			continue;
		}

		
		if (currentObject->ObjectID == overlapObjectID && CheckBoxOverlapsBox(inputBox, compareBox))
		{
			return currentObject;
		}


		currentObject = currentObject->nextObject;

		i--;
	}

	return NULL;
}



// **READ THIS Before adding new components**
// Because C does not have templates, you must write some boilerplate before adding a new component
// This involves creating the struct for the component itself, and the wrapper to contain an array of them alongside the SparseSet
// you must also create the associated add/remove/get functions, and put the initialisation into the initialiseComponents function
// it's recommended to basically just copy and paste as it should copy the functionality of the existing components

// These macros can simplify the process of adding new components
#define initComponentType(x) 			InitialiseComponentList(&ObjectList->objectComponents.x)
#define removeComponentType(x, y) 		removeComponent(x, &GameWorld->ObjectList, &GameWorld->ObjectList.objectComponents.y)
#define addComponentType(x, y) 			(y *)addComponent(x, &GameWorld->ObjectList.objectComponents.y)
#define getComponentType(x, y) 			(y *)getComponent(x, &GameWorld->ObjectList.objectComponents.y)
#define hasComponentType(x, y)			(x != NULL && GameWorld->ObjectList.objectComponents.y.sparse[x->index] >= 0)


int InitialiseComponents(ObjectManager *ObjectList)
{
	if (ObjectList == NULL)
	{
		return MISSING_DATA;
	}

	initComponentType(ObjectHealth);
	initComponentType(ParryAbility);
	initComponentType(HurtBox);
	initComponentType(TileMap);
	initComponentType(Timer);
	initComponentType(StopWatch);
	initComponentType(PhysicsComponent);
	initComponentType(Polygon);
	initComponentType(ObjectEvent);
	initComponentType(ObjectCondition);
	initComponentType(ObjectNetworking);

	return LEMON_SUCCESS;
}

int removeComponents(Object *input, ObjectManager *ObjectList)
{
	if (ObjectList == NULL)
	{
		return MISSING_DATA;
	}

	ComponentData *comps = &ObjectList->objectComponents;

	// remove components here
	removeComponent(input, ObjectList, &comps->ObjectHealth);
	removeComponent(input, ObjectList, &comps->ParryAbility);
	removeComponent(input, ObjectList, &comps->HurtBox);
	removeComponent(input, ObjectList, &comps->TileMap);
	removeComponent(input, ObjectList, &comps->Timer);
	removeComponent(input, ObjectList, &comps->StopWatch);
	removeComponent(input, ObjectList, &comps->PhysicsComponent);
	removeComponent(input, ObjectList, &comps->Polygon);
	removeComponent(input, ObjectList, &comps->ObjectEvent);
	removeComponent(input, ObjectList, &comps->ObjectCondition);
	removeComponent(input, ObjectList, &comps->ObjectNetworking);

	return LEMON_SUCCESS;
}


void InitialiseComponentList(ComponentList *input)
{
	// -1 is tombstone value (empty slot)
	for (int i = 0; i < EngineSettings.MaxObjects; i++)
	{
		input->sparse[i] = -1;
	}

	input->storedComponents = 0;

	memset(input->dense, 0, MAX_COMPONENT_SLOTS * sizeof(ComponentType));
		
	return;
}


ComponentType* addComponent(Object *input, ComponentList *List)
{
	if (input == NULL || List == NULL)
	{
		return NULL;
	}

	int denseIndex = List->sparse[input->index];
	if (denseIndex >= 0)
	{
		return &List->dense[denseIndex];
	}

	if (List->storedComponents >= MAX_COMPONENT_SLOTS)
	{
		return NULL;
	}

	int newPos = List->storedComponents;
	List->sparse[input->index] = newPos;
	List->denseID[newPos] = input->index;
	List->storedComponents++;

	return &List->dense[newPos];
}

int removeComponent(Object *input, ObjectManager *ObjectList, ComponentList *List)
{
	if (input == NULL)
	{
		return INVALID_DATA;
	}

	int denseIndex = List->sparse[input->index];
	if (denseIndex < 0)
	{
		return EXECUTION_UNNECESSARY;
	}

	// set to -1 to indicate its empty, deletion of data is optional
	ComponentType *denseList = List->dense;
	int lastIndex = (List->storedComponents - 1);

	ComponentData *comps = &ObjectList->objectComponents;

	if (List == &comps->Polygon)
	{
		Polygon *poly = &denseList[denseIndex].Polygon;
		
		if (poly->vertexList != NULL)
		{
			free(poly->vertexList);
			poly->vertexList = NULL;
		}

		if (poly->indicies != NULL)
		{
			free(poly->indicies);
			poly->indicies = NULL;
		}
	} 
	
	// swap last and component to delete
	if (denseIndex != lastIndex)
	{
		List->sparse[List->denseID[lastIndex]] = denseIndex;
		denseList[denseIndex] = denseList[lastIndex];
		List->denseID[denseIndex] = List->denseID[lastIndex];
	}

	List->sparse[input->index] = -1;
	List->storedComponents--;

	return LEMON_SUCCESS;
}

ComponentType* getComponentWithIndex(int index, ComponentList *List)
{
	if (index < 0 || List->sparse[index] < 0)
	{
		return NULL;
	}

	return &List->dense[List->sparse[index]];
}

ComponentType* getComponent(Object *input, ComponentList *List)
{
	if (input == NULL || List->sparse[input->index] < 0)
	{
		return NULL;
	}

	return &List->dense[List->sparse[input->index]];
}

int UpdateComponents(Object *input, World *GameWorld)
{
	UpdatePhysicsComponent(input, GameWorld);	

	UpdateHurtBox(input, GameWorld);
	
	return LEMON_SUCCESS;
}


GameEvent* addObjectEvent(Object *input, World *GameWorld)
{
	ObjectEvent *newEvent = addComponentType(input, ObjectEvent);

	if (newEvent == NULL)
	{
		return NULL;
	}

	memset(&newEvent->event, 0, sizeof(GameEvent));
	newEvent->triggerOnce = true;

	return &newEvent->event;
}

GameEvent* getObjectEvent(Object *input, World *GameWorld)
{
	ObjectEvent *objEvent = getComponentType(input, ObjectEvent);

	if (objEvent == NULL)
	{
		return NULL;
	}

	return &objEvent->event;
}

bool hasObjectEvent(Object *input, World *GameWorld)
{
	return hasComponentType(input, ObjectEvent);
}

void triggerObjectEvent(Object *input, World *GameWorld)
{
	ObjectEvent *event = getComponentType(input, ObjectEvent);

	if (event == NULL)
	{
		return;
	}

	// this client has triggered the event, so put your own clientID here
	event->event.clientID = Networking.clientID;	
	triggerGameEvent(&event->event, GameWorld);

	if (event->triggerOnce)
	{	
		removeComponentType(input, ObjectEvent);
	}

	return;
}

void ObjectEventTriggerOnce(Object *input, bool triggerOnce, World *GameWorld)
{
	ObjectEvent *event = getComponentType(input, ObjectEvent);

	if (event == NULL)
	{
		return;
	}

	event->triggerOnce = triggerOnce;

	return;
}


ConditionalStatement* addObjectCondition(Object *input, World *GameWorld)
{
	ObjectCondition *newCondition = addComponentType(input, ObjectCondition);

	if (newCondition == NULL)
	{
		return NULL;
	}

	memset(&newCondition->condition, 0, sizeof(ConditionalStatement));
	
	return &newCondition->condition;
}

ConditionalStatement* getObjectCondition(Object *input, World *GameWorld)
{
	ObjectCondition *objCondition = getComponentType(input, ObjectCondition);

	if (objCondition == NULL)
	{
		return NULL;
	}

	return &objCondition->condition;
}

bool hasObjectCondition(Object *input, World *GameWorld)
{
	return hasComponentType(input, ObjectCondition);
}

bool ObjectConditionIsTrue(Object *input, World *GameWorld)
{
	ConditionalStatement *condition = getObjectCondition(input, GameWorld);
	if (condition == NULL)
	{
		return false;
	}

	return ConditionIsTrue(condition, GameWorld);
}

PhysicsComponent* addPhysics(Object *input, bool gravity, World *GameWorld)
{
	PhysicsComponent *newPhys = addComponentType(input, PhysicsComponent);

	if (newPhys == NULL)
	{
		return NULL;
	}

	newPhys->gravity = gravity;
	newPhys->GroundBox = NULL;
	newPhys->inAir = 0;

	return newPhys;
}

PhysicsComponent* addPhysicsDefault(Object *input, World *GameWorld)
{
	PhysicsComponent *newPhys = addComponentType(input, PhysicsComponent);
	if (newPhys == NULL)
	{
		return NULL;
	}

	newPhys->gravity = true;

	return newPhys;
}

PhysicsComponent* getPhysicsComponent(Object *input, World *GameWorld)
{
	return getComponentType(input, PhysicsComponent);
}


bool HasPhysics(Object *input, World *GameWorld)
{
	if (input == NULL)
	{
		return false;
	}

	return hasComponentType(input, PhysicsComponent);
}

bool HasGravity(Object *input, World *GameWorld)
{
	PhysicsComponent *myPhys = getComponentType(input, PhysicsComponent);

	if (myPhys != NULL)
	{
		return myPhys->gravity;
	}

	return false;
}

PhysicsBox* getPhysicsGroundBox(Object *input, World *GameWorld)
{
	PhysicsComponent *phys = getComponentType(input, PhysicsComponent);

	if (phys != NULL)
	{
		return phys->GroundBox;
	}
	else
	{
		return NULL;
	}
}

int getPhysicsAirTime(Object *input, World *GameWorld)
{
	PhysicsComponent *phys = getComponentType(input, PhysicsComponent);
	if (phys != NULL)
	{
		return  phys->inAir;
	}
	else
	{
		return 0;
	}
}

void UpdatePhysicsComponent(Object *input, World *GameWorld)
{
	if (!LEMON_COLLISION_PHYSICS || GameWorld->PhysicsType != PLATFORMER)
	{
		return;
	}

	PhysicsComponent *phys = getComponentType(input, PhysicsComponent);

	if (phys == NULL)
	{
		return;
	}

	PhysicsBox *inputBox = getBox(input);

	// apply gravity
	if (phys->gravity)
	{
		CheckForGround(input, phys, GameWorld);

		inputBox->yVelocity = fClamp(inputBox->yVelocity + GameWorld->GlobalGravityY, -64.0, 64.0);
		inputBox->xVelocity = fClamp(inputBox->xVelocity + GameWorld->GlobalGravityX, -64.0, 64.0);
	}

	return;
}


Polygon* addPolygon(Object *input, World *GameWorld, int numOfVertices, ...)
{
	Polygon *newPolygon = getComponentType(input, Polygon);

	if (newPolygon != NULL)		// necessary because vertex list is allocated on heap
	{
		free(newPolygon->vertexList);
		newPolygon->vertexList = NULL;
	}
	else
	{
		newPolygon = addComponentType(input, Polygon);

		if (newPolygon == NULL)
		{
			return NULL;
		}
	}

	SDL_Vertex *vertexList = malloc(sizeof(SDL_Vertex) * numOfVertices);
	if (vertexList == NULL)
	{
		return NULL;
	}
	memset(vertexList, 0, sizeof(SDL_Vertex) * numOfVertices);

	va_list args;
	va_start(args, numOfVertices);

	for (int i = 0; i < numOfVertices; i++)
	{
		vertexList[i].position.x = (float)va_arg(args, double);
		vertexList[i].position.y = (float)va_arg(args, double);
		vertexList[i].tex_coord.x = (float)va_arg(args, double);
		vertexList[i].tex_coord.y = (float)va_arg(args, double);
		vertexList[i].color.r = vertexList[i].color.b = vertexList[i].color.g = vertexList[i].color.a = 1.0;
	}

	va_end(args);

	newPolygon->vertexList = vertexList;
	newPolygon->vertices = numOfVertices;
	newPolygon->quad = false;
	newPolygon->indicies = NULL;

	return newPolygon;
}

Polygon* addQuad(Object *input, World *GameWorld)		
{
	float x = (float)input->ObjectBox.xSize;
	float y = (float)input->ObjectBox.ySize;
	// add a polygon that is a box surrounding the sprite, that without modification appears identically to regular sprite rendering, albeit without rotations
	Polygon *new = addPolygon(input, GameWorld, 4, 
		0.0, 0.0, 0.0, 0.0,	
		0.0, y, 0.0, 1.0,
		x, 0.0, 1.0, 0.0,
		x, y, 1.0, 1.0);

	if (new != NULL)
	{
		new->quad = true;

		if (new->indicies != NULL)
		{
			free(new->indicies);
		}

		new->indicies = malloc(6 * sizeof(int));
		new->indicies[0] = 0;
		new->indicies[1] = 1;
		new->indicies[2] = 2;
		new->indicies[3] = 1;
		new->indicies[4] = 2;
		new->indicies[5] = 3;
	}

	return new;
}


Polygon* getPolygon(Object *input, World *GameWorld)
{
	return getComponentType(input, Polygon);
}

void movePolygonVertex(Object *input, int vertex, float newX, float newY, World *GameWorld)
{
	Polygon *poly = getPolygon(input, GameWorld);

	if (poly == NULL || vertex < 0 || vertex >= poly->vertices)
	{
		return;
	}

	// kinda messy but allows you to treat the quad as a polygon with 4 points
	if (poly->quad)
	{
		if (vertex > 3)
		{
			return;
		}

		switch(vertex)
		{
		case 1:
			poly->vertexList[3].position.x = newX;
			poly->vertexList[3].position.y = newY;
			break;

		case 2:
			poly->vertexList[4].position.x = newX;
			poly->vertexList[4].position.y = newY;
			break;

		case 3:
			vertex = 5;
			break;

		default:
			break;
		}
	}

	poly->vertexList[vertex].position.x = newX;
	poly->vertexList[vertex].position.y = newY;

	return;
}

SDL_Vertex* getPolygonVertex(Object *input, int vertex, World *GameWorld)
{
	Polygon *poly = getPolygon(input, GameWorld);

	if (poly == NULL || vertex < 0 || vertex >= poly->vertices)
	{
		return NULL;
	}

	return &poly->vertexList[vertex];
}

ObjectHealth* addObjectHealth(Object *input, int Health, GroupType group, World *GameWorld)
{
	ObjectHealth *newHp = addComponentType(input, ObjectHealth);

	if (newHp == NULL)
	{
		return NULL;
	}

	newHp->health = Health;
	newHp->maxHealth = Health;
	newHp->invincibilityTicks = 5;
	newHp->recoverTick = 0;
	newHp->group = group;
	newHp->hitbox = input;

	return newHp;
}

ObjectHealth* addObjectHealthWithHitbox(Object *input, int Health, GroupType group, Rectangle2D rect, World *GameWorld)
{
	ObjectHealth *newHp = addObjectHealth(input, Health, group, GameWorld);

	if (newHp == NULL)
	{
		return NULL;
	}

	Object *hitbox = AddObjectWithParent(GameWorld, input, HITBOX_OBJ, 0.0, 0.0, 0, 0, 0);
	if (hitbox == NULL)
	{
		removeComponentType(input, ObjectHealth);
		return NULL;
	}

	hitbox->ParentLink = POSITION_LINK | DIRECTION_LINK;
	hitbox->ObjectBox.parentXOffset = rect.x;
	hitbox->ObjectBox.parentYOffset = rect.y;
	SetSize(hitbox, rect.width, rect.height);
	UpdateParentChildLink(input);
	newHp->hitbox = hitbox;

	return newHp;
}

ObjectHealth* getObjectHealth(Object *input, World *GameWorld)
{
	return getComponentType(input, ObjectHealth);
}

GroupType GetGroupAffiliation(Object *input, World *GameWorld)
{
	ObjectHealth *health = getComponentType(input, ObjectHealth);

	if (health == NULL)
	{
		return NO_GROUP;
	}

	return health->group;
}

bool InflictDamage(int damage, Object *target, World *GameWorld)
{
	ObjectHealth *targetHp = getObjectHealth(target, GameWorld);

	if (targetHp == NULL)
	{
		return false;
	}

	if (TickNumber() < targetHp->recoverTick)
	{
		return false;
	}

	if (ifParryingThenHitParry(target, GameWorld))
	{
		Event_Freeze(0.25, GameWorld);
		
		// apply boost
		return true;
	}

	targetHp->health -= damage;
	if (targetHp->health < 1)
	{
		MarkObjectForDeletion(target);
	}
	else
	{
		targetHp->recoverTick = TickNumber() + targetHp->invincibilityTicks;
		PlayObjectAnimation("Hurt", target);
	}

	return true;
}

bool IsHurt(Object *input, World *GameWorld)
{
	ObjectHealth *health = getObjectHealth(input, GameWorld);

	if (health == NULL)
	{		
		return false;
	}

	return (TickNumber() < health->recoverTick);
}

int GetCurrentHealth(Object *input, World *GameWorld)
{
	ObjectHealth *health = getComponentType(input, ObjectHealth);

	if (health == NULL)
	{
		return -1;
	}

	return health->health;
}



ParryAbility* addParryAbility(Object *input, int cooldown, int parryLength, World *GameWorld)
{
	ParryAbility *newParry = addComponentType(input, ParryAbility);

	if (newParry == NULL)
	{
		return NULL;
	}

	newParry->cooldown = cooldown;
	newParry->parryEndTick = 0;
	newParry->parryLength = parryLength;
	newParry->damageBoost = 1.5;
	newParry->boostDuration = 60;
	newParry->boostEndTick = 0;

	return newParry;
}

bool isParrying(Object *input, World *GameWorld)
{
	ParryAbility *parry = getComponentType(input, ParryAbility);

	if (parry == NULL)
	{
		return false;
	}

	return TickNumber() < parry->parryEndTick;
}

bool ifParryingThenHitParry(Object *input, World *GameWorld)
{
	ParryAbility *parry = getComponentType(input, ParryAbility);

	if (parry == NULL)
	{
		return false;
	}

	bool parrying = TickNumber() < parry->parryEndTick;

	if (parrying)
	{
		parry->parryEndTick = TickNumber();
		parry->boostEndTick = TickNumber() + parry->boostDuration;
	}

	return parrying;
}

bool hitParry(Object *input, World *GameWorld)
{
	ParryAbility *parry = getComponentType(input, ParryAbility);

	if (parry == NULL)
	{
		return false;
	}

	return TickNumber() < parry->boostEndTick;
}

bool activateParry(Object *input, World *GameWorld)
{
	ParryAbility *parry = getComponentType(input, ParryAbility);

	if (parry == NULL)
	{
		return false;
	}

	if (TickNumber() < parry->parryEndTick + parry->cooldown)
	{
		return false;
	}

	parry->parryEndTick = TickNumber() + parry->parryLength;

	return true;
}


HurtBox* addHurtBox(Object *input, Object *owner, int damage, int lifetime, bool piercing, bool attachToOwner, Rectangle2D rect, World *GameWorld)
{
	HurtBox *newHurtBox = addComponentType(input, HurtBox);

	if (newHurtBox == NULL)
	{
		return NULL;
	}

	newHurtBox->damage = damage;
	newHurtBox->knockBack = 8.0;
	newHurtBox->lifeTime = lifetime;
	newHurtBox->impactParticle = EMPTY_PARTICLE;
	newHurtBox->hitMultiple = piercing;
	newHurtBox->group = GetGroupAffiliation(owner, GameWorld);
	input->Parent = owner;

	PhysicsBox *box = getBox(input);
	box->xSize = rect.width;
	box->ySize = rect.height;
	box->flag = GET_IGNORED;

	if (attachToOwner)
	{
		input->ParentLink = POSITION_LINK | DIRECTION_LINK;

		box->parentXOffset = rect.x;
		box->parentYOffset = rect.y;

		UpdateParentChildLink(input);
	}

	return newHurtBox;
}

void ApplyKnockBack(float knockback, double direction, Object *target)
{
	if (target == NULL || knockback < 0.001)
	{
		return;
	}

	double radianDirection = direction * DEGREE_TO_RADIAN_PI;

	float xForce = ((float)sin(radianDirection) * knockback);
	float yForce = ((float)cos(radianDirection) * knockback);

	target->ObjectBox.xVelocity += xForce;
	target->ObjectBox.yVelocity += yForce;

	return;
}

void UpdateHurtBox(Object *input, World *GameWorld)
{
	HurtBox *myHurtBox = getComponentType(input, HurtBox);
	if (myHurtBox == NULL)
	{
		return;
	}

	if (myHurtBox->lifeTime < 1)
	{
		MarkObjectForDeletion(input);
		return;
	}
	myHurtBox->lifeTime--;

	// search for collisions with any objects that have health attached
	ComponentList *healthData = &GameWorld->ObjectList.objectComponents.ObjectHealth;
	Object *objects = GameWorld->ObjectList.Objects;
	int index = 0;

	PhysicsBox *inputBox = getBox(input);

	for (int i = 0; i < healthData->storedComponents; i++)
	{
		ObjectHealth *health = &healthData->dense[i].ObjectHealth;

		// If the HurtBoxes' affiliation differs from the hit object, or if the HurtBox has no affiliation, it should deal damage
		if (health->group == myHurtBox->group && myHurtBox->group != NO_GROUP)
		{
			continue;
		}

		if (TickNumber() < health->recoverTick)
		{
			continue;
		}

		index = healthData->denseID[i];
		PhysicsBox *hitbox = getBox(health->hitbox);

		// one last safety check to ensure hurtbox is not hitting the object who spawned it, although you may remove this if you want that functionality
		if (&objects[index] != input->Parent && CheckBoxOverlapsBox(hitbox, inputBox))
		{
			InflictDamage(myHurtBox->damage, &objects[index], GameWorld);
			
			ApplyKnockBack(myHurtBox->knockBack, inputBox->direction * inputBox->xFlip, &objects[index]);

			if (myHurtBox->impactParticle != EMPTY_PARTICLE)
			{
				AddParticleOnObject(GameWorld, myHurtBox->impactParticle, input, 0.0, 0.0, 0);
			}
			
			if (!myHurtBox->hitMultiple)
			{
				MarkObjectForDeletion(input);
				return;
			}	
		}
	}


	return;
}

int addTileMap(Object *input, int centerTileX, int centerTileY, int tileSize, World *GameWorld)
{
	TileMap *newMap = addComponentType(input, TileMap);

	if (newMap == NULL)
	{
		return MISSING_DATA;
	}

	newMap->centerTileX = (float)clamp(centerTileX, 0, centerTileX);
	newMap->centerTileY = (float)clamp(centerTileY, 0, centerTileY);
	newMap->tileSize = (float)clamp(tileSize, 1, tileSize);

	return LEMON_SUCCESS;
}


TileMap* getTileMap(Object *input, World *GameWorld)
{
	return (TileMap *)getComponent(input, &GameWorld->ObjectList.objectComponents.TileMap);
}


int startTimer(int ticks, Object *input, World *GameWorld)
{
	if (ticks < 1)
	{
		return EXECUTION_UNNECESSARY;
	}

	Timer *newTimer = addComponentType(input, Timer);

	if (newTimer == NULL)
	{
		return MISSING_DATA;
	}

	newTimer->pause = false;
	newTimer->pauseTick = 0;
	newTimer->timerLength = ticks;
	newTimer->startTick = TickNumber();

	return LEMON_SUCCESS;
}

int startTimerSeconds(float seconds, Object *input, World *GameWorld)
{
	return startTimer((int)(seconds * EngineSettings.GameTicksPerSecond), input, GameWorld);
}

bool timerExpired(Object *input, World *GameWorld)
{
	return (checkTimer(input, GameWorld) == 0);
}

// returns time remaining
Uint64 checkTimer(Object *input, World *GameWorld)
{
	const Timer *timer = getComponentType(input, Timer);

	if (timer == NULL)
	{
		return 0;
	}

	Uint64 elapsed = (timer->pause ? timer->pauseTick : TickNumber()) - timer->startTick;

	if (elapsed >= timer->timerLength)
	{
		removeComponentType(input, Timer);
		return 0;
	}

	return timer->timerLength - elapsed;
}

Timer* getTimer(Object *input, World *GameWorld)
{
	return getComponentType(input, Timer);
}

int endTimer(Object *input, World *GameWorld)
{
	return removeComponentType(input, Timer);
}

void pauseTimer(Object *input, World *GameWorld)
{
	Timer *timer = getComponentType(input, Timer);

	if (timer == NULL || timer->pause)
	{
		return;
	}

	timer->pause = true;
	timer->pauseTick = TickNumber();

	return;
}

#define resumeTimer(x) unpauseTimer(x)
void unpauseTimer(Object *input, World *GameWorld)
{
	Timer *timer = getComponentType(input, Timer);

	if (timer == NULL || !timer->pause)
	{
		return;
	}

	timer->pause = false;
	timer->startTick += TickNumber() - timer->pauseTick;

	return;
}

int startStopWatch(Object *input, World *GameWorld)
{
	StopWatch *newStopWatch = addComponentType(input, StopWatch);

	if (newStopWatch == NULL)
	{
		return MISSING_DATA;
	}

	newStopWatch->startTimeStamp = SDL_GetTicks();
	newStopWatch->pause = false;
	newStopWatch->pauseTimeStamp = 0;

	return LEMON_SUCCESS;
}

float checkStopWatch(Object *input, World *GameWorld)
{
	const StopWatch *watch = getComponentType(input, StopWatch);

	if (watch == NULL)
	{
		return 0.0;
	}

	if (watch->pause)
	{
		return (float)(watch->pauseTimeStamp - watch->startTimeStamp) / 1000.0;
	}
	else
	{
		return (float)(SDL_GetTicks() - watch->startTimeStamp) / 1000.0;
	}
}

void pauseStopWatch(Object *input, World *GameWorld)
{
	StopWatch *watch = getComponentType(input, StopWatch);

	if (watch == NULL || watch->pause)
	{
		return;
	}

	watch->pause = true;
	watch->pauseTimeStamp = SDL_GetTicks();

	return;
}

#define resumeStopWatch(x) unpauseStopWatch(x)
void unpauseStopWatch(Object *input, World *GameWorld)
{
	StopWatch *watch = getComponentType(input, StopWatch);

	if (watch == NULL || !watch->pause)
	{
		return;
	}

	watch->pause = false;
	watch->startTimeStamp += SDL_GetTicks() - watch->pauseTimeStamp;

	return;
}

float endStopWatch(Object *input, World *GameWorld)
{
	float time = checkStopWatch(input, GameWorld);

	removeComponentType(input, StopWatch);

	return time;
}

ObjectNetworking* addObjectNetworking(Object *input, int TrackedID, World *GameWorld)
{
	ObjectNetworking *trackedInfo = addComponentType(input, ObjectNetworking);

	if (trackedInfo == NULL)
	{
		return NULL;
	}

	trackedInfo->TrackedID = TrackedID;

	return trackedInfo;
}

int getObjectTrackedID(Object *input, World *GameWorld)
{
	ObjectNetworking *trackedInfo = getComponentType(input, ObjectNetworking);

	if (trackedInfo == NULL)
	{
		return -1;
	}

	return trackedInfo->TrackedID;
}