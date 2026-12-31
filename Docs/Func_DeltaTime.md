# DeltaTime

## File Location

Defined in [LemonMain.h](../V0.12/LemonMain.h).

## Syntax
```
float DeltaTime(void)	
```


## Return Value

This function returns the time in seconds since the last engine loop. 
Note that the last engine loop is not neccesarily the last rendered frame or GameTick, the only 
guaranteed function called each loop is [GetInput()](Func_GetInput.md) and [GameFrame()](Func_GameFrame.md).


## Version

Available since V0.12.

-------------------------------
