# ObjectReference

## Definition
```
typedef struct ObjectReference
{
	Object *obj;
	int recordedInstance;
} ObjectReference;
```

## Description
This is used to store and safely retrieve [Objects](Data_Object.md) via [GetObject()](Func_GetObject.md).
Many other data structures use these as arguments and it is the recommended method for storing Objects. 

## Version
Available since V0.12.

----
