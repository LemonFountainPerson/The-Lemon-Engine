#ifndef CONFIG_DEFINED
#define CONFIG_DEFINED

//									Root Folder locations
//-------------------------------------------------------------------------------------------------

#define SOUND_ROOT 		"LemonData/Sounds/"
#define SPRITE_ROOT 	"LemonData/Sprites/"
#define ANIMATION_ROOT 	"LemonData/AnimationData/"
#define LEVELDATA_ROOT 	"LemonData/LevelData/"
#define CUTSCENE_ROOT	"LemonData/CutsceneData/"
#define SAVEDATA_ROOT	"LemonData/SaveData/"
#define FONT_ROOT		"LemonData/Fonts/"

//-------------------------------------------------------------------------------------------------

//								Useful constants (For convenience)
//-------------------------------------------------------------------------------------------------

#define RADIAN_15 0.26179938779
#define RADIAN_45 0.78539816339
#define RADIAN_90 1.5707963268
#define RADIAN_180 3.14159265359
#define RADIAN_360 6.2831853072
#define DEGREE_TO_RADIAN_PI 0.01745329251 
#define RADIAN_TO_DEGREE_PI 57.2957795131
#define DEFAULT_DIRECTION 90.0

#define KB 1024

#define NUMBER_MAX_LEN 32

#define NO_PORTRAIT ""
#define USE_CURRENT_SPRITESET 0
#define SWITCH_TO_MISSING(x) switchSprite(-1, 0, getDisplay(x)); 
#define BACKGROUND_SETID 1
#define NO_ACTION NULL
#define LOOP_SOUND 0

// Tiles Probably wont be re-implemented, but constants are useful for stylisation (since v0.04)
#define Y_TILESCALE 32
#define X_TILESCALE 32

//-------------------------------------------------------------------------------------------------



//								Default Engine Settings (Can be modified during runtime via variables)
//-------------------------------------------------------------------------------------------------

// Most displayed objects are designed to adjust positioning based on resolution; 
// however the lowest expected resolution is 1280 x 720, lower values may result in unintended behaviour
#define V_RESOLUTION 720
#define H_RESOLUTION 1280

#define DEFAULT_TEXTURE "Missing.png"
#define DEFAULT_FONT "PTSansBold"
#define DEBUG_FONT "PTSansBold.ttf"
#define DEFAULT_TEXT_SIZE 44.0

#define MAX_OBJECTS_RENDER 512
#define MAX_PARTICLES_RENDER 128
#define MAX_HUD_ELEMENTS_RENDER 256

#define MAX_SOUNDS_PER_CHANNEL 16
#define MAX_SCENEACTIONS 200 				// Number of scene actions allowed in the queue at once

#define RESERVED_OBJECTS 500 				// Number of Object slots to 'reserve' when loading a level to ensure new objects can be created during gameplay.
#define PRESERVED_SPRITESETS 2 				// Number of SpriteSets to not delete when moving from one level to the next, in order to improve loading times

#define X_PLAYER_BOUND "100000.0"
#define Y_PLAYER_BOUND "100000.0"		

#define TICKS_PER_SECOND 60
#define RENDERS_PER_SECOND 20000
#define VSYNC_DEFAULT true	
#define INTERPOLATION_ENABLED false 		// with interpolation enabled, motion is interpolated between game ticks (via RenderConfig's timeSlice)
											// This means even at low tickrates camera and object movement will be smooth although the visuals will
											// be up to 1 tick behind where the camera and objects actually are; defined as:			[clamped between 0.0 and 1.0]						
											// current visual pos = previous real pos + (current real pos - previous real pos) * (time since last tick / expected time between ticks)


//-------------------------------------------------------------------------------------------------


//								Engine constants (Cannot be modified during runtime)
//-------------------------------------------------------------------------------------------------

#define DEBUG_MODE true
#define LEMON_COLLISION_PHYSICS true 		// set this false to disable all physics and collision if you want to implement your own scheme
#define LEMON_NETWORKING_ENABLED true		// set this false to remove all networking functionality; small perfomance/memory gain, but may be desirable for security
#define GAME_FLAGS_OPEN_ADDRESSING false 	// enable this to allow open addressing on GameFlags 

#define X_BSP_BOUND "32000.0"
#define Y_BSP_BOUND "32000.0"
#define BSPNODE_OBJECT_THRESHOLD "6"
#define BSPNODE_MAX_DEPTH 18
#define MINIMUM_BSP_SIZE 16.0

#define GAME_FLAG_COUNT 64  

#define MAX_INPUT_LEVEL 10

#define MAX_OBJECTS 15000
#define MAX_COMPONENT_SLOTS 200

#define OBJECT_NAME_LENGTH 24
#define ANIMATION_NAME_LENGTH 80
#define COMPONENT_NAME_LENGTH 32
#define DEFAULT_SCALEMODE SDL_SCALEMODE_NEAREST

#define MAX_QUEUED_GAME_EVENTS 64
#define EVENT_NAME_MAX_LEN 50
#define EVENT_ARG_NAME_MAX_LEN 32
#define EVENT_VAR_COUNT 5

#define CHANNEL_NAME_LENGTH 24
#define MAX_CACHED_SOUNDS 32
#define ASYNC_AUDIO_LOADER true
#define ASYNC_AUDIO_LOADER_PERSIST_MS 10000
#define ASYNC_AUDIO_SIZE_THRESHOLD 250 * KB
#define AUDIO_STREAM_SIZE_THRESHOLD 10240 * KB

#define TYPED_INPUT_MAX_LEN 128
#define MESSAGE_LENGTH 256
#define MESSAGE_LOG_COUNT 200

#define CONSOLE_COMMAND_LEN 56
#define CONSOLE_HELP_LEN 80
#define MAX_CONSOLE_COMMANDS 56
#define MAX_CONSOLE_VARIABLES 50
#define CONVAR_VALUE_LEN 48

#define MAX_LEN 80
#define EXTENSION_LENGTH 10	    			
#define PATH_MAX_LEN 128
#define FILE_HEADER_LENGTH 20
#define LEMON_FILE_MAX_SIZE 9999999
#define FILE_LOAD_SLOW_LIMIT_MS 16 		// if the disk takes too long to load a file, then we can mark it as a 'SlowDisk' to allow future file reads to happen asynchronously at the cost of some performance

#define SPRITE_NAME_LENGTH 64
#define CUTSCENE_NAME_MAX 50
#define FONT_FILE_NAME_MAX 50

#define MAX_TEXT_LENGTH 200
#define MAX_TEXT_OPTIONS 4
#define OPTION_TEXT_MAX_LEN 50

#define MAX_TEXTS MAX_TEXT_LENGTH + 50 		
#define MAX_LOADED_FONTS 16
#define TEXT_NAME_MAX_LEN 40

#define SPACE_BETWEEN_TEXT 5
#define DEBUG_TEXT_MAX_LENGTH 400
#define OBJECT_BASED_TEXT_BOXES false		// enable to revert text rendering to old method

#define VIEW_COUNT 8
#define DEFAULT_VIEW_REFRESH_RATE 30

#define MINIMUM_SCREEN_WIDTH 144
#define MINIMUM_SCREEN_HEIGHT 144
#define MINIMUM_ZOOM 0.3  		 // Do not set this value to 0.1 or below

// Do not change
#define FRAMERATE_UPDATE_RATE		3	
#define NS_PER_SECOND				1000000000	
#define INTERP_FRAMERATE(x)			(x * (FRAMERATE_UPDATE_RATE))
#define FRAMERATE_UPDATE_TICK 		(NS_PER_SECOND / FRAMERATE_UPDATE_RATE)

#define NETWORK_KEY_SIZE 4 		// how many 64 bit chunks for a key to use (e.g: 4 = 256 bit keys)
#define MAX_TRACKED_OBJECTS 512
#define MAX_CLIENTS 16
#define MAX_BLOCKED_CLIENTS 32
#define MAX_PACKETS_READ 64
#define CLIENT_VIEW_DISTANCE 800.0
#define TRACKED_OBJECT_RATE 2
#define STREAMED_PACKET_MAX_SIZE 2048
#define SERVER_CLIENT_SLOT 0
#define SETUP_STRING_LENGTH 8


//-------------------------------------------------------------------------------------------------


//								Physics values
//-------------------------------------------------------------------------------------------------

#define COLLISION_CYCLES 5
#define COLLISION_DEPTH 16

#define FAST_COLLISION_THRESHOLD 999	// If objectCount is over this, it will switch to the faster but slightly less accurate collision detection

//-------------------------------------------------------------------------------------------------



#ifdef _WIN32
#define EXPORT __declspec( dllexport )
#else
#define EXPORT
#endif

#define GAME_TITLE "My game"
#define LEMON_ENGINE_INFO "Lemon Engine - by Liam Fuentes Pessoa"

#define LEMON_SCRIPT_VERSION "LEMONSCRIPT<1>"
#define LEMON_VERSION "V0.12"


/*

List of callbacks when using 
'#define LEMON_USE_CUSTOM_CALLBACKS'


void StartGame(World *GameWorld);	// On game start (After engine boot-up)						

void InitialiseCustomObject(Object *newObject, World *GameWorld);	// Object initialisation

void UpdateObject(Object *input, World *GameWorld);	// Object behaviour

void Tick(World *GameWorld);	// On new GameTick

void Update(World *GameWorld);	// On new frame

void ExecuteCustomGameEvent(GameEvent *inputEvent, World *GameWorld, RenderFrame *ScreenData);  // called when executing a GameEvent that isn't built-in 

void UpdateCustomLevelFlag(Object *inputFlag, World *GameWorld);	// called when updating a LevelFlag that isn't built-in 

*/

#endif