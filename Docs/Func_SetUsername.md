# SetUsername

## File Location

Defined in [Networking.h](../V0.12/code/Networking.h).

## Syntax
```
void SetUsername(const char newUsername[], int clientID)
```

## Description

This function is used to set a client's name. If connected to a server as a client, then this function will only allow you to modify your own username.
Calling this with LOCAL_CLIENT_ID is equivalent to calling [SetMyUsername()](Func_SetMyUsername.md).

## Inputs

|                  Type                          |    Name     |      Description      |
| ---------------------------------------------- | ----------- | --------------------- |
| const char * | **newUsername** | The new username to use. |
| int | **clientID** | The ID of the client to change the name of. |


## Version

Available since V0.11.

-----