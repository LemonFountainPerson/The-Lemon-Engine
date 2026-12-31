# NetworkPacket

## Definition
```
typedef struct NetworkPacket
{
	Uint64 padding;	// used for encryption

	PacketType type;
	PacketData data;
	Uint64 tickSent;
} NetworkPacket;
```

## Description
This struct is used as the individual blocks of data sent over the networking connections. 
It uses random padding to assist in the encryption process, and should otherwise not be used.
It records the GameTick it was sent out on and it each packet is defined by its [type](Enum_PacketType.md) value.
The actual payload of the packet is the [data](Data_PacketData.md) variable.

## Version
Available since V0.11.

----
