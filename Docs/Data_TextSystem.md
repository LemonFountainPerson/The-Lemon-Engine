# TextSystem

## Definition
```
typedef struct TextSystem
{
	Text texts[MAX_TEXTS];
	int textCount;
	Font fonts[MAX_LOADED_FONTS];
	int fontCount;
} TextSystem;
```

## Description
This struct contains all [Texts](Docs/Data_Text.md) and [Fonts](Docs/Data_Font.md) that those Texts can use.
Texts that were created inside of this System should not use this Fonts from outside the System. 

## Version
Available since V0.12.

----
