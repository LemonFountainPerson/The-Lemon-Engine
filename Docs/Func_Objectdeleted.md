# PlaySound

## File Location

Defined in [gameObjects.h](../V0.12/code/gameObjects.h).

## Syntax
```
bool ObjectDeleted(ObjectReference input)
```

## Description

This function reports whether the [Object](Data_Object.md) contained in the [Reference](Data_ObjectReference.md) has been deleted or not. [GetObject()](Func_GetObject.md) uses this function to check what it should return.

If the reference is empty, it will also return true.

## Inputs

|                  Type                          |    Name     |      Description      |
| ---------------------------------------------- | ----------- | --------------------- |
| [ObjectReference](Data_ObjectReference.md) | **input** | The reference to query. |


## Return value

Returns true if the object has been deleted or if the reference is empty, otherwise returns false.

## Version

Available since V0.12.

-------------------------------
