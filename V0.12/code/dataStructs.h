#ifndef DATA_DEFINED
#define DATA_DEFINED

typedef Uint8 Letter; 

typedef struct World World;

typedef enum FunctionResult 
{
	LEMON_ERROR = -1,
	MISSING_DATA = -2,
	INVALID_DATA = -3,
	LEMON_SUCCESS = 0,
	ACTION_DISABLED = 1,
	EXECUTION_UNNECESSARY = 2,
	FILE_NOT_FOUND = 3
} FuncResult;

typedef enum LemonKey
{
	// These keys represent the physical button locations, not necessarily their values 
	// 48 - 57, 65 - 90 are reserved for ASCII keys
	LMN_ESCAPE,
	LMN_GRAVE,
	LMN_ENTER,
	LMN_SPACE,
	LMN_TAB,
	LMN_LSHIFT,
	LMN_RSHIFT,
	LMN_DELETE,
	LMN_BACKSPACE,
	LMN_COMMA,
	LMN_PERIOD,
	LMN_SLASH,
	LMN_UPARROW,
	LMN_DOWNARROW,
	LMN_LEFTARROW,
	LMN_RIGHTARROW,

	MOUSE_LEFT,
	MOUSE_RIGHT,
	MOUSE_MIDDLE,
	MOUSE_SIDE1,
	MOUSE_SIDE2,

	GAMEPAD_WEST,
	GAMEPAD_SOUTH,
	GAMEPAD_EAST,
	GAMEPAD_NORTH,
	GAMEPAD_DPAD_LEFT,
	GAMEPAD_DPAD_DOWN,
	GAMEPAD_DPAD_RIGHT,
	GAMEPAD_DPAD_UP,
	GAMEPAD_START,
	GAMEPAD_BACK,
	GAMEPAD_GUIDE,
	GAMEPAD_LEFT_SHOULDER,
	GAMEPAD_RIGHT_SHOULDER,
	GAMEPAD_LEFT_STICK,
	GAMEPAD_RIGHT_STICK,

	LMN_KEY_0 = '0',
	LMN_KEY_9 = '9',
	LMN_KEY_A = 'A',
	LMN_KEY_Z = 'Z',

	LMN_UP,
	LMN_DOWN,
	LMN_LEFT,
	LMN_RIGHT,
	LMN_JUMP,
	LMN_INTERACT,
	LMN_INTERACT2,
	LMN_INTERACT3,
	LMN_TEXT_CONFIRM,
	LMN_TEXT_SKIP,
	LMN_MENU_CONFIRM,
	LMN_MENU_BACK,
	LMN_MENU_OPEN,
	LMN_TYPING_END,
	LMN_CONSOLE_OPEN,

	INPUT_COUNT
} LemonKey;

typedef enum ButtonState
{
	BUTTON_RELEASED = 0,
	BUTTON_PRESSED = 1,
	BUTTON_HELD = 2
} ButtonState;


typedef enum ConsoleTextSetting 
{
	CONSOLE_TEXT_DISABLED = 0,
	CONSOLE_ONLY_ERRORS = 1,
	CONSOLE_ALL_EVENTS = 2,
	CONSOLE_TEXT_SETTING_COUNT
} ConsoleTextSetting;


typedef enum ChannelName 
{
	MUSIC_CHANNEL = 0,
	SPEECH = 1,
	PLAYER_SFX = 2,
	OBJECT_SFX = 3,
	CHANNEL_COUNT 	// Simultaniously used as 'last', undefined channel and channel count
} ChannelName;

typedef enum SoundState
{
	SOUND_INACTIVE,
	SOUND_LOADING,
	SOUND_PLAYING
} SoundState;


typedef enum VoiceMode 
{
	VOICE_EACH_CHARACTER = 0,
	VOICE_ONCE
} VoiceMode;

typedef enum PortraitPosition
{
	PORTRAIT_INSIDE_BOX_LEFT,
	PORTRAIT_INSIDE_BOX_RIGHT,
	PORTRAIT_ON_TOP_BOX_LEFT,
	PORTRAIT_ON_TOP_BOX_RIGHT
} PortraitPosition;

typedef enum TextPreset 
{
	BASIC_TEXT = 0,
	BASIC_TOP,
	BASIC_FAST,
	BASIC_FLIP,
	BASIC_TOP_FLIP,
	BLACK_TEXT,
	BLACK_TOP,
	BLUE_FADE,
	SILENT_TEXT,
	SILENT_TOP,
	PLAINTEXT_BOTTOM,
	PLAINTEXT_TOP,
	COMIC_TEXT,
	COMIC_TOP,
	UNDEFINED_PRESET
} TextPreset;

typedef enum TextType 
{
	TEXTBOX_REGULAR_TEXT,
	TEXTBOX_OPTION_PROMPT,
	TEXTBOX_TRIGGER_EVENT
} TextType;


// If the Object's render mode is less than 0 (the default) the sprite is rendered according to the sprite's individual render mode
// Otherwise, it is overridden to be the rendermode of the Object
// Objects essentially can either have the sprites render how they would like to be rendered, or can override it with a single rendermode

typedef enum RenderMode 
{
	DO_NOT_RENDER = -2,
	DEFAULT_TO_SPRITE = -1,
	SINGLE,
	TILE,
	SCALE,
	STATIC_BACKGROUND,
	SINGLE_BACKGROUND,
	TILEPLANE_BACKGROUND,
	TILE_BACKGROUND,
	UNDEFINED_RENDERMODE
} RenderMode;

RenderMode GetRenderMode(const char string[]);
const char* GetRenderModeName(RenderMode input);


//  Order of Object list determines layering of individual Objects within layers
typedef enum Layer 
{
	BACKGROUND = 0,
	MIDDLEGROUND,
	MIDDLEGROUND_2,
	FOREGROUND,
	PARTICLES,
	HUD,
	FRONT_LAYER,
	LAYER_COUNT,
	UNDEFINED_LAYER
} Layer;

const char* getLayerName(Layer input);


typedef enum LemonGameState 
{
    ENCOUNTERED_FATAL_ERROR,
    RESTART_GAME,
	CLOSE_GAME = -1,
	GAMEPLAY = 0,
	LOADING = 1,
	CUTSCENE = 2,
	IN_MENU = 3,
	UNDEFINED_GAME_STATE
} LemonGameState;


typedef enum WorldPhysics 
{
	TOP_DOWN,
	PLATFORMER,
	POINT_AND_CLICK,
	UNDEFINED_PHYSICS
} WorldPhysics;

typedef enum CameraState 
{
	FOLLOW_PLAYER = 0,
	FREE_ROAM = 1,
	FREE_ROAM_RESTRICTED = 2,
	MENU_CAMERA = 3,
	UNDEFINED_CAMERA_STATE
} CameraState;


typedef enum ReservedFlags
{
	RFLAG_DEFAULT 			= 0x00000000,	// 0000
	RFLAG_TO_BE_DELETED		= 0x00000001,	// 0001
	RFLAG_CUTSCENE_IMMUNITY	= 0x00000002,	// 0010
	RFLAG_PRESERVE_OBJECT	= 0x00000004,	// 0100
	RFLAG_PRESERVE_ONCE		= 0x0000000C	// 1100 - activates PRESERVE_OBJECT as well
} ReservedFlags;

typedef enum ObjectState 
{
	EMPTY_OBJECT = -1,				
	DEFAULT_STATE = 0,				
	STATIC_STATE,					
	ACTOR_STATE,					
	UNDEFINED_STATE
} ObjectState;

const char* getObjectStateName(ObjectState input);

 
typedef enum CurrentAction 
{
	IDLE = 0,
	DEFEATED,
	CHASING,
	ATTACKING,
	FLEEING,
	INTERACTION_INTERRUPT,
	MOUSECLICK_INTERRUPT,
	UNDEFINED_ACTION
} CurrentAction;


typedef enum ParentType 
{
	DEFAULT_LINK 		= 	0x0000,
	FINAL_LINK			= 	0x0001,
	POSITION_LINK 		= 	0x0002,
	DIRECTION_LINK   	= 	0x0004,
	SPRITE_LINK 		= 	0x0008,
	ANIMATION_LINK		= 	0x0010,
	TRANSPARENCY_LINK	= 	0x0020,
	HIDDEN_LINK			=	0x0040,
	PARENTLINK_CONFIRM	=	0x0080
} ParentType;


typedef enum SolidShape
{
	RECTANGLE,
	CIRCLE = 2,
	FLAT_SLOPE = 3,
	UNDEFINED_SHAPE
} SolidShape;

const char* getSolidShapeName(SolidShape input);


typedef enum SolidType 
{
	UNSOLID = 0,
	SOLID,
	JUMP_THROUGH,
	BODY,
	PUSHABLE_SOLID,
	UNDEFINED_SOLID
} SolidType;

const char* getSolidTypeName(SolidType input);


typedef enum SolidFlag
{
	DEFAULT_SOLIDFLAG,
	IMPACT_COLLISION,
	PUSH_COLLISION,
	IGNORE_SOLID,
	IGNORE_SELF,
	ONLY_BODIES,
	GET_IGNORED,
	UNDEFINED_SOLIDFLAG
} SolidFlag;

const char* getSolidFlagName(SolidFlag input);


typedef enum ObjectType 
{
	LEVEL_FLAG_OBJ = 0,
	SOLID_BLOCK,	
	FLAT_SLOPE_FLOOR,
	JUMP_THRU_BLOCK,
	PLAYER_OBJECT,
	UI_ELEMENT,
	UI_TEXT,
	PARTICLE,
	HITBOX_OBJ,
	COIN,
	SPRING,
	MOVING_PLATFORM_HOR,
	MOVING_PLATFORM_VER,
	GATE_SWITCH,
	GATE_SWITCH_TIMED,
	VERTICAL_GATE,
	HORIZONTAL_GATE,
	DOOR,
	LEVEL_DOOR,
	PUSHABLE_BOX,
	PROJECTILE,
	BASIC_ENEMY,
	OBJECT_TYPE_COUNT,
	UNDEFINED_OBJECT
} ObjectType;

int getObjectID(const char entry[]);
const char* getObjectIDName(ObjectType input);


typedef enum LevelFlag
{
	LOGIC_RELAY,
	GAME_EVENT_TRIGGER,
	SET_BACKGROUND_TRIGGER,
	DELETE_OBJECT_TRIGGER,
	DELETE_BODY_TRIGGER,
	SET_CAMBOX,
	CAMERA_BOUNDARY,
	FALSE_CAMERA_BOUNDARY,
	LEVEL_TRIGGER,
	LEVEL_TRIGGER_SEAMLESS,
	SET_PLAYER_LAYER,
	LOAD_PART_TRIGGER,
	UNDEFINED_FLAG
} LevelFlag;


typedef enum ParticleSubType 
{
	EMPTY_PARTICLE = 0,
	SPARKLE,
	STATIC,
	UNDEFINED_PARTICLE
} ParticleSubType;


typedef enum UISubType 
{
	BASIC_GRAPHIC = 0,
	LEVEL_FADE,
	OPTION_BUTTON,
	PAUSE_MENU_CONTROLLER,
	PAUSE_HEADER,
	PAUSE_BACKGROUND,
	SETTINGS_MENU_CONTROLLER,
	SETTINGS_HEADER,
	VIDEO_SETTINGS_CONTROLLER,
	SOUND_SETTINGS_CONTROLLER,
	SAVE_OPTIONS_CONTROLLER,
	PLAYER_HUD_CONTROLLER,
	MOUSE_CURSOR,
	UNDEFINED_UI_ELEMENT
} UISubType;

typedef enum TextUISubType 
{
	TEXT_GRAPHIC = 0,
	TEXT_BOX,
	TEXT_CHARACTER,
	TEXT_PORTRAIT,
	TEXT_OPTION_CURSOR,
	UNDEFINED_TEXT_UI_ELEMENT
} TextUISubType;


typedef enum GateSwitch 
{
	SINGLE_SWITCH = 0,
	CHAIN_SWITCH = 1
} GateSwitch;


typedef enum RotationMode 
{
	NORMAL_ROTATION = 0,
	LEFT_RIGHT_ROTATION,
	DONT_ROTATE
} RotationMode;


typedef enum AnimationLoopState
{
	LOOP_INDEFINITELY = -1
} AnimationLoopState;


typedef enum DebugTextRenderMode
{
	DEBUG_TEXT_DISABLED = 0,
	DEBUG_TEXT_SINGLE_OBJECT,
	DEBUG_TEXT_ALL_PARENTS,
	DEBUG_TEXT_ALL_OBJECTS,
	DEBUG_TEXT_MODE_COUNT
} DebugTextMode;


typedef enum DebugTextFormatting
{
	DTFORMAT_SCREEN_RELATIVE,
	DTFORMAT_CAMERA_RELATIVE,
	DTFORMAT_JUSTIFY_TOP,
	DTFORMAT_LIST_SOUND
} DebugTextFormatting;


typedef enum EnginePauseStatus
{
	ENGINE_UNPAUSED,
	ENGINE_PAUSED,
	ENGINE_SINGLE_TICK
} EnginePauseStatus;


typedef enum LemonFileType
{
	LEVELDATA_FILE,
	SAVEDATA_FILE,
	ANIMATION_FILE,
	CUTSCENE_FILE,
	TILESET_FILE,
	FILE_TYPE_COUNT,
	FAKE_FILE,
} LemonFileType;

typedef struct Position2D
{
	float x;
	float y;
} Position2D;

typedef struct Rectangle2D
{
	float x;
	float y;
	float width;
	float height;
} Rectangle2D;

typedef struct Position3D
{
	float x;
	float y;
	float z;
} Position3D;

typedef struct Rectangle3D
{
	float x;
	float y;
	float z;
	float width;
	float height;
	float depth;
} Rectangle3D;

typedef struct LemonFile
{
	LemonFileType type;
	const char *loaded;		// usable data goes here, for example if file must be decrypted
	int index;
	int size;
} LemonFile;

typedef struct soundInstance
{
	SoundState state;
	MIX_Track *audio;

	bool positional;
	Position2D position;

	ChannelName channel;
	char name[MAX_LEN];
	float volume;
	int repeats;
	MIX_StereoGains panLevels;

	struct soundInstance *nextSound;
	struct soundInstance *prevSound;
} SoundInstance;

typedef struct CachedSound
{
	char name[MAX_LEN];
	MIX_Audio *data;
} CachedSound;

typedef struct CachedSoundList
{
	int head;
	CachedSound list[MAX_CACHED_SOUNDS];
} CachedSoundList;


typedef struct soundChannel
{
	int soundCount;
	int Pause;
	float channelVolume;

	float fadeVal;

	SoundInstance *firstSound;
} SoundChannel;

typedef struct PendingSound 
{
	SoundInstance *sound;
	struct PendingSound *next;
} PendingSound;

typedef struct PendingSoundList
{
	bool asyncLoaderOpen;
	int count;
	PendingSound *end;
	PendingSound *start;
} PendingSoundList;

typedef struct SoundMeta
{
	char soundName[MAX_LEN];
	float volume;
	ChannelName channel;
} SoundMeta;


// Regular Sprites (Objects, player, particles, etc.)
typedef struct sprite
{
	SDL_Texture *texture;
	unsigned int height;
	unsigned int width;
	RenderMode RenderMode;

	int spriteID;
	char name[SPRITE_NAME_LENGTH];
} Sprite;


typedef struct AnimationFrame 
{
	Sprite *frameSprite;
	float SpriteXOffset;
	float SpriteYOffset;
	float rotation;

	int soundIndex; // Which sound from animation's soundlist to play - '-1' means no sound
	int eventIndex;
} AnimationFrame;

typedef struct AnimationEvent AnimationEvent;

// Starts counting animation IDs from 1
typedef struct Animation 
{
	struct Animation *nextAnimation;

	AnimationFrame *animationData;
	int frameCount;

	SoundMeta *animationSounds;
	int soundCount;

	AnimationEvent *animationEvents;
	int eventCount;

	char name[ANIMATION_NAME_LENGTH]; 
	int animationID;
	float frameRate;
} Animation;


// Sprite sets that lead to linked lists of sprites corresponding to an Object type;
// only needs to be initialised once per Object type
// Starts counting sprite IDs from 1
typedef struct DisplayAssets
{
	int setID;
	struct DisplayAssets *nextSet;
	struct DisplayAssets *prevSet;

	int useCount;
	int spriteCount;
	Sprite *spriteSet;

	int animCount;
	Animation *Animations;

	int copyCount;
	int *copies;
} SpriteSet;

typedef struct SpriteSetList
{
	SpriteSet *start;
	int SpriteSetCount;
} SpriteSetList;

typedef struct displayData
{
	int currentSprite;
	Sprite *spriteBuffer;

	int currentAnimation;
	int currentFrame;
	float animationTick;
	int animationLoopCount;
	float animationSpeed;
	AnimationFrame *frameBuffer;
	Animation *animationBuffer;

	SpriteSet *spriteSet;

	Layer layer;
	RenderMode RenderModeOverride;
	float size;
	RotationMode rotateMode;
	float spriteXOffset;
	float spriteYOffset;
	int pixelXOffset;
	int pixelYOffset;

	float transparency;		// 0.0 is no transparency - 1.0 is full transparency (invisible) -- SDL uses 0-255 where 255 is no transparency and 0 is fully transparent
	bool hidden;
} DisplayData;


typedef struct PhysicsBox
{
	float xPos;
	float yPos;
	float prevXPos;
	float prevYPos;

	float xSize;
	float ySize;

	float forwardVelocity;
	float yVelocity;
	float xVelocity;

	float PhysicsXVelocity;
	float PhysicsYVelocity;
	float parentXOffset;
	float parentYOffset;

	SolidShape shape;
	SolidType solid;
	SolidFlag flag;
	Layer collideLayer;

	double direction;
	short xFlip;
	short yFlip;
	bool crouch;
} PhysicsBox;


typedef struct Object
{
	char name[OBJECT_NAME_LENGTH];	// unique identifier for Object 		
	int ObjectID;
	ObjectState State;
	CurrentAction Action;
	ReservedFlags reserved;

	struct Object *Parent;
	ParentType ParentLink;

	PhysicsBox ObjectBox;
	DisplayData ObjectDisplay;

	struct Object *nextObject;
	struct Object *prevObject;	
	const int index;
	int instanceNumber;

	// Multi-purpose args
	int arg1;
	int arg2;
	int arg3;
	int arg4;
} Object;

typedef struct ObjectReference
{
	Object *obj;
	int recordedInstance;
} ObjectReference;

typedef struct ObjectReferenceCache
{
	ObjectReference cache;
	char name[OBJECT_NAME_LENGTH];
} ObjectReferenceCache;

typedef enum GameEventID
{
	NO_EVENT = 0,
	EVENT_SWITCH_LEVEL,
	EVENT_SWITCH_LEVEL_SET_POS,
	EVENT_PLAY_CUTSCENE,
	EVENT_ADD_OBJECT,
	EVENT_DELETE_OBJECT,
	EVENT_ADD_PARTICLE,
	EVENT_SET_GAME_FLAG,
	EVENT_CHANGE_GAME_FLAG,
	EVENT_PLAY_SOUND,
	EVENT_CHAT_MESSAGE,
	EVENT_MOVE_PLAYER,
	EVENT_TELEPORT_PLAYER_TO_EXIT_DOOR,
	EVENT_LOAD_LEVEL_PARTITION,
	EVENT_CONSOLE_COMMAND,
	EVENT_SET_TICKRATE,
	EVENT_FREEZE,
	EVENT_SET_BRIGHTNESS,
	EVENT_SET_SCREEN_SIZE,
	EVENT_SET_SCREEN_SIZE_SCALE,
	EVENT_ENABLE_FULLSCREEN,
	EVENT_DISABLE_FULLSCREEN,
	EVENT_ENABLE_FULLSCREEN_SCALE,
	EVENT_ADD_HURTBOX,
	EVENT_COUNT,
	UNDEFINED_EVENT
} GameEventID;

const char* getEventName(GameEventID input);
GameEventID getEventID(const char input[]);


typedef enum ArgType
{
	ARG_UNUSED,
	ARG_STRING,
	ARG_FLOAT,
	ARG_INTEGER,
	ARG_TICK,
	ARG_OBJECT,
	ARG_POSITION,
	ARG_RECTANGLE
} ArgType;

typedef union ArgData
{
	char string[MESSAGE_LENGTH];
	float fNumber;
	int iNumber;
	Uint64 tickValue;
	ObjectReference object;
	Position2D position;
	Rectangle2D rectangle;
} ArgData;

typedef struct GameEventArg
{
	char name[EVENT_ARG_NAME_MAX_LEN];  
	ArgType type;	
	ArgData data;
} GameEventArg;

typedef struct GameEvent
{
	GameEventID EventID;
	GameEventArg args[EVENT_VAR_COUNT];

	int clientID;
} GameEvent;

typedef struct GameEventManager
{
	GameEvent Events[MAX_QUEUED_GAME_EVENTS];
	int nextAvailable;
	int eventsPending;
} GameEventManager;


typedef struct AnimationEvent
{
	GameEvent event;
	bool executeNextEvent;
} AnimationEvent;


typedef int (*TriggerableFunction)(Object*, struct World*);

typedef struct FrameUpdateFunction
{
	struct FrameUpdateFunction *nextFunction;

	Object *inputObject;
	TriggerableFunction FunctionPointer;
} FrameUpdateFunction;


typedef enum GroupType
{
	NO_GROUP,
	GROUP_FRIENDLY,
	GROUP_HOSTILE
} GroupType;

typedef struct ObjectHealth
{
	int health;
	int maxHealth;
	GroupType group;

	int invincibilityTicks;
	Uint64 recoverTick;

	Object *hitbox;
} ObjectHealth;

typedef struct ParryAbility
{
	float damageBoost;
	int boostDuration;
	Uint64 boostEndTick;

	int parryLength;
	int cooldown;
	Uint64 parryEndTick;
} ParryAbility;

typedef struct HurtBox
{
	GroupType group;
	int damage;

	float knockBack;
	ParticleSubType impactParticle;
	bool hitMultiple;	// whether it should delete after hitting one enemy once or if it should persist 

	int lifeTime;		// how many ticks to exist for
	float secondsDelay;
} HurtBox;


typedef struct TileMap
{
	float centerTileX;	
	float centerTileY;
	float tileSize;
} TileMap;

typedef struct Polygon
{
	SDL_Vertex *vertexList;
	int vertices;
	bool quad;
	int *indicies;
} Polygon;

typedef struct Timer
{
	Uint64 startTick;
	Uint64 timerLength;

	bool pause;
	Uint64 pauseTick; 
} Timer;

typedef struct StopWatch
{
	Uint64 startTimeStamp;
	bool pause;
	Uint64 pauseTimeStamp; // when paused, the time value is (pauseTimeStamp - startTimeStamp) 
	// when unpausing increment startTimeStamp by (currentTimeStamp - pauseTimeStamp)
} StopWatch;


typedef struct PhysicsComponent
{
	bool gravity;
	int inAir;
	PhysicsBox *GroundBox;
} PhysicsComponent;

typedef struct ObjectEvent
{
	bool triggerOnce;
	GameEvent event;
} ObjectEvent;

typedef enum ComparisonType
{
	COMPARE_EQUALS,
	COMPARE_NOT_EQUALS,
	COMPARE_LESS_THAN,
	COMPARE_LESS_THAN_EQUALS,
	COMPARE_GREATER_THAN,
	COMPARE_GREATER_THAN_EQUALS,
	COMPARE_UNDEFINED
} ComparisonType;

typedef enum ConditionDataType
{
	COND_DATA_NONE,
	COND_DATA_INT,
	COND_DATA_FLOAT
} ConditionDataType;

typedef enum ConditionType
{
	CONDITION_NUMBER,
	CONDITION_GAMEFLAG,
	CONDITION_GAMEFLAG_EXISTS,
	CONDITION_CURRENT_TICK,
	CONDITION_CURRENT_LEVEL,
	CONDITION_OBJECT_EXISTS,
	CONDITION_OBJECT_DOESNT_EXIST,
	CONDITION_OBJECT_XPOS,
	CONDITION_OBJECT_YPOS,
	CONDITION_OBJECT_HEALTH
} ConditionType;

typedef union ConditionArg
{
	int iNumber;
	float fNumber;
	char gameFlag[MAX_LEN];
	ObjectReferenceCache objectRef;
} ConditionArg;

typedef struct ConditionValue
{
	ConditionType type;
	ConditionDataType dataType;
	ConditionArg argument;
} ConditionValue;

typedef struct ConditionalStatement
{
	ComparisonType expression;

	ConditionValue leftSide;

	ConditionValue rightSide;
} ConditionalStatement;

typedef struct ObjectCondition
{
	ConditionalStatement condition;
} ObjectCondition;

typedef struct ObjectNetworking
{
	int TrackedID;
} ObjectNetworking;

// downside of union approach: bad with memory use, as if any large component exists, ALL component lists will increase
// upside of union approach: much easier to work with as existing functions do not need to be copied/rewritten
typedef union ComponentType
{
	ObjectHealth ObjectHealth;
	ParryAbility ParryAbility;
	HurtBox HurtBox;
	TileMap TileMap;
	Polygon Polygon;
	Timer Timer;
	StopWatch StopWatch;
	PhysicsComponent PhysicsComponent;
	ObjectEvent ObjectEvent;
	ObjectCondition ObjectCondition;
	ObjectNetworking ObjectNetworking;
} ComponentType;

typedef struct ComponentList
{
	int storedComponents;
	
	Sint16 sparse[MAX_OBJECTS];
	int denseID[MAX_COMPONENT_SLOTS];
	ComponentType dense[MAX_COMPONENT_SLOTS];
} ComponentList;


typedef struct ComponentData
{
	ComponentList ObjectHealth;
	ComponentList ParryAbility;
	ComponentList HurtBox;
	ComponentList TileMap;
	ComponentList Polygon;
	ComponentList Timer;
	ComponentList StopWatch;
	ComponentList PhysicsComponent;
	ComponentList ObjectEvent;
	ComponentList ObjectCondition;
	ComponentList ObjectNetworking;
} ComponentData;

#define STACKARRAY_LENGTH MAX_OBJECTS
typedef struct StackArray
{
	int storedElements;
	int array[STACKARRAY_LENGTH];
} StackArray;

typedef struct BSPNode
{
	char axis;
	float edgePos;

	// for debug rendering
	float xPos;
	float yPos;
	float xSize;
	float ySize;

	struct BSPNode *left;
	struct BSPNode *right;
	int height;

	int objectCount;
	Object **objects;
} BSPNode;

typedef struct BSPTree
{
	BSPNode *root;
	int maxHeight;
	int nodeCount;
} BSPTree;

typedef struct ObjectManager
{
	Object Objects[MAX_OBJECTS];

	int objectCount;
	Object *firstObject;
	Object *lastObject;

	Object *availableSlots;

	SpriteSetList spriteSets;

	FrameUpdateFunction *FrameUpdates;

	ComponentData objectComponents;

	StackArray dynamicGeometry;
	BSPTree staticGeometry;

	int renderQueue[LAYER_COUNT][MAX_OBJECTS];
	int renderCounts[LAYER_COUNT];
} ObjectManager;


// Controls the player character
typedef struct PlayerData
{
	Object *PlayerPtr;
	ObjectReference PlayerRef;

	PhysicsBox InteractBox;

	// These variables can be freely modified according to your modified player controller
	int jumpProgress;
	bool jumpHeld;
	float jumpForce;
	int coyoteFrames;
	int jumpRange;
	int cancelRange;

	int coinCount;
} PlayerData;


typedef struct GameFlag
{
	char name[MAX_LEN];
	int nameLength;
	int value;
} GameFlag;



typedef struct TextOptionPrompt
{
	int SelectedOption;
	bool setUpComplete;

	Object *cursor;
	float OptionYPositions[MAX_TEXT_OPTIONS];
	char optionNames[MAX_TEXT_OPTIONS][OPTION_TEXT_MAX_LEN];

	GameEvent *optionTriggers;
	int numberOfOptions;
} TextOptionPrompt;


typedef union TextTypeData
{
	GameEvent *TriggerEvent;
	TextOptionPrompt OptionPrompt; 
} TextTypeData;


typedef struct Font
{
	TTF_Font *font;
	char name[FONT_FILE_NAME_MAX];
	int textCount;
	bool deleteWhenUnused;
} Font;

typedef struct FontList
{
	Font fonts[MAX_LOADED_FONTS];
	int count;
} FontList;

typedef struct Text
{
	float xPos;
	float yPos;

	bool CameraRelative;

	TTF_Text *text;
	Font *usedFont;

	ObjectReference attachedObject;

	char name[TEXT_NAME_MAX_LEN];
} Text;

typedef struct TextList
{
	Text texts[MAX_TEXTS];
	int count;
} TextList;

typedef struct TextSystem
{
	Text texts[MAX_TEXTS];
	int textCount;
	Font fonts[MAX_LOADED_FONTS];
	int fontCount;
} TextSystem;


typedef struct TextBox 
{
	ObjectReference Box;

	char textPhrase[MAX_TEXT_LENGTH];
	char font[FONT_FILE_NAME_MAX];
	
	char voice[MAX_LEN];
	VoiceMode voiceMode;

	char Portrait[SPRITE_NAME_LENGTH];

	TextType textTypeSetting;
	TextTypeData textTypeData;

	TextPreset preset;

	int textDelayTime;
	int textTimer;
	bool Skippable;

	float boxStartPosX;
	float boxStartPosY;
	float boxOffsetX;		// x position within the text box
	float boxOffsetY;		// y position within the text box
	int textLengthSize;		// Maximum amount of pixels from left to right to render text within before going to next line

	int currentIndex;
	float currentXPos;
	float currentYPos;
	int LineSpacing;	// space between lines 
	float TextSize;    	// point size of text characters

	SDL_Color defaultColor;
	SDL_Color color;
} TextBox;


typedef struct Camera 
{
	float CameraX;
	float CameraY;
	float prevCameraX;
	float prevCameraY;

	float minCameraX;
	float maxCameraX;
	float minCameraY;
	float maxCameraY;

	float zoomX;
	float zoomY;
	int width;
	int height;

	float CameraXBuffer;
	float CameraYBuffer;
	CameraState CameraMode;
} Camera;

typedef struct CameraView
{
	Camera cam;
	bool useMainCam;

	float viewXPos;
	float viewYPos;
	float viewWidth;
	float viewHeight;
	double direction;
	Layer layer;

	ObjectReference attachedObj;
	
	SDL_Texture *target;

	Uint64 nextRender;
	Uint64 ticksUntilRefresh;

	bool active;
} CameraView;

typedef struct CameraViewList
{
	CameraView views[VIEW_COUNT];
	int activeViews;
} CameraViewList;

typedef struct RenderFrame 
{
	SDL_Window *Window;
	int screenWidth;
	int screenHeight;
	SDL_Renderer *Renderer;
	TTF_TextEngine *textEngine;

	bool Fullscreen;
	bool Scaled;
	int HUDWidth;
	int HUDHeight;
	float TextXRatio;
	float TextYRatio;
} RenderFrame;


typedef struct TilePlane
{
	Uint8 *tiles;
	int GridWidth;
	int GridHeight;
	int tileWidth;
	int tileHeight;
	float xPos;
	float yPos;
} TilePlane;

typedef struct BackgroundData
{
	SpriteSetList bgSpriteSets;
	Sprite *BackgroundSpriteBuffer;

	float bgParallax;

	RenderMode BackgroundRenderMode;

	TilePlane tileBG;
} BackgroundData;

typedef struct ConditionString
{
	char stringEncoding[MESSAGE_LENGTH];
	int length;
} ConditionString;

typedef struct IfStatementData
{
	ConditionString condition;
	bool elseBranchPresent;
	int branchDistanceIfFalse;	// amount of instructions to skip if false
} IfStatementData;

typedef struct LoopData
{
	int repeatTimes;
	int currentLoop;
	int instructionCount;
} LoopData;

typedef struct ConditionalLoopData
{
	ConditionString condition;
	int instructionCount;
} ConditionalLoopData;

typedef struct ActorAnimation
{
	ObjectReferenceCache actor;
	char animationName[ANIMATION_NAME_LENGTH];
	int loopCount;

	int animationTriggered;
} ActorAnimation;

typedef struct ActorSprite
{
	ObjectReferenceCache actor;
	char spriteName[SPRITE_NAME_LENGTH];
} ActorSprite;

typedef struct ActorCreation
{
	char name[OBJECT_NAME_LENGTH];
	ObjectType objectID;
	float xPos;
	float yPos;
} ActorCreation;

typedef struct ActorMovement
{
	ObjectReferenceCache actor;
	float x;
	float y;
	float speed;
} ActorMovement;

typedef struct ActorRotation
{
	ObjectReferenceCache actor;
	double direction;
} ActorRotation;

typedef struct ActorLayer
{
	ObjectReferenceCache actor;
	Layer layer;
} ActorLayer;


typedef union SceneActionArguments
{
	LoopData loop;
	ConditionalLoopData loopUntil;
	int instructionsToSkip;
	char SceneName[CUTSCENE_NAME_MAX];
	GameEvent TriggerEvent;
	int WaitTicks[2];
	int variableArgs[2];
	IfStatementData sceneIfStatement;
	TextBox sceneText;
	ObjectReferenceCache actor;
	ActorAnimation animate;
	ActorCreation newActor;
	ActorMovement movement;
	ActorRotation rotate;
	ActorLayer layer;
	ActorSprite sprite;
	SDL_FRect box;
	SoundMeta soundData;
	int cameraMode;
} SceneActionArguments;

typedef enum SceneActionID
{
	SCENE_END,
	SCENE_REPEAT,
	SCENE_REPEAT_UNTIL,
	SCENE_REPEAT_WHILE,
	SCENE_SKIP_INSTRUCTIONS,
	SCENE_IF_STATEMENT,
	SCENE_SWITCH_CUTSCENE,
	SCENE_TRIGGER_GAME_EVENT,
	SCENE_DISABLE_PLAYER,
	SCENE_ENABLE_PLAYER,
	SCENE_WAIT,
	SCENE_CHANGE_FLAG_BY,
	SCENE_SET_FLAG_TO,
	SCENE_CHANGE_FLAG_BY_FLAG,
	SCENE_SET_FLAG_TO_FLAG,
	SCENE_SAY_TEXT,
	SCENE_PLACE_INVISIBLE_WALL,
	SCENE_CREATE_ACTOR,
	SCENE_RELEASE_ACTOR,
	SCENE_SHOW_ACTOR,
	SCENE_HIDE_ACTOR,
	SCENE_ANIMATE_ACTOR,
	SCENE_ANIMATE_ACTOR_WAIT,
	SCENE_SET_ACTOR_SPRITE,
	SCENE_SET_ACTOR_POS,
	SCENE_SET_ACTOR_SIZE,
	SCENE_MOVE_ACTOR,
	SCENE_MOVE_ACTOR_X,
	SCENE_MOVE_ACTOR_Y,
	SCENE_MOVE_ACTOR_TO,
	SCENE_ROTATE_ACTOR,
	SCENE_SET_ACTOR_DIRECTION,
	SCENE_SET_ACTOR_LAYER,
	SCENE_PLAY_SOUND,
	SCENE_SET_CHANNEL_VOL,
	SCENE_CHANGE_CHANNEL_VOL,
	SCENE_SET_CAMERA_POS,
	SCENE_SET_CAMERA_MODE,
	SCENE_MOVE_CAMERA,
	SCENE_MOVE_CAMERA_TO,
	SCENE_MOVE_CAMERA_TO_OBJECT,
	SCENE_SET_CAMERA_ZOOM,
	SCENE_CHANGE_CAMERA_ZOOM,
	SCENE_CHANGE_CAMERA_ZOOM_TO,
	SCENE_ACTION_COUNT
} SceneActionID;

const char* GetSceneActionName(SceneActionID input);


typedef struct SceneAction
{
	SceneActionID ActionID;

	SceneActionArguments ActionData;

	struct SceneAction *nextAction;
	struct SceneAction *prevAction;
} SceneAction;

typedef struct CutsceneManager
{
	char CurrentCutscene[CUTSCENE_NAME_MAX];
	SceneAction *ActionQueue;
	SceneAction *nextAction;
	int SceneActionCount;
} CutsceneManager;

typedef struct ChatMessage
{
	Uint64 tickSent;
	int speakerID;
	char message[MESSAGE_LENGTH];
} ChatMessage;

typedef struct MessageLog
{
	int nextAvailable;
	int select;

	int scrollVal;
	int displayLines;

	int logCount;
	ChatMessage Log[MESSAGE_LOG_COUNT];
} MessageLog;


typedef struct World
{
	Camera MainCamera;
	CameraViewList CameraViews;

	PlayerData Player;
	ObjectManager ObjectList;

	BackgroundData WorldBackground;

	TextSystem TextSystem;

	int GamePaused;
	int level;
	LemonGameState GameState;
	GameEventManager GameEvents;

	CutsceneManager SceneManager;

	WorldPhysics PhysicsType;
	float GlobalGravityY;
	float GlobalGravityX;
} World;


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
	PACKET_GAME_EVENT_CONTD,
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
	PACKET_HEALTH_UPDATE,
	PACKET_PLAYER_UPDATE
} PacketType;


typedef struct NetworkObjectData
{
	char name[OBJECT_NAME_LENGTH];	
	int ObjectID;
	ObjectState State;
	CurrentAction Action;
	ReservedFlags reserved;

	ParentType ParentLink;

	int arg1;
	int arg2;
	int arg3;
	int arg4;
} NetworkObjectData;

typedef struct TrackedObjectUpdate
{
	NetworkObjectData object;
	PhysicsBox box;	

	int trackedID;	
	int ownerClientID;
} TrackedObjectUpdate;

typedef struct TrackedDisplayUpdate
{
	DisplayData display;

	int trackedID;	
	int ownerClientID;
} TrackedDisplayUpdate;


typedef struct TrackedHealthData
{
	int ObjectHealth;

	int trackedID;	
	int ownerClientID;
} TrackedHealthData;

typedef struct TrackedObjectResponse
{
	int clientTrackedID;

	int serverTrackedID;	// if this is < 0, it means the object was rejected
							// if >= 0, it was accepted and the value is its trackedID in the server
} TrackedObjectResponse;

typedef struct TrackedObjectDeletion
{
	int deletedID;
} TrackedObjectDeletion;

// first msg sent to server when connecting
typedef struct ClientSetup
{
	char setupString[SETUP_STRING_LENGTH];
	int trackedObjectCapacity;
} ClientSetup;

typedef struct NetworkKey
{
	Uint64 chunk[NETWORK_KEY_SIZE];
} NetworkKey;

// response to client setup
typedef struct ServerSetup
{
	char setupString[SETUP_STRING_LENGTH];
	int trackedObjectCapacity;

	bool passwordRequired;
	NetworkKey serverPublicKey;
	NetworkKey generator;
	NetworkKey modulus;
} ServerSetup;

// response to server setup
typedef struct ClientEntrance
{
	char password[MAX_LEN];
	char clientUsername[MAX_LEN];
} ClientEntrance;

// response to client entrance
typedef struct ClientWelcome
{
	int assignedClientID;
	int level;
	int tickRate;
} ClientWelcome;

typedef struct ClientData
{
	int clientID;
	char clientUsername[MAX_LEN];
} ClientData;

typedef struct DisconnectData
{
	int clientID;
	char reason[MAX_LEN];
} DisconnectData;

typedef struct NetworkCommand
{
	char command[CONSOLE_COMMAND_LEN];
	char arguments[TYPED_INPUT_MAX_LEN];
} NetworkCommand;

typedef struct NetworkVariable
{
	char name[CONSOLE_COMMAND_LEN];
	char value[CONVAR_VALUE_LEN];
} NetworkVariable;

typedef union PacketData
{
	ClientSetup clientSetup;
	ServerSetup setup;
	NetworkKey clientPublicKey;
	ClientEntrance clientEnter;
	ClientWelcome welcome;
	ClientData clientInfo;
	Position2D campos;
	NetworkVariable convar;
	NetworkCommand command;
	DisconnectData disconnect;
	GameFlag flag;
	TrackedObjectUpdate objectData;
	TrackedDisplayUpdate displayUpdate;
	TrackedHealthData healthData;
	TrackedObjectResponse response;
	TrackedObjectDeletion deletion;
	PlayerData playerData;
} PacketData;

typedef struct NetworkPacket
{
	Uint64 padding;	// used for encryption

	PacketType type;
	PacketData data;
	Uint64 tickSent;
} NetworkPacket;

typedef struct TrackedObject
{
	int ownerID;	// indicates who 'owns' this object
	int trackedID;	// location of object within the server (client only)
	bool clientDeleted;

	float prevXPos;
	float prevYPos;
	ObjectReference object;
	World *OriginWorld;
} TrackedObject;

typedef enum ConnectionType
{
	OFFLINE,
	SERVER,
	CLIENT
} ConnectionType;

typedef enum ConnectionState
{
	CONNECT_STATE_DISCONNECTED,
	CONNECT_STATE_RESOLVING_ADDRESS,
	CONNECT_STATE_CREATING_SOCKET,
	CONNECT_STATE_CONNECTED,
	CONNECT_STATE_ERROR
} ConnectionState;


typedef enum ClientID
{
	NO_CLIENT_ID = -4,
	AWAITING_CLIENT_ID = -3, 
	LOCAL_CLIENT_ID = -2, 
	SERVER_CLIENT_ID = -1
} ClientID;

typedef enum ClientState
{
	CLIENT_STATE_DISCONNECTED,
	CLIENT_STATE_START,
	CLIENT_STATE_AWAITING_KEY,
	CLIENT_STATE_SECURED,
	CLIENT_STATE_JOINED,
	CLIENT_STATE_LEAVING
} ClientState;

typedef struct PacketBuffer
{
	NetworkPacket packet;
	int bytesRead;
} PacketBuffer;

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

typedef struct LargePacketBuffer
{
	Uint8 buffer[STREAMED_PACKET_MAX_SIZE];
	int bytesRead;
	int size;
} LargePacketBuffer;

typedef struct NetworkData
{
	ConnectionType connectMode;
	ConnectionState connectionStatus;
	Uint64 NetworkTick;

	MessageLog Chat;

	float timeElapsed;
	
	char setUpString[SETUP_STRING_LENGTH];

	Uint16 serverPort;
	NET_Address *serverAddress;
	ClientID clientID;
	char serverUsername[MAX_LEN];
	
	GameEventManager NetworkEvents;

	TrackedObject TrackedObjects[MAX_TRACKED_OBJECTS];
	Sint16 TrackedIDs[MAX_TRACKED_OBJECTS];
	int TrackedObjectCount;

	NET_Server *Server;
	ClientSlot Clients[MAX_CLIENTS];
	LargePacketBuffer *streamedData;
	int clientCount;

	NET_Address *blockedIPs[MAX_BLOCKED_CLIENTS];
	int blockedIndex;
	char serverPassword[MAX_LEN];
} NetworkData;


typedef struct MouseData
{
	int LeftButton;
	int RightButton;
	int MiddleButton;
	int SideButton1;
	int SideButton2;

	float xPos;
	float yPos;
	float prevXPos;
	float prevYPos;

	float wheelY;
	float wheelX;
} MouseData;

typedef struct GamePadData
{
	SDL_JoystickID ID;
	SDL_Gamepad *gamepad;

	int dPadUp;
	int dPadDown;
	int dPadLeft;
	int dPadRight;

	int northButton;
	int southButton;
	int westButton;
	int eastButton;

	int leftShoulder;
	int rightShoulder;
	float leftTrigger;
	float rightTrigger;

	int start;
	int back;
	int guide;

	int leftStick;
	int rightStick;
	float leftStickX;
	float leftStickY;
	float rightStickX;
	float rightStickY;
} GamePadData;


typedef struct EngineConfig
{
	const int MaxGameEvents;
	int MaxSoundsPerChannel;
	int MaxTextQueueLength;
	int MaxSceneActions;

	const int MaxObjects;
	int MaxParticles;
	int ReservedObjects;
	int PreservedSpriteSets;

	int GameTicksPerSecond;
	Uint64 TickDelta;

	bool SlowDisk;
	bool Interp;

	Sprite *DefaultTexture;
} EngineConfig;


typedef struct RenderConfig
{
	bool drawSprites;
	bool drawBackGround;
	bool drawHUD;
	bool drawParticles;
	bool drawCamViews;

	bool drawBSP;
	bool drawHitboxes;
	int HitboxThickness;

	int maxObjects;
	int maxParticles;
	int maxUIElements;

	int drawnObjects;

	int RendersPerSecond;
	Uint64 RenderDelta;
	float timeSlice;

	bool vSync;
} RenderConfig;


typedef struct TypedInput
{
	char string[TYPED_INPUT_MAX_LEN];
	int index;
} TypedInput;

typedef FuncResult (*TypedInputCallback)(TypedInput*, World*);

typedef struct TextConfig
{
	int portraitSize;
	float defaultTextPointSize;
	char defaultFont[FONT_FILE_NAME_MAX];

	bool Typing;
	bool TypingPaused;
	TypedInput userInput;
	float cursorXPos;
	float cursorYPos;
	Text *typingText;
	TextSystem *typingTextSource;
	TypedInputCallback typingCallback;
} TextConfig;


typedef enum ConsoleFlag
{
	CONFLAG_NONE		= 0x0000,		// the default: can be set without cheats, server overwrite its' value
	CONFLAG_CHEAT 		= 0x0001,		// Makes the command only usable when cheats are enabled
	CONFLAG_SERVER_SIDE = 0x0002,		// The command belongs to the server: when online, only the server can modify it
	CONFLAG_NOTIFY		= 0x0004,		// (only for console variables) When the variable is modified, a message will be printed in the console/chat
	CONFLAG_PROTECTED 	= 0x0008		// This command will never be written to save files and disables the notify flag; useful if you dont want users to see this variable
} ConsoleFlag;

typedef FuncResult (*ConsoleCommandFunction)(LemonFile *, World *);

typedef struct ConsoleCommand
{
	char name[CONSOLE_COMMAND_LEN];
	char helpString[CONSOLE_HELP_LEN];
	ConsoleFlag flags;

	char formatString[MAX_LEN];
	ConsoleCommandFunction function;
} ConsoleCommand;

typedef enum ConsoleVariableType
{
	CONVAR_INT,
	CONVAR_FLOAT,
	CONVAR_BOOL,
	CONVAR_STRING
} ConsoleVariableType;

typedef union ConsoleVariableData
{
	char string[CONVAR_VALUE_LEN];
	float fValue;
	int iValue;
	bool bValue;
} ConsoleVariableData;

typedef struct ConsoleVariable
{
	int nameLength;
	char name[CONSOLE_COMMAND_LEN];
	char helpString[CONSOLE_HELP_LEN];
	ConsoleFlag flags;

	ConsoleVariableData value;
	ConsoleVariableType valueType;
} ConsoleVariable;

typedef struct ConsoleVariableList
{
	ConsoleVariable variables[MAX_CONSOLE_VARIABLES];
	int indices[MAX_CONSOLE_VARIABLES];
	int varCount;
} ConsoleVariableList;

typedef struct CustomBinding
{
	LemonKey key;
	char command[MESSAGE_LENGTH];
	struct CustomBinding *next;
} CustomBinding;

typedef struct CustomBindings
{
	CustomBinding *first;
	int count;
} CustomBindings;


typedef struct DebugConfig
{
	TextSystem DebugTexts;
	SDL_Color DebugTextColour;
	float DebugTextPointSize;

	Text ConsoleText[2];
	bool consoleOpen;
	MessageLog consoleHistory;
	float consoleXPos;
	float consoleYPos;
	bool consoleFocus;

	ConsoleCommand commands[MAX_CONSOLE_COMMANDS];
	ConsoleVariableList variableList;
	CustomBindings bindings;

	MessageLog userInputHistory;

	int PauseEngine;

	int DebugTextDisplayMode;
	int DebugTextInfoPreset;
	int DebugOverlay;
	int FPSCounter;
	int CameraInfo;
	int SoundInfo;
	bool showEvents;
	bool showSceneActions;
	bool showSpriteset;
	bool showErrors;

	bool noclip;
} DebugConfig;


typedef struct InputManagerData
{
	Uint64 lastInputTick;
	ButtonState Buttons[INPUT_COUNT];

	MouseData MouseInput;

	GamePadData GamePadInput;

	int InputFocuses[MAX_INPUT_LEVEL];
	int InputLevel;
} InputManagerData;

typedef struct EngineClock
{
	Uint64 TickNumber;
	Uint64 EngineStartTime;
	float deltaTime;

	int FramesElapsed;
	Uint64 FrameTimer;
} EngineClock;

#endif


//Global variables/data
EXPORT extern RenderFrame ScreenData;

EXPORT extern GameFlag GameFlags[GAME_FLAG_COUNT];

EXPORT extern NetworkData Networking;

EXPORT extern EngineConfig EngineSettings;

EXPORT extern RenderConfig RenderSettings;

EXPORT extern TextConfig TextSettings;

EXPORT extern DebugConfig DebugSettings;