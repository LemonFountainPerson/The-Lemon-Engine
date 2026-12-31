# GameTick

## File Location

Defined in [LemonMain.h](../V0.12/code/LemonMain.h).

## Syntax
```
FuncResult GameFrame(World *GameWorld)	
```

## Description

This function is called every engine loop, essentially as often as the machine the engine is
running on will allow. Things such as slow performance and vsync can affect this frequency.
Use [DelatTime()](Func_DeltaTime.md) to get the time since the last engine loop when doing time
sensitive things in this function.

## Inputs

|                  Type                          |    Name     |      Description      |
| ---------------------------------------------- | ----------- | --------------------- |
| [World](Data_World.md) * | **GameWorld** | A pointer to a World struct to update. |




## Return Value

Returns a [FuncResult](Enum_FuncResult.md), indicating whether the operation was successful. (0 = LEMON_SUCCESS, -1 = LEMON_FAILURE, etc.)


## Version

Available since V0.06.

-------------------------------
