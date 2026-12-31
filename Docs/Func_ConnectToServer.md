# OpenServer

## File Location

Defined in [LemonMain.h](../V0.12/code/LemonMain.h).

## Syntax
```
bool ConnectToServer(const char ip[], Uint16 portNumber)
```

## Description

This function will queue a client-side connection to a server. If already connected to a server, it will first disconnect and then try to connect to the ip you have specified.

The [JoinedServer()](Func_JoinedServer.md) function will be called upon successfully joining the server.

## Inputs

|                  Type                          |    Name     |      Description      |
| ---------------------------------------------- | ----------- | --------------------- |
| const char[] | **ip** | The ip address of the server. |
| Uint16 | **portNumber** | The port number of the server to connect to. |


## Return Value

Returns a true if a connection is successfully started, false on failure.

## Version

Available since V0.12.

---------------------------------------------------------------
