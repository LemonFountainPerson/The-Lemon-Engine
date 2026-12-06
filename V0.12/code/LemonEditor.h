#include "LemonEngine.h"
#include "editor.h"


// data structures

typedef struct EngineWindow
{
	int xPos;
	int yPos;
	int width;
	int height;

	bool focus;

	SDL_Texture *render;

	Uint64 gameTick;
	Uint64 delta;
    Uint64 lastTime;
    Uint64 currentTime;

} EngineWindow;