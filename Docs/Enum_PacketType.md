# PacketType

## Definition
```
typedef enum PacketType
{
	PACKET_CLIENT_SETUP,
	PACKET_SERVER_SETUP,
	PACKET_CLIENT_KEY,
	PACKET_CLIENT_ENTRANCE,
	PACKET_CLIENT_WELCOME,
	PACKET_CLIENT_JOINED,
	PACKET_CLIENT_DISCONNECTED,
	PACKET_CLIENT_NAME,
	PACKET_CLIENT_CAMPOS,
	PACKET_GAME_EVENT,
	PACKET_GAME_FLAG,
	PACKET_CONSOLE_VARIABLE,
	PACKET_CONSOLE_COMMAND,
	PACKET_OBJECT_REQUEST_ADD,
	PACKET_OBJECT_RESPONSE_ADD,
	PACKET_OBJECT_ADDED,		
	PACKET_OBJECT_REQUEST_DELETE,
	PACKET_OBJECT_REJECT_DELETE,
	PACKET_OBJECT_DELETED,
	PACKET_OBJECT_OUT_OF_RANGE,
	PACKET_OBJECT_IN_RANGE,
	PACKET_OBJECT_UPDATE,
	PACKET_DISPLAY_UPDATE,
	PACKET_HEALTH_UPDATE
} PacketType;
```

## Description
This enum represents all possible packet types. Not all packets are accepted by the Server and not all are accepted by the Client.
If the Server or Client receives a packet of a type it doesn't accept, the connection is automatically aborted with an "Invalid Packet"
error. For example, 'PACKET_CLIENT_WELCOME' is only meant for Server to Client, and 'PACKET_CLIENT_ENTRANCE' is only meant for Client to
Server.

## Version
Available since V0.11.


----