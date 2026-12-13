# LemonFile

## Definition
```
typedef struct LemonFile
{
	LemonFileType type;
	const char *loaded;	
	int index;
	int size;
} LemonFile;
```

## Description
This struct represents a file read into memory, usually for the purpose of being parsed as [LemonScript](Docs/Doc_LemonScript.md).

## Version
Available since V0.12.

----
