# PlaySound

## File Location

Defined in [gameObjects.h](../V0.12/code/gameObjects.h).

## Syntax
```
void SetObjectReference(ObjectReference *input, Object *obj)
```

## Description

This function assign a provided reference to the given [Object](Data_Object.md). If the object
is deleted then this reference will be able to tell you via [ObjectDeleted()](Func_ObjectDeleted.md).
You can also use [GetObject()](Func_GetObject.md) to safely retreive the object later.

## Inputs

|                  Type                          |    Name     |      Description      |
| ---------------------------------------------- | ----------- | --------------------- |
| [ObjectReference](Data_ObjectReference.md) * | **input** | The reference to add the object to. |
| [Object](Data_Object.md) * | **obj** | The object that will be referenced. |




## Version

Available since V0.12.

-------------------------------
