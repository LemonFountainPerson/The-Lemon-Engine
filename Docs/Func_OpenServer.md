# OpenServer

## File Location

Defined in [LemonMain.h](../V0.12/code/LemonMain.h).

## Syntax
```
bool OpenServer(const char ip[], Uint16 portNumber)
```

## Description

This function will queue a server to open on the given port and ip address. 

The [OpenServer()](Func_OpenedServer.md) function will be called upon successfully creating the server.


## Inputs

|                  Type                          |    Name     |      Description      |
| ---------------------------------------------- | ----------- | --------------------- |
| const char[] | **ip** | The ip address to open the server on. This accepts local addresses only, and NULL will choose an address for you. |
| Uint16 | **portNumber** | The port number to open the server on. |


## Return Value

Returns a true if a Server successfully starts getting created, false on failure.

## Version

Available since V0.11.

---------------------------------------------------------------
