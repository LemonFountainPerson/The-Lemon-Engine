# PlaySound

## File Location

Defined in [gameObjects.h](../V0.12/code/gameObjects.h).

## Syntax
```
Object* GetObject(ObjectReference input)
```

## Description

This function will return an [Object](Data_Object.md) if the reference contains an Object that still exists.


## Inputs

|                  Type                          |    Name     |      Description      |
| ---------------------------------------------- | ----------- | --------------------- |
| [ObjectReference](Data_ObjectReference.md) | **input** | The reference to query. If the [Object](Data_Object.md) has been deleted or the reference is empty, the function will return NULL. |



## Return Value

Returns a pointer to the [Object](Data_Object.md) referenced by the input if it exists, or NULL on failure.


## Version

Available since V0.12.

-------------------------------
