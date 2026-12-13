# PlayAnimation

## File Location

Defined in [animations.h](../V0.12/animations.h).

## Syntax
```
int PlayAnimation(const char desiredName[], DisplayData *inputData)
```

## Description

This function starts the requested animation, if it exists, on the given [DisplayData](Data_DisplayData.md). 

In order to play an Animation based on its 'animationID', use [PlayAnimationByIndex()](Func_PlayAnimationByIndex.md).


## Inputs

|                  Type                          |    Name     |      Description      |
| ---------------------------------------------- | ----------- | --------------------- |
| const char[] | **desiredName** | The name of the animation to play. |
| [DisplayData](Data_DisplayData.md) * | **inputData** | The display data to play the animations on, usually connected to an [Object](Data_Object.md). |


## Return Value

Returns a [FuncResult](Enum_FuncResult.md), indicating whether the operation was successful. (0 = LEMON_SUCCESS, -1 = LEMON_FAILURE, etc.)


## Version

Available since V0.06.

-------------------------------