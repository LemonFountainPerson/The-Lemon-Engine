# GetUsername

## File Location

Defined in [Networking.h](../V0.12/code/Networking.h).

## Syntax
```
const char* GetUsername(int clientID)
```

## Description

Entering LOCAL_CLIENT_ID as the clientID is equivalent to calling [GetMyUsername()](Func_GetMyUsername.md).
If not connected to a server (no server or clients are connected) or if the clientID has no associated username, then this function returns an empty string.


## Inputs

|                  Type                          |    Name     |      Description      |
| ---------------------------------------------- | ----------- | --------------------- |
| int | **clientID** | The ID of the client to get the username for. |

## Return Value

Returns the username of the queried client.

## Version

Available since V0.11.

-----