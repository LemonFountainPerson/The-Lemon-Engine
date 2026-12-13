# SetAnimationLoopCount

## File Location

Defined in [animations.h](../V0.12/animations.h).

## Syntax
```
FuncResult SetAnimationLoopCount(int loopCount, DisplayData *input)
```

## Description

This function will set the loopCount of the currently playing [Animation](Docs/Data_Animation.md). The default value is 1.
If no Animation is playing, the value of loop count has no effect.

## Inputs

|                  Type                          |    Name     |      Description      |
| ---------------------------------------------- | ----------- | --------------------- |
| int | **loopCount** | The number of times for this animation to play. (0 = play forever, 1 = play once, 2 = play twice, etc.) |
| [DisplayData](Data_DisplayData.md) * | **input** | The display data to modify the animation on, usually connected to an [Object](Data_Object.md). |


## Return Value

Returns a [FuncResult](Enum_FuncResult.md), indicating whether the operation was successful. (0 = LEMON_SUCCESS, -1 = LEMON_FAILURE, etc.)


## Version

Available since V0.12.

-------------------------------