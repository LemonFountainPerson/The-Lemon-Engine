# The LemonEngine
**Liam Fuentes Pessoa**
_________________________________________________


Current Version: 0.11

This engine uses the C standard library and SDL3, and is compiled using GCC (Although any good C compiler should work).
Everything is subject to change.

## Sections:

[Objects](Doc_Objects.md)

[Animations](Doc_Animations.md)

[Developer Console](Doc_DeveloperConsole.md)

[LemonScript](Doc_LemonScript.md)

[Functions Quick Reference](#functions-by-category)

[Data Structures](#data-structures)


# Functions by Category


## Core Functions

- [StartUpLemonEngine()](Func_StartUpLemonEngine.md)

- [StartGame()](Func_StartGame.md)

- [InitialiseWorld()](Func_InitialiseWorld.md)

- [DestroyWorld()](Func_DestroyWorld.md)

- [Tick()](Func_Tick.md)

- [TickNumber()](Func_TickNumber.md)

- [GameTick()](Func_GameTick.md)

- [GameFrame()](Func_GameFrame.md)

- [SwitchLevel()](Func_SwitchLevel.md)

## Input

- [ButtonPressed()](Func_ButtonPressed.md)

- [ButtonHeld()](Func_ButtonHeld.md)

## Cutscenes

- [PlayCutscene()](Func_PlayCutscene.md)

- [EndCutscene()](Func_EndCutscene.md)

## Animations

- [PlayAnimation()](Func_PlayAnimation.md)

- [PlayAnimationByIndex()](Func_PlayAnimationByIndex.md)

- [PlayNewAnimation()](Func_PlayNewAnimation.md)

## Sound

- [PlaySound()](Func_PlaySound.md)

- [SetLRPan()](Func_SetLRPan.md)

## Rendering

- [Render()](Func_Render.md)

- [RenderEngine()](Func_RenderEngine.md)

- [CameraControl()](Func_CameraControl.md)

## Developer Console

- [NewConsoleVariable()](Func_NewConsoleVariable.md)

- [SetConsoleVariable()](Func_SetConsoleVariable.md)

- [GetConsoleVariable()](Func_GetConsoleVariable.md)

## Networking

- [ConnectToServer()](Func_ConnectToServer.md)

- [JoinedServer()](Func_JoinedServer.md)

- [OpenServer()](Func_OpenServer.md)

- [OpenedServer()](Func_OpenedServer.md)

- [GetUsername()](Func_GetUsername.md)

- [GetMyUsername()](Func_GetMyUsername.md)

- [SetUsername()](Func_SetUsername.md)

- [SetMyUsername()](Func_SetMyUsername.md)


# Data Structures

- [World](Data_World.md)

- [PlayerData](Data_PlayerData.md)

- [Camera](Data_Camera.md)

- [Object](Data_Object.md)

- [PhysicsBox](Data_PhysicsBox.md)

- [DisplayData](Data_DisplayData.md)

- [SpriteSet](Data_SpriteSet.md)

- [Animation](Data_Animation.md)

- [Sprite](Data_Sprite.md)

- [SceneAction](Data_SceneAction.md)

- [Text](Data_Text.md)

- [TextBox](Data_TextBox.md)

- [TextSystem](Data_TextSystem.md)

- [SoundInstance](Data_SoundInstance.md)

- [LemonFile](Data_LemonFile.md)

- [ConsoleCommand](Data_ConsoleCommand.md)

- [ConsoleVariable](Data_ConsoleVariable.md)

- [ClientSlot](Data_ClientSlot.md)

- [NetworkPacket](Data_NetworkPacket.md)


# Enums

- [ButtonState](Enum_ButtonState.md)

- [CameraState](Enum_CameraState.md)

- [ChannelName](Enum_ChannelName.md)

- [ConsoleFlag](Enum_ConsoleFlag.md)

- [ConsoleVariableType](Enum_ConoleVariableType.md)

- [FuncResult](Enum_FuncResult.md)

- [GameEventID](Enum_GameEventID.md)

- [Layer](Enum_Layer.md)

- [LemonKey](Enum_LemonKey.md)

- [ObjectType](Enum_ObjectType.md)

- [ParentType](Enum_ParentType.md)

- [RenderMode](Enum_RenderMode.md)

- [RotationMode](Enum_RotationMode.md)

- [SceneActionID](Enum_SceneActionID.md)

- [SolidType](Enum_SolidType.md)

- [SoundState](Enum_SoundState.md)

- [PacketType](Enum_PacketType.md)

