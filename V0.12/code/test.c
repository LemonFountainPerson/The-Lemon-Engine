#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <ctype.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
#include <stdbool.h>
#include <stdarg.h>

#include <SDL3/SDL.h>
#include <SDL3/SDL_render.h>
#include <SDL3_image/SDL_image.h>
#include <SDL3_ttf/SDL_ttf.h>
#include <SDL3_mixer/SDL_mixer.h>
#include <SDL3_net/SDL_net.h>

#include "config.h"
#include "dataStructs.h"
#include "LemonMain.h"
#include "InputManager.h"
#include "debug.h"
#include "gameObjects.h"
#include "objectManager.h"
#include "drawScreen.h"
#include "animations.h"
#include "spriteLoader.h"
#include "soundProcessor.h"
#include "playerController.h"
#include "eventManager.h"
#include "UIObjects.h"
#include "textHandler.h"
#include "fileLoader.h"
#include "cutsceneManager.h"
#include "console.h"
#include "Networking.h"

int main()
{
	if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMEPAD))
	{
		SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Error", "Failed to initialise SDL! \nEnsure SDL3.dll is in directory with executable.", NULL);
		return -1;
	}



	printf("SDL start OK!\n");

	Uint64 start = SDL_GetTicks();
	while (SDL_GetTicks() - start < 2000)
	{

	}

	SDL_Quit();

	printf("\n closing successfully!\n");

	return 0;
}
