# v0.12
26/12/26

*Relays and Polish*

## New Features:

- Added 'EVENT_ADD_OBJECT' and 'EVENT_DELETE_OBJECT' GameEvents to add/delete specific objects by name.

- Animation files can now have additional commands applied to loaded Sprites, such as 'setname' for changing the name of a Sprite, 'pixelmode'/'linearmode'
to modify how the renderer scales the Sprites, etc.

- Added LogicRelays. These are LevelFlag Objects that trigger a GameEvent when a specific condition, or set of conditions are met. For example:
```
LogicRelay: "TestRelayName" (Object.Exists("Ceiling")) and ((Object.Health("Ceiling") < 1) or (GameFlag("Earthquake") > 0))
{ 
   GameEventTrigger: "Delete Object"   { String "name" = "Ceiling", triggerOnce = true }  
   ->                "Play Sound"      { String "path" = "Crash.mp3", float "volume" = 1.0 }
}
```
This example demonstrates a LogicRelay that triggers when an Object named 'Ceiling' has its health below 1 or the GameFlag 'BuildingDamage' is 1, as long as it exists. 
On triggering, it deletes the Object and plays a sound. Any number of GameEvents can be chained together with the '->' operator. It is also set to trigger only once.
Objects, GameFlags, and more can trigger GameEvents using relays, allowing for complex level interactions.

- LevelData conditional load statements, Cutscene if statements and Cutscene repeat conditions now also use the new conditional system, and multiple conditions can be 
checked for with the same syntax as LogicRelays. Conditional load statements now use the keyword "If"/"LoadIf" instead of "If"/"IfVariable".

- GameEvent Triggers can now be connected in chains via LemonScript files, allowing one trigger to execeute many events in sequence. For example: 
```
GameEventTrigger: 2000, 0, 64, 64, 
   "Console Command"     { String command = "say This_Is_The_First_Command!" }
   ->    "Console Command"    { String command = "say This_Is_The_Second_Command!" }
   ->    "Console Command"    { String command = "say This_Is_The_third_Command!" }
```

- All Client's Cameras are now tracked when connected to a Server.

- HealthComponents have been renamed to 'ObjectHealth' and can now create a seperated HitBox Object that can be positioned/shaped independently of the Object's 
collision box. To use this, call "addObjectHealthWithHitbox()".

- Typed Input can now execute callback functions that you can provide when the user has entered their input.

- The console can now be moved around the screen by clicking and dragging.

- Added the ObjectReference data structure; it is used to store a referenced to a specific instance of an Object and can be used with associated functions to
safely retreive, compare and delete Objects. 

- Added Animation Events; GameEvents that can be triggered by animations, which can be added via the LemonScript animation files. To add a reference to the Object
which called the event, add "CallerObject" as an argument to the GameEvent. For Example:
```
NewAnimation: Run 30
AddFrame:   StickMan_Run1 
AddFrame:   StickMan_Run2
AddFrame:   StickMan_Run3  # spawns a particle on 'CallerObject' with an offset of (0, -20.0)
AddFrame:   StickMan_Run4 { GameEvent: "Add Particle" { int "animation" = 1, position "pos" = (0.0, -20.0), CallerObject }  } 
# etc...
```

- Added a standardised way of disabling/enabling Input detection, using EnableInput(), DisableInput(), and RestoreInputLevel(). Any time the input level 
is set higher than some code block expects, all input is read as blank. In order to read inputs at level 1 for example, EnableInput(1) is called before checking, 
and then RestoreInputLevel(1) is called to reset the level to what it was before. Similarly, if the level is to 2 running these functions at level 1 will not 
allow them to re-enable input. The default level is 0, and UIElements operate on level 1. 
This mecahnic is useful for things like menu elements that should take player input priority over game elements behind it.

- Added CustomBinds, a way of implementing console commands mapped to input keys at runtime. They can be created and destroyed with the 'Bind' and 'RemoveBind'
console commands respectively.

- Added the '[LemonFile](Docs/Data_LemonFile.md)' data structure, used to hold a LemonScript's file contents in memory to be read and parsed. Files read this way now 
load in their contents all at once and are closed, before decrypting (if necessary) the read data and passing it along to the text parsing code to operate on like before.
Because of this, encryption/decryption is a simple implementation detail and the LemonScript text parsers can be used with regular text as well, as long as the data is
fed in this same format.

- Added the InputManager and inputManager.c file, an encapsulation of all hardware input data and handler code for better organisation.

- Added Position2D, Rectangle2D, and ObjectReference data types as possible arguments for GameEvents, with ObjectReferences that reference TrackedObjects being 
transmitted safely across the network in a way the receiver can understand.

- Added the [TextSystem](Docs/Data_TextSystem.md) data structure to replace the TextList and FontList and to enforce font association.

- Added the debug.c file to hold code for debug text, hitboxes and other elements.

- The default behaviour of the Pause menu now includes functionality for Disconnecting from a Server if connected to one, and closing a Server if hosting one.

- Added basic Networking encryption using a Diffie-Hellman exchange a key that is then used for symmetric CBC-encryption. The key size can be modified in increments of
64 bits via the constant NETWORK_KEY_SIZE in [config.h](V0.12/code/config.h) up to 2048 bit, the default is 256 bit.


## Structure Changes

- Sprite loading functions such as 'loadSprite' and 'loadSpriteFromPath' no longer require a seperate file name and folder name to load their sprites, 
instead they accept the entire path from the 'LemonData/Sprites/' folder.

- Replaced the BulletComponent with the HurtBox. The HurtBox is a generalised way to inflict damage/knockback on contact with the Object's hitbox.

- Comments within LemonScript files now use the '#' character instead of '>'.

- Animation files now read animation frame offset values differently. Instead of unlabelled numbers after the name of the sprite, a seperate bracketed statement can 
define individual values with keywords, following the syntax of the PlaySound instruction.
For Example
```
AddFrame:   StickMan_Parry   { XOffset: 15.5, rotation: 45.0, GameEvent: "Console Command" { String command = "say \"Triggered from animation!\"" } }

```
applies an XOffset and a rotation offset, but no YOffset on this frame. It also schedules a GameEvent to execute when this frame appears.

- The function 'StringsEqual' has been renamed to "StringEquals".

- File reading now uses the 'LemonFile' struct to be able to encrypt and decrypt lemon (.lem) files.

- Moved the 'GroundBox' and 'inAir' variables from the PhysicsBox into the PhysicsComponent.

- Added the CutsceneManager struct, used to encapsulate and control Cutscene data. The World struct now uses these instead of storing the data directly.

- Sprites are now allocated as a contiguous array into a Spriteset, to improve performance and memory use.

- CONFLAG_PROTECTED no longer has any effect on whether a command/variable gets transmitted over the network. If the command/variable should not be transmitted, 
do not add the CONFLAG_SERVER_SIDE flag.

- The Buttons array, MouseInput struct and GamePadInput struct are now all contained within the new InputManager.

- The [Developer Console](Docs/Doc_DeveloperConsole.md) now uses the same interface as file-reading instead of its own text parser. This simplifies the code greatly
and makes commands use the same scripting syntax as LemonScript.

- Animation function calls (such as [PlayAnimation()](Docs/Func_PlayAnimation.md)) now only require the name/index and the [DisplayData](Docs/Data_DisplayData.md).
The loop count can be modified seperately with the [SetAnimationLoopCount()](Docs_Func_SetAnimationLoopCount.md) function.

- Network Packet sending is now controlled via the [WritePacketToClient()](Docs/Func_WritePacketToClient.md) function, which handles encryption for you.


## Bug fixes/Improvements

- SceneActions that interact with Objects no longer need to search for their specific Object every Tick, instead they find the Object once and store an
ObjectReference to it, and updating it if the Object gets deleted. This means significantly less Object searching during cutscenes. (This optimisation also
applies to LogicRelays.)

- The rendering pipeline has been optimised, instead of having to iterate through the ObjectList up to once per layer, it now utilises a rendering queue 
to require only iterating once, and only over Objects that will be rendered.

- CameraViews now correctly render when placed on the HUD layer.

- Improved ConsoleCommand and ConsoleVariable Network Packets to omit any unnecessary information.

- Network Packets are now smaller (.33kb - .20kb) and TrackedObjects now do not get transmitted when out of a certain range (defined by 'CLIENT_VIEW_DISTANCE') 
and only periodically update the Object and DisplayData structs (adjusted by 'TRACKED_OBJECT_RATE'), reducing bandwidth while minimally affecting output.

- An improvement made to the GameEvent Manager means bugs involving adding new GameEvents while executing other events no longer occur.

- The 'Kick' command can now also kick clients via their ID, by simply specifying a number outside of quotation marks instead of their username.

- The Async Audio Loader no longer iterates over all sounds, and instead works with a mutex-controlled queue. This improves efficiency and prevents potential race
conditions.

- Fixed receiving incomplete Packets being read as normal and future received Packets becoming misaligned. Data can now be streamed via PacketBuffers when only
portions of a Packet are received.

- Fixed the Background renderering incorrectly when the Camera is zoomed.

- Fixed minor Text rendering issues related to Camera zooming.

- Removed automatic file extension iteration. This means when loading a file, the engine will no longer attempt multiple different extensions if it cannot find a file
with the given path. This improves performance and is also easier to understand. Now the path given will always be used, unless no extension is detected in the path, in
which case a single default extension will be tried. 

- When typing input is activated, (via StartTyping()) the text supplied to render the input onto will now be automatically removed. (Previously this was something you
would've had to have done manually.)

- Audio files that are too large will now be streamed, instead of loaded all at once. Notably, these sounds will not be cached for future playback.

- Any audio loaded on the Async Audio Loader will now also be cached, via a mutex lock. Previously these sounds were never cached due to an oversight.

- Files now remove all comments as they are opened, meaning all LemonScript parsing no longer needs to check for them.

- Rendering now changes the size of the provided [Camera](Docs/Data_Camera.md) instead of using the 'SDL_SetRenderScale()' function to modify screen coordinates.
The main benefit of this is that Camera positioning trickery is no longer required to acheive the zooming affect, fixing many bugs and simplifying the code. (i.e: The Camera
no longer requires a correction to be applied before it can be used for rendering.)
As a consequence of this change, modifying the zoom or Camera viewport size requires calling the [SetCameraZoom()](Docs/Func_SetCameraZoom.md) and [SetCameraSize()](Docs/Func_SetCameraSize.md) functions respectively.


# v0.11
05/09/26

*Networking Update*

## New Features:

- Added basic networking: One instance can host a server while other players can join as clients. 
   -  Certain game events and objects can be transmitted from clients to servers and vice-versa.
   -  Includes a basic chat mechanic, currently only visible through the console that has modifiable usernames for each player.
   -  Console commands with the 'CONFLAG_SERVER_SIDE' flag can be communicated via the network.
   -  Game flags on a client's instance can also be controlled via the server.
   -  All networking functionality can be disabled by setting the 'LEMON_NETWORKING_ENABLED' macro to false in the config file.

- Added the 'ObjectEvent' component type. [Objects](Docs/Data_object.md) can now store a game event to execute when desired; especially useful for level flag objects.

- Added interpolation that can be optionally enabled at compile-time. This smooths out motion based on the positions of objects and cameras one tick ago. This allows for smooth 
motion with high refresh-rate monitors, even at low tickrates.

- Added multi-colour rendering to [TextBoxes](Docs/Data_TextBox.md), allowing for text to change colour mid-typing. For example: ```"Watch out for <BLUE>Stop signs<DEFAULT>."```
(This will display white text with the 'stop signs' phrase coloured in blue.)
New colours can be added via the 'setTextBoxColor' function in the 'TextHandler' file.

- Added the 'EVENT_CONSOLE_COMMAND' event, which allows any command to be entered into the console via a [GameEvent](Docs/Data_GameEvent.md) or LevelFlag. 

- Added [Console Variables](Docs/Data_ConsoleVariable.md), a standardised variable that can be accessed/modified by the console. Console Variables are stored as a list, so you must either save a
reference to one or search for it via [GetConsoleVariable()](Docs/Func_GetConsoleVariable.md). A default value can be set, as well as flags that indicate special behaviour (For example CONFLAG_CHEAT means the 
variable can only be changed when cheats are active, CONFLAG_SERVER_SIDE means the variable is synced with the server if connected to one and cannot be modified by clients, etc.)

- Added the 'RepeatUntil' and 'RepeatWhile' [SceneActions](Docs/Data_SceneAction.md), usable in LemonScript files.

- Added BSPTrees to store static Objects for faster collision detection.

- Loaded [Sprites](Docs/Data_Sprite.md) can now be loaded as 'PixelMode' or 'LinearMode' by adding the repective phrase next to the associated 'AddSprite' command in Animation LemonScript files.
This will affect how the pixels in the sprite will be rendered when scaled; Aliasing will interpolate the pixels while Pixel will choose the nearest neighbour.


## Structure Changes

- Animations are now always contiguously allocated, you no longer have the option of loading them as a linked list. (This results in a slight reduction in memory use and likely
better performance.)

- The HUD layer will now render based on the ScreenData's HUDWidth and HUDHeight variables, allowing the dimensions of the HUD to remain constant relative to the screen dimensions.
Graphics are stretched but text is automatically re-sized and re-positioned to render at the highest possible resolution.

- TextBoxes are now a type of SceneAction, instead of using an action to coordinate themselves during cutscenes. As part of this, the TextQueue in the World struct has been 
removed and TextBox behaviour is more consistent. (TextBoxes can also be repeated when placed in loops.)

- Removed the 'parallelAction' variable from SceneActions and consequently the 'WaitUntil' command.

- SceneActions no longer store a reference to an ActorObject when first created and instead lookup the desired Object by name during runtime. This improves functionality
and is more reliable, at the cost of performance.

- Removed 'Object caching' due to lack of usefulness. The original intention of this feature was to allow for levels that modified its layout as you progress, but since
the Level Partitions fulfill the same purpose in a much more straightforward way, the caching feature had no purpose.


## Bug fixes/Improvements

- Commands now have restrictions based on the 'cheats' variable in EngineSettings. Connecting to a server will enforce the server's cheats value on the client, but otherwise it
can be modified by the 'cheats' command. 

- The HealthComponent now also tracks an objects 'GroupType' to control what objects it can be damaged by and can in turn inflict damage onto. (In other words, its affiliation.)

- Animation playback can now skip frames (if enough time has passed) instead of always only advancing by one at a time.

- TextBoxes now store their GameEvents as data allocated on the heap, meaning the memory use of the data structure has been reduced significantly by default.

- Fixed a small physics bug where momentum on an Object did not properly decay.


# v0.10
12/04/26

*Ticks and Text*

Happy 1 year anniversary!

## New Features:

- Added the 'TickNumber'. Game ticks are now kept track of for use in timers, debugging, etc.

- Added the Timer component.

- Added the 'PhysicsComponent' which is used to denote which objects should have collision detection/resolution. (At least the type that is built-in.)
In order to enable these physics, simply call 'addPhysics(object)' to do so. This avoids objects that do not need gravity, collision, momentum, etc having to do unnecessary calculations.
(Any objects can be collided *with*, Physics component or not, but for an object to be the one performing the collision, it requires a physics component. )
When adding a physics component, you can decide whether gravity is enabled.

- Added the 'Polygon' component. This can be used to render an arbitrary polygon instead of a simple sprite; the current sprite in the displaydata will be rendered on this polygon
according to texture coordinates supplied. It has transparency but no automatic rotation, as the points of the polygon are plotted manually. Helper functions such as 'addQuad' can
help to simplify the process, as with a quad a box is created that mimics the appearance of regular sprite render, although it allows for shearing and other effects to be applied by
manipulating the vertices, such as with the 'movePolygonVertex' function.

- Added TTF font support for textboxes, using rendered textures for entire blocks of text instead of objects to represent each character. (This mode is currently togglable with 
the 'EXPERIMENTAL_TEXT' flag in config.h, although this may be removed in future versions)

- Added the in-engine command console, allowing commands to be typed and executed within the process. (e.g: setPlayerPos, drawHitboxes, loadLevel, cutscene_play, etc.)

- Added 'Text' that allows you to place regular text using the new TTF renderer anywhere on the screen, with any font, any colour, etc. Use 'addText' or 'addTextToList' for this.
(TextInstances/TextBoxes use a modified form of these.)

- Added the 'play_Cutscene' and 'play_Cutscene_From_File' game event functions to be able to schedule cutscenes safely from anywhere in the code instead of immediately erasing 
data and initialising a new cutscene. To reflect this, the 'StartCutscene' functions have been renamed to 'initialiseCutscene' to make it clearer and more distinct from 
playing a cutscene.

- Added the 'Event_movePlayer' game event function to schedule the movement of the player object; this can be useful across loaded levels or for guaranteeing some action if 
physics may get in the way, for example.

- Added file loading support for several more scene actions:
   -Added the 'WaitUntil' instruction to the cutscene file loader. Any scene action that you wish to be complete before progressing to the next instruction can be performed
   by writing 'WaitUntil:' before the instruction.
   -Added the 'Repeat' instruction to the cutscene file loader. If you wish to have a set of scene actions repeat, you can write 'Repeat:' and then the number of times you want it to repeat before writing the desired instructions within curly brackets; loops can be run inside of loops.
   -Added the 'ReleaseActor' instruction, used to unmark an object as an Actor. This means it will not be deleted once the cutscene ends, as objects marked as Actor always are.
   -Added the 'StaticScene' command that when set to false, allows the cutscene to play during normal gameplay instead of pausing the gameWorld.

- Added the 'TextConfig' and its associated functions to operate the new TTF text renderer. A default font can be set in config.h, and this default can be changed during runtime.

- Added the SolidFlag 'IGNORE_SELF' which makes an object ignore other objects with the same solid type. (Like how ENTITY/BODY works, but as a flag that
can be added regardless of solid type.)

- Added mouse wheel input support; wheelY and wheelX show how fast the wheel is currently moving (positive being moving away from the player's hand or to the right respectively, 
and negative being the opposite), while wheelYDir and wheelXDir show what direction is moving with the same direction mapping, however is only ever -1, 0 or 1.

- Added basic controller support; inputs are located inside the 'GamepadInput' struct. Buttons are labelled according to their position on the controller, in accordance with how SDL 
maps its buttons. Triggers and joysticks are represented by floats which range from -1.0 to 1.0 (left to right for X axis and down and up for Y axis). 

- Added basic 'Camera views', a way to render the gameworld with different cameras at once on the screen to a texture. For example, split screen can be acheived by utilising the main 
camera and a camera view, where the main camera follows player 1, and the camera view follows player 2, or vice versa. The maximum amount of camera views can be configured via the 
'MAX_CAMERA_VIEWS' constant. Use 'addCameraView' to create a new view.
   Camera Views can copy the mian camera or use their own camera.
   Camera Views can be attached to an object to follow its position in the gameworld. An example could be a camera monitor showing another location in the world. 

- Revamped triggerable events on textInstances/textBoxes. Instead of using arbitrary function pointers, the triggerable events now use the GameEvent system. By passing in a
created GameEvent, it is removed from the queue to be re-added when the textBox decides to. This means the textBox code no longer needs to be updated anytime a new triggerable event
needs to be added. A similar mechanism was added to the cutscene scene actions, where an event can be triggered during a cutscene using the 'SceneAction_triggerGameEvent' function.

- Improved how the sound processor handles sounds; sounds recently played are stored for later playback to avoid having to re-load them from disk, with a capacity definable via the
'MAX_CACHED_SOUNDS' constant in config.h. (This means sounds played multiple times no longer consume huge amounts of memory, especially in quick succession.) 
Larger sound files that would cause the game to stutter can be pre-cached to avoid this by calling 'loadAudio([fileName], [folderName])'.

- Revamped GameFlags; they are now an official component of the engine, where each flag has a name and a value, and can be created/loaded from save files, and saved automatically 
to those save files.

- The 'CIRCLE' solidtype is now correctly visuallised and detected by other hitboxes.

- Added the ability to have sounds play during animations on specific frames. This can be done via the animation-data files by adding 
'PlaySound: [SoundName] [optional; volume] [optional; channel ID]' next to the desired frame.


## Structure Changes:

- Removed the 'collideMode' variable from physicsBoxes; the 'flag' variable now handles this functionality. 

- Removed the 'Interrupt' variable from the Object struct. Interrupts are now handled through the 'Action' variable.

- Through a global pointer in gameObjects.c, component-related functions do not need the an ObjectController to be passed through, making them easier to use.

- Reworked some of the ParentLink options; 'POSITION_LINK' now sets the children to the position of the parent, with xVelocity and yVelocity being used as 
offsets from that position, and 'MOTION_LINK' now copies any movement from parents to its children, but not any absolute positions.

- Gravity is now applied via the physics component (if enabled), which means the 'applyGravity' function no longer needs to be called for an object. 

- Renamed 'ENTITY' solidtype to 'BODY' to be more specific.

- Added the 'config.h' file to contain all globally-defined constants separately from all data structures contained within 'data.h'.

- Renamed 'TextInstances' to 'TextBoxes' to more clearly distinguish it from the new 'Text' data structure.

- Added the 'LEMON_USE_CUSTOM_CALLBACKS' preprocessor constant that when defined allows you to define your own functions for elements such as object initialisation and 
object behaviour. By default, it is not defined and you must add to the pre-existing functions for these behaviours.

- GameEvents are now stored as a ring buffer, with new events overwriting the oldest events when it reaches maximum capacity.

- Removed 'screenWidth' and 'screenHeight' global variables, and now the width/height of the camera's perspective is defined by the 'width' and 'height' variables
located in each camera. This means each camera can use their own screen dimensions, and by default will be stretched to fit the window.

- The PlaySound function and its variations no longer require a seperate argument for the folder name, and it can now be specified alongside the sound name. This 
also means that the foldername is no longer stored with a sound's meta data separately, which saves memory.
e.g: 
old method - PlaySound("CoinCollect", "Objects", OBJECT_SFX, 1.0)    
new method - PlaySound("Objects/CoinCollect", OBJECT_SFX, 1.0)

- The 'IfVariable:' scene command now works on regular commands and as many as you want instead of only accepting integer values that represent a new cutscene to trigger.
old method: IfVariable: 0 = 1 THEN 0 ELSE 1
new method: IfVariable: 0 = 1 THEN { PlaySound: "Sound.wav", 1, 1.0  HideActor: "ExampleActor" [...] } ELSE { PlayCutscene: 1 [...] }

- The PhysicsBox now defines the hitbox using three variables; shape to denote the shape of the hitbox, solid to determine how the hitbox acts, and flag to apply any 
additional special properties.


## Bug fixes/Improvements:

- Multiple layers of parent-children now propagate changes properly using recursion.

- Improved how sprites are found/switched to improve performance and code readability.

- Animations can now load their frames in contiguous chunks for better memory performance, this can disabled by setting 'CONTIGUOUS_ANIMATION_ALLOCATION' to false.

- Animations now base their framerate on real time, instead of waiting for a game tick to advance to the next frame. (Game ticks per second now have no effect on 
animation framerate.)

- Objects can now use the exact same spriteset data as other objects with the 'Copy:' command within animation data files. It acts as a basis, allowing
additional sprites/animations to be added on top of the shared data. There is no limit to how many object types can copy a single set, although an object type can only
copy one set at a time.
This is useful if there are multiple objects that share similiar sprites/animations but would be a waste of memory to create two separate spritesets.

- Various improvements to the developer debug mode for clarity and better debugging tools.

- Functions that interface with the keyboard now correctly identify all buttons, instead of ignoring keys before 'LMN_SPACE'.

- Fixed a series of bugs where the arguments for a cutscene's scene actions were read in the wrong order from files.

- Fixed a bug where exiting fullscreen would result in the wrong screen size.

- Added proper culling to tile-mapped sprites being rendered, improving performance/memory especially on large objects rendered this way.
 
- Mp3 and Ogg audio files can be automatically loaded. When playing audio, the soundProcessor will search for different versions of the sound name until it finds a match
or exhausts all of its options. E.g: First it tries [name].wav, then [name].mp3, then [name].ogg, and finally just [name] on its own. It is no longer necessary to specify 
the file extension when playing a sound.

- Sound data is now loaded on a separate thread to avoid stutters when loading larger sound files. This fixes the issue where loading large sound files would freeze the 
process for a noticable amount of time. 
   -  Asynchronous sound loading can be disabled altogether by setting 'ASYNC_AUDIO_LOADER' to false in config.h.
   -  'ASYNC_AUDIO_SIZE_THRESHOLD' controls the minimum size the audio file must be in bytes for it to be loaded asynchronously. This is to avoid unnecessary overhead when 
      loading very small sound files. 

- Swapped the order of channel and volume in the PlaySound function, to be more consistent with inputs from script files.
  

# UPCOMING FEATURES IN V0.11:

- Basic networking; a certain amount of desired Objects, Texts, TextBoxes, SceneActions and GameEvents will be synced across clients. 
(Possibly in the form of a server-client interface.)

- More animation features; Randomisable sounds, self-triggering animations, etc.

- And more!


# v0.09
05/03/26

*The Component Update*

## New Features:

- Added conditional commands to the level loading routine.

- Added a command to set an object's name in the level data. (Syntax: SETNAME {newNameHere})

- Arguments in files that are enclosed in speech marks (e.g: "data here") will always be interpreted as one argument, even if there are spaces or new lines
between them.

- Added a command to hide an object when it is loaded. (Syntax: [Object info], HIDE)

- Added a command to snap any object's position to the 'Grid'. (Defined with X_TILESCALE and Y_TILESCALE)

- Added the ability to load cutscenes from files, located in the CutsceneData directory.

- Added the component add-on system, where objects can take on additional functionality when it has a component added on.

- Added the TileMap component for constructing more elaborate structures with less objects.

- Split the solid type enum into more clearly defined solidType and SolidFlag, where the type denotes the shape/behaviour and the flag
can control extra features such as disabling interactions with a specific solid type.

- Added the ability to save game data such as display settings and game flags to be loaded at any time via the loadSave/loadSettings functions.

- Sounds can now be positioned relative to the camera with PositionSound() or simply panned left-right with SetLRPan()/ChangeLRPan().

- Mp3 and Ogg sounds can now be played, although the default is still Wav, meaning the extensions must be written along with the sound name in these
cases.

- Added the TILESET background mode that uses a sprite as a tileset to display a background of tiles. These tiles can be programmed with 'TILESET_DATA'
files using an array of numbers alongside some basic commands.

- Added 'Presets' to level data, which allow different level files to run other, embeded level files for repetition or organisation. 
(Syntax: Preset: "NameOfPresetFile")


## Structure Changes:

- The layer variable is now contained within the displayData struct instead of the object struct to clarify its use and improve consistency.

- The engine always preallocates objects, the ability to create and delete object data on the fly is now no longer present, for performance reasons 
and to support the other systems. 

- All object and component data is now stored as 'arenas'.

- Remade the game event system to now be based on a static array for performance.

- The ACTOR state now always disables objects behaviour and movement, to allow them to be used as a puppet. All objects except for the player are also disabled
during the CUTSCENE game state.

- The direction variable from the displaydata was removed, and is now soley based on the PhysicsBox direction variable. 

- The direction variable is now based on Degrees, rather than radians for its ease of understanding and better compatibility with SDL. Any calculations that
expect radians must now convert between them first.

- Objects/PhysicsBoxes/DisplayDatas are now always pre-allocated; it is guaranteed that they are created as one large array.

- Added the File Reader version marker. Files being read by the engine will now be accepted if the current version number is in the header, (as before) or if
the current filereader version is in the header. Current version: 'FRV<1>'

- Switched audio system to use SDL_Mixer, enabling finer control over audio positioning/panning, organisation and audio effects.

- Removed the xPosRight and YPosTop variables from the PhysicsBox, due to lack of usefulness. 


## Bug Fixes/Improvements:

- Slight performance improvements by utilising the objects as an array instead of a linked list.

- Re-implemented the maximum objects rendered limiter for performance.

- Deleted objects no longer need to recursively search for child objects to delete them; deleting objects is now much more performant when there are many objects.

- Attempting to play a new sound when a channel is already full will now overwrite an existing sound instead of preventing the sound from playing.

- Re-organised includes to be easier to use.

- 'putConsoleString' is now formatted like printf, meaning the other variations of the function are no longer necessary.

- Text boxes will now automatically insert new line breaks into your text to make whole words fit the box correctly.



# v0.08
16/01/26

*Hardware rendering and Cutscenes*

## New Features:

- Added full linux support! Lemon now runs natively on windows and linux systems.

- Added a new cutscene manager that allows for events and actions to be "scheduled" for playback using easy to understand functions much like the textbox system.
All text boxes also work with the cutscene manager, and they can be scheduled for playback much like any other action, and can be paired with option prompts to create 
branching scene structures. See "Test_Scene" in cutsceneManger.c for an example of its use.

- Added the ability to alter the camera's zoom via SET_SCREEN_ZOOM and CHANGE_SCREEN_ZOOM LemonGameEvents (does not affect the HUD layer).

- Added the ability to change the main window's size via the LemonGameEvent system.

- Added the ability to toggle fullscreen via the LemonGameEvent system.

- Added "DebugText" which allows for text to be drawn to the screen without using objects, primarily for debug purposes. (DebugString was also renamed to
ConsoleString for clarity.) A pre-implemented use for the DebugText is to display object info on screen in real time. Refer to the 'MasterControls' function 
for a full set of bindings.

- Added the ability to set the window title and icon.

- Added the ability to modify a sound's playback speed. (via Lemon_PlaySoundSpeed)

- Added the ability to hide/show objects via the DisplayData's "hidden" boolean variable.

- Added the ability to create textbox "option prompts" with triggerable functions and configurable options. (See UpdateDoor in gameObjects.c for an example.)

- Added the ability to modify the size of displayed sprites using the 'size' variable within the displaydata struct and a few convinience functions. Works with
SINGLE and SCALE render modes; for SINGLE, it will act as a scale based on the size of the original image, for SCALE it is simply an additional scale factor which
can size the sprite independent of the physicsRect attached; although it can only increase the size on both axis' equally, instead of on either axis independently.

- Text boxes and option prompts can now be used with the mouse.

- Added the ability to show specific object details in debug mode by hovering over them with your mouse.


## Structure Changes:

- Rendering is now handled via the SDL texture renderer, meaning rendering is now hardware accelerated and there is improved scaling functionality.

- Added the LemonGameEventData structure, a union which will contain information required for any game event being triggered, e.g: width/height 
dimensions to change the screen size to.

- Changed the way input is received/acknowledged by the engine; input values above 0 indicate the button is being held down, and for one-time inputs
"AcknowledgeHeldButtons" can be used to set all inputs being held to a value other than 1, which can be used to differentiate between new inputs. All held buttons
automatically get set to 2 or above when the first game tick ends after they are pressed.

- Objects that attempt to switch to a sprite that it cannot find will no longer still be visible with an incorrect sprite, and instead will render using
the default texture contained within the EngineSettings (EngineData) struct.

- Redid how the background is rendered (Due to new SDL rendering method); Background struct now has a renderMode value that is used to determine rendering mode.
Added new rendermodes specifically for backgrounds. Any type that is not a Background render mode used on the background struct is treated as DEFAULT_TO_SPRITE 
or DO_NOT_RENDER. 

- SINGLE and SCALE modes no longer tile at all, even when manipulated with the pixel offsets. Pixel offsets on TILE mode cannot allow the tiled image to itself tile.
(Any offset that exceeds the bounds of the sprite will no longer tile, but instead be clamped to the edges.) However, when rendering in TILE mode the scale of the 
tiling effect can be modified via "size" in the displayData.

- Removed the BG_ROW_PARRALAX rendermode (mainly because of difficulty to implement it with the SDL renderer, but also because of its niche use case).

- Changed all object position and velocity variables to use floats instead of doubles (for efficiency reasons) and the Camera's position values to floats instead of 
integers (for compatibility). Direction values will remain as doubles for precision, but with most variables set as floats this should improve interoperability and 
ease of use.

- The Windows-only version is no longer supported; the engine is written exclusively with SDL, to be compatible with both Windows and Linux.



## Bug fixes/Improvements:

- The ObjectController's (ObjectList) object count is now decremented when objects are deleted. (This variable is now always up-to-date.)

- Any detected incorrect/corrupt animation files are now properly aborted from loading data.

- Textbox presets have new names for their enums to make it clearer what each does.

- All files read for data are now more consistent; leveldata files uses new lines to indicate new entries but is still backwards-compatible with the 
four slashes method, animation files can now use '>' for comments and ENDFILE to denote when the file should stop being read. 

- The camera and objects in the game scene are no longer restricted to positive x, y values. (You can place objects at negative values.)

- In the event of a fatal error, the process will now create a dialog box to explain the error before the program ends.

- Fixed a bug with deleting objects where parent-child links that were in backwards order within the object list caused a crash.

- Scaled rendermodes now no longer crash the game when there is a pixel[x/y] offset, and now renders correctly.

- Animations with only one frame and set to playback indefinitely will automatically halt until a new animation is played for optimisation.

- Renamed/retooled some functions to make them easier to understand or more consistent with other functions in the codebase.




# v0.07
21/09/25

*64-bit Upgrade*

## New Features:

- The Lemon Engine is now 64 bit! Along with some internal changes, this has increased perfomance slightly across the board.

- Added full sprite rotation for non-tiled rendermodes, via the direction variable in the displayData struct.

- Added the ability to define custom code execution on a per-frame basis instead of per-Tick - represented as a linked list of FrameUpdateFunction structs.
Object types can create multiple instances, and all instances associated with a specific object will be deleted when that object is deleted.

- Added full Mouse Input: x, y co-ords, Left mouse button, Right mouse button, Middle mouse button, etc.

- Added convenience functions for adding different types of strings to the debug string.

- Animation frames can now store a rotation offset in degrees that is applied dynamically.

- Added a built-in "invincibility frames" function that can be used on any object.


## Structure Changes:

- Objects on the HUD layer now render relative to the CENTER of the screen, (0, 0) is now the center instead of the bottom left corner. 
For example, x: -500 y: 20 would be on the left edge near the middle of the screen (on 1280 x 720).

- The screenBuffer, keyboard and MouseInput are now all global variables/structs accessible from wherever in the project.

- As a consequence of the new per-frame custom behaviour functions, all engine updates are now split between two functions: GameTick for events that require to be timed
or synced to real-time such as movement, animations, cutscenes, etc. and GameFrame for events that should happen on each available frame. 

- Removed FrameThrottle functionality.

- Rendering frequency can now be controlled independently of the GameTick frequency via the RendersPerSecond/RenderDelta variables and the RENDERS_PER_SECOND macro.

- All object velocity movement is now run via the moveObject function, to simplify the functionality.

- All objects are now explicitly bound to the "WorldBoundX/Y" co-ords that are held in the EngineSettings struct. This means there is a modifiable, but finite and 
defined boundary for the game scene.

- Sound instances are now created via the createEmptySoundInstance function. 

- Added the "GroundBox" pointer to the PhysicsRect which is used to keep track of the ground that the object is on when gravity is applied.

- Text box portraits can now be moved relative to the box and creating a text instance is much more streamlined through a total of 3 functions. (Instead of 7.)

- Rewrote the particle system to utilise the new animation system to make it easier to use and create new particles.


## Bug fixes/Improvements:

- Fixed the blendPixel's formula for blending the additional transparencyEffect - it is now correctly rendered in the SDL renderer.

- Restructured some systems to not rely on as many pre-processor defined constants, to allow for dynamic setting adjustment. (Pre-processor constants are now treated as
default settings.) Such data includes Max sounds per channel, max rendered objects/particles/UIElements, ticks per second, renders per second, etc.

- The data inside the World struct pertaining to backgrounds is now part of a self-contained struct that now has more clearly labelled variables.

- GameRunning is no longer a global variable - shutting down the game should be done via the GameState variable in the World struct. (GameWorld->GameState = CLOSE_GAME)

- The functions responsible for magnetising objects to objects in motion have been replaced with an automatic updatePhysicsState function. This functionality can be
enabled by simply calling the ApplyGravity function within the ObjectBehaviour function. Any future physics functionality should be added via the updatePhysicsState 
function.

- Rendering objects with sizes less than 1 (on either the PhysicsRect's x/y axis or Sprite's width/height axis) no longer causes unintended effects.

- Errors encountered when loading a level will now point out the line where the error occured on, if applicable.

- Object load commands can now be strung together without length limitation in the same way other arguments can be added (seperating different commands with a space or a comma).

- The inAir variable of the physicsRects are now updated via the applyGravity function and also after the object moves via the
moveObject function. (This means it is now up-to-date at essentially all times.)

- Animation file loading can now continue reading past a malformed entry/incorrect data instead of giving up as soon as it encounters an error.

- The "getNextArg" function used to read data from files can no longer index out of bounds, assuming provided capacity value is correctly set to the capacity of the array
passed in or less.

- Fixed the "iterateSound" function to no longer create ambiguity between a 32 bit int and a 64 bit pointer.

- Code reorganisation has made the "prevXPos" and "prevYPos" variables within the PhysicsRect structs more reliable as they now always track the Boxes' position exactly one #
game tick ago.

- The Parent link "POSITION_LINK" no longer relies on two volitile variables to control a child object's position relative to the parent; instead the difference between the
previous position and current position is used.

- Textboxes have been overhauled internally; this results in mostly unchanged functionality but easier-to-read code.

- The debug hitbox view has been changed to show outlines to be more visually clear.



## PLANNED UPCOMING FEATURES IN V0.08:

- Better application management; Dynamic Window resizing, window title/icon editing, improved SDL compatibility, etc.

- New pre-defined objects

- Dialog box option prompts

- A better cutscene manager that can work in tandem with the new dialog option prompts

- Optimisations to various systems




# v0.06:
15/07/25

*Animations and transparency*

## Internal Structure changes:

   - Separated the objectState enum into two enums: objectState and currentAction. ObjectState can be used to control what the object should do at 
    the engine level, handling deletion, special cross-object interactions such as being carried, and whether the object is an actor in a cutscene.
    The currentAction enum can be used to control the object's current action being performed at a higher level such as 'Attacking', 'Defeated' or
    'Chasing' for enemies. The two enums can be added to in order to facilitate any objects' function, although many low level functions rely on 
    the objectState enum containing the TO_BE_DELETED, PAUSE_BEHAVIOUR and ACTOR states.

   - Moved the sprite[X/Y]Offset(s) from the physicsRect to the displaydata struct.

   - CurrentAnimation and animationTick variables have been moved from the Object struct into the DisplayData struct.

   - Restructured player handling so that the player is represented by both the playerdata and a player object - playerdata now contains pointers
   to parts of this player object.

   - Fleshed out collision handling functions to automatically account for whether the object is a IMPACT type collide or an PUSH type via the 
   evaluateCollideType function. (i.e: does the object stop when hitting a wall or push the wall out of its way, respectively.)

   - Restructured the level loading routine, and now the object that represents the player must be manually created from the leveldata file, 
   although different objects can be specified and error-handling has improved.

   - Changed the method for deciding whether to render sprites relative to the camera from checking if the objectID is UI_ELEMENT to checking
   if the object is located on the HUD layer. Now any object can be rendered as part of the UI and vice-versa.



## New additions:

    - Added an animation system via the DisplayData that handles animation creation and playback with modifiable framerate and loop amount.

    - Added MoveForward and the "forwardVelocity" double variable to the physicsRect.

    - Added a text display system that allows you to queue multiple dialogues and specify position on screen, voice, font, and more.

    - Added the "IMPACT" collision type and the "PUSH" collision type, which can recursively push other objects when it is pushed.

    - Added a caching system to the ObjectControllers so that unused objects in a scene can be put away to avoid unnecessary processing. This can be
    done by using a "CACHE-TRIGGER" level flag or directly via the cacheObjects function; an objectBox will be needed to represented the area in which
    objects will remain in the scene, while the rest are 'cached' away.

    - Sprite loading and animation loading can now be 'hot-loaded' into the engine via "ANIMATION" files located in the Animations folder in
    LemonData. This method is optional, and objects can choose between loading via files or being hard-coded or both. (The game does not need to be
    recompiled in order to reorganise/modify sprites and animations if you want.)

    - Added the pixel[X/Y]Offset(s) to the displayData struct so that sprites can be drawn from any location of its image.

    - Added the "cutsceneManager" file to handle cutscene initialisation and playback.

    - Added the "StartGame" function to initialise the game on start-up.

    - Added MoveForward function which takes a physicsRect and automatically handles moving the box according to its "forwardVelocity" and direction, 
       as well as collision handling. X and Y velocities and its respective functions can now be used exclusively for absolute X/Y movements. e.g: 
       an entity with gravity (in any direction) can use MoveForward to handle moving along its actual direction, while Resolve[Y/X]Collision handles
       its gravity interactions.

    - Added the PLAYER_OBJECT object.

    - Added the Font, TextBox, TextPreset, VoiceMode and CollideType enums.

    - Added the "friction" double variable which controls how fast forward velocity decays.

    - Added the "SWITCHING_LEVEL" GameState to the LemonGameState enum to denote when the engine should switch the level so that objects can 'request'
    a level change whenever they want without having to worry about crashing due to the contents of the objectlist changing in the middle of the program
    iterating through it for object behaviour, etc. This works by setting the desired new level to the level variable in the GameWorld struct and by
    setting the GameState variable to "SWITCHING_LEVEL".

    - Added the "HandleGameWorldEvents" function to handle level-switching, game pausing or other triggerable events for a provided GameWorld struct,
    located in the GameTick function.

    - Added the "SET_CAMMODE" level flag so that a level can start with a specific camera mode. (Following player, free roam, etc.)

    - Added the "transparency" variable to the displayData struct. Any objects rendered in xxx_Full_Alpha mode can now have
    an additional transparency effect applied in real-time.

    - Added the "ParentLink" variable to control how child objects react to parent objects. (Position link, Sprite link,
    Velocity link, etc.) This can be added to an object by bitwise ORing each desired trait together as defined in the enum.
    Any part can be turned on or off.

    - Added "invincibilityFrames" to the displayData struct to accomodate the new damaged object action; objects in this state
    will count down the invincibilityFrames variables until 0 and will revert to IDLE when reached. It will also be
    accompanied by a flashing animation independent of the animation system.

    - Added "ApplyGravity" and "SetGravity" functions to handle applying gravity to objects and modifying the gravity value(s)
    respectively. SetGravity allows for a force and direction to be supplied, generating a vector via the GlobalGravityX and
    GlobalGravityY variables in the World structure.


## Bug fixes/Performance improvements:

    - Objects are first evaluated using the checkBoxOverlapsBox function when checking for collision to save cpu time on unneccesary sine/cosine
    calculations where it is not neccessary. (This has noticably improved performance, especially when more than ~2000 objects are present.)

    - Optimised the Full-Alpha blending equation to improve xxx_Full_Alpha rendering performance. (~100 - ~300 fps)




# v0.05:
10/06/25

*UI and LevelFlags*

## Internal Structure changes:

    - Added UIObjects and eventManager files. UIObjects handles all UI_Elements while eventManager controls in-game events such as levelflags, 
    game pausing, and other triggerable events.

    - The main game loop no longer throttles the framerate (by default) and instead uses a GameTick system where all update functions are run 
    at most 60 times per second. Any time-reliant scripts can now assume a framerate of 60, or whatever is defined in TICKS_PER_SECOND and 
    TICK_DELTA.

    - PhysicsRect now holds xFlip and yFlip to control hitbox orientation. These are now used to decide which way to render the displayed sprite. 
    Also moved PhysicsXVelocity and PhysicsYVelocity to PhysicsRect for compatibility.

    - PhysicsRect now holds SpriteXOffset and SpriteYOffset, which can be used to move the location of the rendered sprite relative to the 
    PhysicsRect hitbox.

    - Refactored the Collision functions to now be usable by any object with a PhysicsRect. There are now two sets of collision functions: 
    Resolve[X/Y]Collision and Resolve[X/Y]CollisionByPush. The former is used when the moving object in question should conform to the world 
    around it, and the latter should be used to push collided objects out of its way. Both of these functions take in the previous position as 
    an arguement as they expect the moving object in question to have already moved for that frame.
    NOTE: Currently the Resolve[X/Y]Collision function handles all collision neccessary, but Resolve[X/Y]CollisionByPush can only handle collision 
    with two specific objects at a time, for example for handling an object pushing the player. For full world interaction, a loop must be manually 
    created similar to that in Resolve[X/Y]Collision. This may change in the future.

    - Objects now contain a ParentObject pointer which is initialised as NULL. When an object is marked as deleted, all objects that has it as 
    its parent will also be deleted recursively, meaning it will propogate down. 

    - Added the DisplayData struct to standardise how sprites are loaded/rendered across objects and players, etc. - DisplayData holds the 
    spriteBuffer, the spriteSet pointer and more.

    - All objects (objects, player, gameWorld backgrounds) that switch sprites has been updated so that the spriteSet pointer itself is also 
    moved to the appropriate spriteset for faster contiguous sprite loading.

    - Changed the behaviour of LemonGameState - CUTSCENE state will now only disable objects that do NOT have the "ACTOR" state. This 
    means any object can be brought into a cutscene to be animated. CLOSE_GAME state indicates the game instance is being closed, and when set the 
    engine will end execution.

    - Expanded the functionality of the camera; added MENU_CAMERA and FREE_ROAM_RESTRICTED camera modes. Removed FREEZE_POSITION (functionality 
    for freezing camera is available from FREE_ROAM or FREE_ROAM_RESTRICTED).

    - Merged FLAT_SLOPE_LR and FLAT_SLOPE_RL into a single FLAT_SLOPE solid type, with the xFlip denoting the rotation of the hitboxes' shape as 
    well.




## New additions:

    - As part of the HUD/Menu system added, a new object type called "UI_ELEMENT" has been added that is immune to the gameWorld being paused, is 
    rendered relative to the camera's center as opposed to the gameWorld, and uses arg1 to denote its subtype i.e: option buttons, animatable 
    graphics, and other prompts.

    - Implemented an object-based UI system for HUDs, menus and prompts.

    - Added Pause menu using implemented UI.

    - Implemented Level Flag triggers such as Set Background Trigger and Set Camera Bounds Trigger. They are spawnable from leveldata files.

    - Implemented a load command which allows for objects to be loaded with additional parameters from the leveldata. Commands added include "UNSOLID"; 
    sets the solid type of the object to unsolid, "TOBACKGROUND"; sets the object layer to the background, etc.

    - Implemented the ability to add comments to leveldata files, for internal management or debugging purposes.




## Bug fixes/Performance improvements:

    - Lowered Dependency count for new solid types from 10-12 to 5-6. (Dependency count in this case refers to how many functions must be updated 
    to allow for full functionality.) 

    - Fixed collisions with moving slope solids to behave as expected.

    - Fixed Jump-Through solid type to function with new collision system. (Removed use of previous y step for colliding object)

    - Fixed sounds reseting their volume to full when looping in the loop channel. 
    (As a side effect of the method of this fix, volume can now be dynamically updated on a per sound instance basis, however it will not take 
    into effect until looping or manually mixed via SDL_MixAudio.)

    - As a side effect of the new DisplayData, objects can now skip the spriteSet query step of the switch sprite function, meaning less overhead 
    when switching the sprite in the spriteBuffer.

    - Replaced all sprite-loading and handling variables/functions to now use the new DisplayData struct.

    - Refactored the sprite loading code to be more in-line with more up-to-date coding practices and to make it easier to understand.

    - Added loadSprite/loadSpriteIntoSpriteSet function which is compatible with all objects and lets you define the folder it pulls the sprite from.


