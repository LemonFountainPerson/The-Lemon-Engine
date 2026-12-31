# ClientSlot

## Definition
```
typedef struct ClientSlot
{
	char username[MAX_LEN];
	NET_StreamSocket *socket;
	NetworkKey key;
	NetworkKey p;

	PacketBuffer packetBuffer;
	ClientState State;
	float Timer;

	Position2D CamPos;
	Position2D prevCamPos;
} ClientSlot;
```

## Description
The ClientSlot represents a connected Client over the network, storing data such as NetworkKeys for encryption, camera 
positions to track the client's view of the game, their username, a packetBuffer to handle incomplete packets, etc.

When connecting to a Server as a client, the connection is represented as a single ClientSlot at the index defined by
the constant 'SERVER_CLIENT_ID'. The Server does not report its own Camera position.

## Version
Available since V0.12.

----
