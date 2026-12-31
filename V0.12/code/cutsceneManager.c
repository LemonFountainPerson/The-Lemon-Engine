#include "LemonEngine.h"


void prepareCutsceneEnvironment(World *GameWorld)
{
	// I have to do this terribleness because deleting the text associated with a scene action when the
	// scene action is deleted was too much of a hassle and could cause bad pointer behaviour;
	// was easier to just clear the whole queue 
	// Ideally this shouldn't matter, but if for some reason theres a text box you want to persist across a cutscene 
	// you cannot because it gets deleted here
	deleteAllSceneActions(&GameWorld->SceneManager);

	GameWorld->GameState = CUTSCENE;

	// by default, player is disabled during cutscenes
	Object *PlayerObject = GetObject(GameWorld->Player.PlayerRef);
	if (PlayerObject != NULL)
	{
		PlayerObject->reserved &= ~RFLAG_CUTSCENE_IMMUNITY;
	}

	return;
}

int initialiseCutscene(const char name[], World *GameWorld)
{
	if (GameWorld == NULL || name == NULL)
	{
		return MISSING_DATA;
	}

	if (!(GameWorld->GameState == GAMEPLAY || GameWorld->GameState == CUTSCENE))
	{
		return INVALID_DATA;
	}

	// Set-up cutscene
	if (StringEquals(name, "TEST_SCENE"))
	{
		prepareCutsceneEnvironment(GameWorld);
	
		GameWorld->MainCamera.CameraMode = FREE_ROAM_RESTRICTED;

		SayText("A test cutscene, huh?", NO_PORTRAIT, BASIC_TEXT, GameWorld);
	
		TextBox *text = SayTextOption("Play new cutscene?", NO_PORTRAIT, BASIC_TEXT, GameWorld); 
		AddTextOption(text,	"Test scene", PlayCutscene("TEST_SCENE", GameWorld), GameWorld);
		AddTextOption(text,	"Test scene 2", PlayCutscene("TEST_SCENE_2", GameWorld), GameWorld);
		AddTextOption(text,	"No", NO_ACTION, GameWorld);
	}
	else if (StringEquals(name, "TEST_SCENE_2"))
	{
		prepareCutsceneEnvironment(GameWorld);

		SayText("A small tomato is really just a cherry.", NO_PORTRAIT, BASIC_TEXT, GameWorld);
	}
	else
	{
		if (LoadCutsceneFromFile(name, GameWorld) != LEMON_SUCCESS)
		{
			return LEMON_ERROR;
		}
	}

	putConsoleTS("Starting Cutscene... Name: %s", name);

	CopyString(GameWorld->SceneManager.CurrentCutscene, name, CUTSCENE_NAME_MAX);

	UpdateCutscene(GameWorld);

	return LEMON_SUCCESS;
}


int LoadCutsceneFromFile(const char sceneName[], World *GameWorld)
{
	if (!(GameWorld->GameState == GAMEPLAY || GameWorld->GameState == CUTSCENE))
	{
		return INVALID_DATA;
	}

	LemonFile file;
	bool success = openFile(sceneName, CUTSCENE_FILE, &file);

	if (!success)
	{
		return LEMON_ERROR;
	}

	char readString[MAX_LEN] = {0};

	prepareCutsceneEnvironment(GameWorld);

	while (!EndOfFile(&file))
	{
		getNextArg(&file, readString, MAX_LEN);
		
		loadSceneAction(readString, GameWorld, &file);
	}

	closeFile(&file);

	return LEMON_SUCCESS;
}


int UpdateCutscene(World *GameWorld)
{
	if (GameWorld == NULL)
	{
		return MISSING_DATA;
	}

	CutsceneManager *manager = &GameWorld->SceneManager;

	if ((manager->ActionQueue == NULL && manager->CurrentCutscene[0] == '\0') || GameWorld->GamePaused == 1)
	{
		return EXECUTION_UNNECESSARY;
	}

	// Play cutscene
	updateSceneActions(GameWorld);

	if (manager->nextAction == NULL)
	{
		EndCutscene(GameWorld);
	}
	

	return LEMON_SUCCESS;
}


int updateSceneActions(World *GameWorld)
{
	CutsceneManager *manager = &GameWorld->SceneManager;

	int i = EngineSettings.MaxSceneActions;
	FuncResult response = LEMON_SUCCESS;

	while (manager->nextAction != NULL && i > 0)
	{
		i--;
		response = RunSceneAction(GameWorld);

		if (response == ACTION_DISABLED)
		{
			return LEMON_SUCCESS;
		}
	}

	return LEMON_SUCCESS;
}

int SkipSceneActions(int skipCount, CutsceneManager *manager)
{
	int skip = 0;
	SceneAction *current = manager->nextAction;

	while (skip < skipCount && current != NULL)
	{
		if (current->ActionID == SCENE_SAY_TEXT)
		{
			deleteTextBox(&current->ActionData.sceneText, manager);
		}

		current = current->nextAction;
		skip++;
	}

	manager->nextAction = current;

	return LEMON_SUCCESS;
}




FuncResult RunSceneAction(World *GameWorld)
{
	if (GameWorld == NULL || GameWorld->SceneManager.nextAction == NULL)
	{
		return MISSING_DATA;
	}

	CutsceneManager *manager = &GameWorld->SceneManager;
	SceneAction *action = manager->nextAction;

	SceneActionArguments *data = &action->ActionData;

	switch (action->ActionID)
	{
	case SCENE_IF_STATEMENT:
		{
			IfStatementData *statement = &data->sceneIfStatement;
			//bool condition = ConditionIsTrue(&statement->condition, GameWorld);

			LemonFile fakeFile = {.type = FAKE_FILE, .index = 0, .size = statement->condition.length, .loaded = statement->condition.stringEncoding};
			bool condition = EvaluateConditionFromFile(GameWorld, &fakeFile);	

			if (!condition)
			{
				return SkipSceneActions(statement->branchDistanceIfFalse, manager);
			}
		} break;

	case SCENE_SKIP_INSTRUCTIONS:
		{
			return SkipSceneActions(data->instructionsToSkip, manager);
		} break;

	case SCENE_REPEAT:
		{
			LoopData *loop = &action->ActionData.loop; 

			loop->currentLoop++;
			if (loop->currentLoop < loop->repeatTimes)
			{
				int instructions = loop->instructionCount;
				while (instructions > 0 && manager->nextAction->prevAction != NULL)
				{
					instructions--;
					manager->nextAction = manager->nextAction->prevAction;
				}

				return ACTION_DISABLED;
			}	
			else
			{
				// reset this loop in case its revisited later
				loop->currentLoop = 0;
			}
		} break;

	case SCENE_REPEAT_WHILE:
	case SCENE_REPEAT_UNTIL:
		{
			ConditionalLoopData *loop = &action->ActionData.loopUntil; 
			//bool condition = ConditionIsTrue(&loop->condition, GameWorld);

			LemonFile fakeFile = {.type = FAKE_FILE, .index = 0, .size = loop->condition.length, .loaded = loop->condition.stringEncoding};
			bool condition = EvaluateConditionFromFile(GameWorld, &fakeFile);	

			if (action->ActionID == SCENE_REPEAT_UNTIL)
			{
				condition = !condition;
			}

			if (condition)
			{
				int instructions = loop->instructionCount;
				while (instructions > 0 && manager->nextAction->prevAction != NULL)
				{
					instructions--;
					manager->nextAction = manager->nextAction->prevAction;
				}

				return ACTION_DISABLED;
			}	
		} break;

	case SCENE_WAIT:
		action->ActionData.WaitTicks[1]--;
		if (action->ActionData.WaitTicks[1] < 1)
		{
			action->ActionData.WaitTicks[1] = action->ActionData.WaitTicks[0];
		}
		else
		{
			return ACTION_DISABLED;
		}
		break;

	case SCENE_END:
		manager->nextAction = NULL;
		break;

	case SCENE_SWITCH_CUTSCENE:
		{
			PlayCutscene(data->SceneName, GameWorld);
			return ACTION_DISABLED;
		} break;

	case SCENE_TRIGGER_GAME_EVENT:
		{
			triggerGameEvent(&action->ActionData.TriggerEvent, GameWorld);
		} break;

	case SCENE_SAY_TEXT:
		{
			TextBox *box = &action->ActionData.sceneText;
			if (box->currentIndex < 0)
			{
				TextInteraction(box, GameWorld);
			}
			else
			{
				displayText(box, GameWorld);
			}

			if (!ObjectDeleted(box->Box))
			{
				return ACTION_DISABLED;
			}
		} break;

	case SCENE_DISABLE_PLAYER:
		{
			Object *PlayerObject = GetObject(GameWorld->Player.PlayerRef);
			if (PlayerObject != NULL)
			{
				PlayerObject->reserved &= ~RFLAG_CUTSCENE_IMMUNITY;
			}
		} break;

	case SCENE_ENABLE_PLAYER:
		{
			Object *PlayerObject = GetObject(GameWorld->Player.PlayerRef);
			if (PlayerObject != NULL)
			{
				PlayerObject->reserved |= RFLAG_CUTSCENE_IMMUNITY;
			}
		} break;

	case SCENE_CHANGE_FLAG_BY:
		{
			GameFlags[data->variableArgs[0]].value += data->variableArgs[1];
		} break;

	case SCENE_SET_FLAG_TO:
		{
			GameFlags[data->variableArgs[0]].value = data->variableArgs[1];
		} break;

	case SCENE_CHANGE_FLAG_BY_FLAG:
		{
			GameFlags[data->variableArgs[0]].value += GameFlags[data->variableArgs[1]].value;
		} break;

	case SCENE_SET_FLAG_TO_FLAG:
		{
			GameFlags[data->variableArgs[0]].value = GameFlags[data->variableArgs[1]].value;
		} break;

	case SCENE_ANIMATE_ACTOR:
		{
			Object *actor = FindObjectWithCache(&data->animate.actor, GameWorld);
			if (actor == NULL)
			{
				break;
			}

			DisplayData *actorDisplay = getDisplay(actor);
			char *animName = data->animate.animationName;
			int loopCount = data->animate.loopCount;

			PlayAnimation(animName, actorDisplay);
			SetAnimationLoopCount(loopCount, actorDisplay);
		} break;

	case SCENE_ANIMATE_ACTOR_WAIT:
		{
			Object *actor = FindObjectWithCache(&data->animate.actor, GameWorld);
			if (actor == NULL)
			{
				break;
			}

			DisplayData *actorDisplay = getDisplay(actor);
			char *animName = data->animate.animationName;
			int loopCount = data->animate.loopCount;

			if (data->animate.animationTriggered == 0)
			{
				PlayAnimation(animName, actorDisplay);
				SetAnimationLoopCount(loopCount, actorDisplay);
				data->animate.animationTriggered = 1;
			}

			if (actor->State == ACTOR_STATE && actorDisplay->currentAnimation != 0)
			{
				return ACTION_DISABLED;
			}
			else
			{
				data->animate.animationTriggered = 0;
			}
		} break;

	case SCENE_SET_ACTOR_SPRITE:
		{
			Object *actor = FindObjectWithCache(&data->sprite.actor, GameWorld);
			if (actor == NULL)
			{
				break;
			}


			DisplayData *actorDisplay = getDisplay(actor);

			actorDisplay->currentAnimation = 0;
			SwitchSpriteByName(data->sprite.spriteName, USE_CURRENT_SPRITESET, actorDisplay);
		} break;

	case SCENE_SET_ACTOR_POS:
		{
			Object *actor = FindObjectWithCache(&data->movement.actor, GameWorld);
			if (actor == NULL)
			{
				break;
			}

			GoTo(actor, data->movement.x, data->movement.y);
		} break;

	case SCENE_SET_ACTOR_SIZE:
		{
			Object *actor = FindObjectWithCache(&data->movement.actor, GameWorld);
			if (actor == NULL)
			{
				break;
			}

			SetSize(actor, data->movement.x, data->movement.y);
		} break;

	case SCENE_MOVE_ACTOR:
	case SCENE_MOVE_ACTOR_X:
	case SCENE_MOVE_ACTOR_Y:
		{
			Object *actor = FindObjectWithCache(&data->movement.actor, GameWorld);
			if (actor == NULL)
			{
				break;
			}

			PhysicsBox *actorBox = getBox(actor);

			actorBox->xPos += data->movement.x;
			actorBox->yPos += data->movement.y;
		} break;

	case SCENE_SET_ACTOR_DIRECTION:
		{
			Object *actor = FindObjectWithCache(&data->rotate.actor, GameWorld);
			if (actor == NULL)
			{
				break;
			}

			double direction = data->rotate.direction;

			SetObjectDirection(actor, direction);
		} break;

	case SCENE_ROTATE_ACTOR:
		{
			Object *actor = FindObjectWithCache(&data->rotate.actor, GameWorld);
			if (actor == NULL)
			{
				break;
			}

			double direction = data->rotate.direction;

			RotateObject(actor, direction);
		} break;

	case SCENE_HIDE_ACTOR:
		{
			hideObject(FindObjectWithCache(&data->actor, GameWorld));
		} break;

	case SCENE_SHOW_ACTOR:
		{
			showObject(FindObjectWithCache(&data->actor, GameWorld));
		} break;

	case SCENE_SET_ACTOR_LAYER:
		{
			setDisplayLayer(FindObjectWithCache(&data->layer.actor, GameWorld), data->layer.layer);
		} break;

	case SCENE_CREATE_ACTOR:
		{
			ActorCreation *newActor = &action->ActionData.newActor;
			Object *actor = AddNamedObject(GameWorld, newActor->name, newActor->objectID, newActor->xPos, newActor->yPos);				

			if (actor == NULL)
			{
				break;
			}

			actor->State = ACTOR_STATE;
		} break;

	case SCENE_RELEASE_ACTOR:
		{
			Object *actor = FindObjectWithCache(&data->actor, GameWorld);
			if (actor != NULL && actor->State == ACTOR_STATE)
			{
				actor->State = DEFAULT_STATE;
			}
		} break;

	case SCENE_PLACE_INVISIBLE_WALL:
		{
			Object *wall = AddObject(GameWorld, SOLID_BLOCK, data->box.x, data->box.y, 0, 0, -1);

			if (wall != NULL)
			{
				SetSize(wall, data->box.w, data->box.h);
				SetObjectName(wall,	"InvisibleWall");
				wall->State = ACTOR_STATE;
			}
		} break;

	case SCENE_PLAY_SOUND:
		{
			PlaySound(data->soundData.soundName, data->soundData.volume, data->soundData.channel);
		} break;

	case SCENE_SET_CAMERA_POS:
			GameWorld->MainCamera.CameraX = data->movement.x;
			GameWorld->MainCamera.CameraY = data->movement.y;
			break;

	case SCENE_MOVE_CAMERA_TO_OBJECT:
		{
			Object *actor = FindObjectWithCache(&data->movement.actor, GameWorld);
			if (actor == NULL)
			{
				break;
			}

			PhysicsBox *objBox = getBox(actor);
			float xDest = objBox->xPos + (objBox->xSize / 2);
			float yDest = objBox->yPos + (objBox->ySize / 2);
			float speedCoefficient = data->movement.speed;

			float xDifference = xDest - GameWorld->MainCamera.CameraX;
			float yDifference = yDest - GameWorld->MainCamera.CameraY;

			if (fabs(xDifference) < 0.001 || speedCoefficient < 0.001)
			{
				GameWorld->MainCamera.CameraX = xDest;
			}
			else
			{
				GameWorld->MainCamera.CameraX += xDifference / speedCoefficient;
			}

			if (fabs(yDifference) < 0.001 || speedCoefficient < 0.001)
			{
				GameWorld->MainCamera.CameraY = yDest;
			}
			else
			{
				GameWorld->MainCamera.CameraY += yDifference / speedCoefficient;
			}
		} break;

	case SCENE_MOVE_CAMERA:
			GameWorld->MainCamera.CameraX += data->movement.x;
			GameWorld->MainCamera.CameraY += data->movement.y;
			break;

	case SCENE_MOVE_CAMERA_TO:
		{
			float xDest = data->movement.x;
			float yDest = data->movement.y;
			float speedCoefficient = data->movement.speed;

			float xDifference = xDest - GameWorld->MainCamera.CameraX;
			float yDifference = yDest - GameWorld->MainCamera.CameraY;

			if (fabs(xDifference) < 0.001 || speedCoefficient < 0.01)
			{
				GameWorld->MainCamera.CameraX = xDest;
			}
			else
			{
				GameWorld->MainCamera.CameraX += xDifference / speedCoefficient;
			}

			if (fabs(yDifference) < 0.001 || speedCoefficient < 0.01)
			{
				GameWorld->MainCamera.CameraY = yDest;
			}
			else
			{
				GameWorld->MainCamera.CameraY += yDifference / speedCoefficient;
			}
		} break;

	case SCENE_SET_CAMERA_ZOOM:
		{
			SetCameraZoom(&GameWorld->MainCamera, data->movement.x, data->movement.y);
		} break;

	case SCENE_CHANGE_CAMERA_ZOOM:
		{
			ChangeCameraZoom(&GameWorld->MainCamera, data->movement.x, data->movement.y);
		} break;

	case SCENE_CHANGE_CAMERA_ZOOM_TO:
		{
			float xDest = data->movement.x;
			float yDest = data->movement.y;
			float speedCoefficient = data->movement.speed;

			float xDifference = xDest - GameWorld->MainCamera.zoomX;
			float yDifference = yDest - GameWorld->MainCamera.zoomY;

			if (fabs(xDifference) < 0.001)
			{
				GameWorld->MainCamera.zoomX = xDest;
			}
			else
			{
				GameWorld->MainCamera.zoomX += xDifference / speedCoefficient;
			}

			if (fabs(yDifference) < 0.001)
			{
				GameWorld->MainCamera.zoomY = yDest;
			}
			else
			{
				GameWorld->MainCamera.zoomY += yDifference / speedCoefficient;
			}
		} break;

	case SCENE_SET_CAMERA_MODE:
		{
			GameWorld->MainCamera.CameraMode = data->cameraMode;
		} break;

	case SCENE_SET_CHANNEL_VOL:
		{
			SetChannelVolume(data->soundData.channel, data->soundData.volume);
		} break;

	case SCENE_CHANGE_CHANNEL_VOL:
		{
			ChangeChannelVolume(data->soundData.channel, data->soundData.volume);
		} break;

	default:
		break;
	}

	if (manager->nextAction != NULL)
	{
		manager->nextAction = manager->nextAction->nextAction;
	}
	
	return LEMON_SUCCESS;
}


SceneAction* loadSceneAction(char inputString[MAX_LEN], World *GameWorld, LemonFile *file)
{
	StringToUpper(inputString, MAX_LEN);

	if (strcmp(inputString, "SAYTEXT:") == 0)
	{
		char textBoxString[MAX_TEXT_LENGTH] = {0};
		getNextArg(file, textBoxString, MAX_TEXT_LENGTH);
		getNextArg(file, inputString, MAX_LEN);
		SayText(textBoxString, inputString, getNextArgInt(file), GameWorld);
	}
	else if (strcmp(inputString, "SAYTEXTEVENT:") == 0)
	{
		char textBoxString[MAX_TEXT_LENGTH] = {0};
		getNextArg(file, textBoxString, MAX_TEXT_LENGTH);
		getNextArg(file, inputString, MAX_LEN);
		TextBox *textEvent = SayText(textBoxString, inputString, getNextArgInt(file), GameWorld);

		if (textEvent == NULL)
		{
			return NULL;
		}

		GameEvent *newEvent = malloc(sizeof(GameEvent));

		if (newEvent == NULL)
		{
			return NULL;
		}

		memset(newEvent, 0, sizeof(GameEvent));
		getNextArgGameEvent(file, newEvent);

		textEvent->textTypeSetting = TEXTBOX_TRIGGER_EVENT;
		textEvent->textTypeData.TriggerEvent = newEvent;
	}
	else if (strcmp(inputString, "SAYTEXTOPTION:") == 0)
	{
		char textBoxString[MAX_TEXT_LENGTH] = {0};
		getNextArg(file, textBoxString, MAX_TEXT_LENGTH);
		getNextArg(file, inputString, MAX_LEN);
		int Preset = getNextArgInt(file);
		
		TextBox *textOption = SayTextOption(textBoxString, inputString, Preset, GameWorld);

		if (textOption == NULL || !NextArgStartsWith(file, '{'))
		{
			return NULL;
		}

		getNextArg(file, inputString, MAX_LEN);

		char optionName[OPTION_TEXT_MAX_LEN];
		GameEvent newEvent;

		while(!NextArgStartsWith(file, '}'))
		{
			getNextArg(file, optionName, OPTION_TEXT_MAX_LEN);

			memset(&newEvent, 0, sizeof(GameEvent));
			getNextArgGameEvent(file, &newEvent);
			
			AddTextOption(textOption, optionName, &newEvent, NULL);
		}

		ConsumeStatementUntil(file, '}');
	}
	else if (strcmp(inputString, "WAIT:") == 0)
	{
		return Wait(getNextArgFloat(file), GameWorld);
	}
	else if (strcmp(inputString, "SWITCHCUTSCENE:") == 0 || strcmp(inputString, "PLAYCUTSCENE:") == 0)
	{
		getNextArg(file, inputString, CUTSCENE_NAME_MAX);

		return SceneAction_SwitchCutscene(inputString, GameWorld);
	}
	else if (strcmp(inputString, "ENDCUTSCENE") == 0)
	{
		return createSceneAction(SCENE_END, &GameWorld->SceneManager);
	}
	else if (strcmp(inputString, "TRIGGEREVENT:") == 0 || strcmp(inputString, "TRIGGERGAMEEVENT:") == 0)
	{
		GameEvent newEvent = {0}; 
		getNextArgGameEvent(file, &newEvent);
		SceneAction *newAction = createSceneAction(SCENE_TRIGGER_GAME_EVENT, &GameWorld->SceneManager);

		if (newAction != NULL)
		{
			memcpy(&newAction->ActionData.TriggerEvent, &newEvent, sizeof(GameEvent));
		}
	}
	else if (strcmp(inputString, "CHANGEGAMEFLAG:") == 0)
	{
		int index = getNextArgGameFlag(file);
		
		if (hasNextArgNumber(file))
		{
			int value = getNextArgInt(file);
			return changeFlagBy(index, value, GameWorld);
		}
		else
		{
			int otherIndex = getNextArgGameFlag(file);
			
			return changeFlagByFlag(index, otherIndex, GameWorld);
		}
	}
	else if (strcmp(inputString, "INCREMENTGAMEFLAG:") == 0 || strcmp(inputString, "INCGAMEFLAG:") == 0)
	{
		int index = getNextArgGameFlag(file);

		return changeFlagBy(index, 1, GameWorld);
	}
	else if (strcmp(inputString, "DECREMENTGAMEFLAG:") == 0 || strcmp(inputString, "DECGAMEFLAG:") == 0)
	{
		int index = getNextArgGameFlag(file);

		return changeFlagBy(index, -1, GameWorld);
	}
	else if (strcmp(inputString, "SETGAMEFLAG:") == 0 || strcmp(inputString, "SETFLAG:") == 0)
	{
		int index = getNextArgGameFlag(file);

		if (hasNextArgNumber(file))
		{
			int value = getNextArgInt(file);
		
			return setFlagTo(index, value, GameWorld);
		}
		else
		{
			int otherIndex = getNextArgGameFlag(file);
			
			return setFlagToFlag(index, otherIndex, GameWorld);
		}
	}
	else if (strcmp(inputString, "IF:") == 0 || StringEquals(inputString, "IF"))
	{
		SceneAction *ifStatement = createSceneAction(SCENE_IF_STATEMENT, &GameWorld->SceneManager);

		if (ifStatement == NULL)
		{
			loadBracketedSceneActions(file, GameWorld);
			return NULL;
		}

		IfStatementData *data = &ifStatement->ActionData.sceneIfStatement;
		//LoadConditionalStatement(file, &data->condition);
		data->condition.length = CopyStatementUntil(file, data->condition.stringEncoding, '{', MESSAGE_LENGTH);
		
		data->branchDistanceIfFalse = loadBracketedSceneActions(file, GameWorld);

		int filePos = file->index;
		getNextArg(file, inputString, MAX_LEN);
		StringToUpper(inputString, MAX_LEN);

		if (strcmp(inputString, "ELSE") == 0)
		{
			SceneAction *elseStatement = createSceneAction(SCENE_SKIP_INSTRUCTIONS, &GameWorld->SceneManager);

			if (elseStatement == NULL)
			{
				return ifStatement;
			}

			elseStatement->ActionData.instructionsToSkip = loadBracketedSceneActions(file, GameWorld);
			data->elseBranchPresent = true;
			data->branchDistanceIfFalse++;	// +1 to account for 'skip instructions' scene action
		}
		else
		{
			data->elseBranchPresent = false;
			file->index = filePos;
		}

		if (data->branchDistanceIfFalse < 1)
		{
			deleteSceneAction(ifStatement, &GameWorld->SceneManager);

			return NULL;
		}

		return ifStatement;
	}
	else if (strcmp(inputString, "ANIMATEACTOR:") == 0)
	{
		char animName[MAX_LEN] = {0};
		getNextArg(file, inputString, MAX_LEN);
		getNextArg(file, animName, MAX_LEN);

		return AnimateActor(inputString, animName, getNextArgInt(file), GameWorld);
	}
	else if (strcmp(inputString, "ANIMATEACTORANDWAIT:") == 0)
	{
		char animName[ANIMATION_NAME_LENGTH] = {0};
		getNextArg(file, inputString, MAX_LEN);
		getNextArg(file, animName, ANIMATION_NAME_LENGTH);

		return AnimateActorAndWait(inputString, animName, getNextArgInt(file), GameWorld);
	}
	else if (strcmp(inputString, "SETACTORSPRITE:") == 0)
	{
		char spriteName[SPRITE_NAME_LENGTH] = {0};
		getNextArg(file, inputString, MAX_LEN);
		getNextArg(file, spriteName, SPRITE_NAME_LENGTH);

		return SwitchActorSprite(inputString, spriteName, GameWorld);
	}
	else if (strcmp(inputString, "SETACTORPOS:") == 0)
	{
		getNextArg(file, inputString, MAX_LEN);
		float xPos =  getNextArgFloat(file);
		float yPos = getNextArgFloat(file);

		return SetActorPosition(inputString, xPos, yPos, GameWorld);
	}
	else if (strcmp(inputString, "SETACTORSIZE:") == 0)
	{
		getNextArg(file, inputString, MAX_LEN);
		float xSize = getNextArgFloat(file);
		float ySize = getNextArgFloat(file);

		return SetActorSize(inputString, xSize, ySize, GameWorld);
	}
	else if (strcmp(inputString, "MOVEACTOR:") == 0)
	{
		getNextArg(file, inputString, MAX_LEN);
		float xMove = getNextArgFloat(file);
		float yMove = getNextArgFloat(file);
		return MoveActor(inputString, xMove, yMove, GameWorld);
	}
	else if (strcmp(inputString, "MOVEACTORX:") == 0)
	{
		getNextArg(file, inputString, MAX_LEN);
		float xMove = getNextArgFloat(file);
		return MoveActorX(inputString, xMove, GameWorld);
	}
	else if (strcmp(inputString, "MOVEACTORY:") == 0)
	{
		getNextArg(file, inputString, MAX_LEN);
		float yMove = getNextArgFloat(file);
		return MoveActorY(inputString, yMove, GameWorld);
	}
	else if (strcmp(inputString, "ROTATEACTOR:") == 0)
	{
		getNextArg(file, inputString, MAX_LEN);
		double rotation = (double)getNextArgFloat(file);
		return RotateActor(inputString, rotation, GameWorld);
	}
	else if (strcmp(inputString, "SETACTORDIRECTION:") == 0)
	{
		getNextArg(file, inputString, MAX_LEN);
		return SetActorDirection(inputString, (double)getNextArgFloat(file), GameWorld);
	}
	else if (strcmp(inputString, "HIDEACTOR:") == 0)
	{
		getNextArg(file, inputString, MAX_LEN);
		return HideActor(inputString, GameWorld);
	}
	else if (strcmp(inputString, "SHOWACTOR:") == 0)
	{
		getNextArg(file, inputString, MAX_LEN);
		return ShowActor(inputString, GameWorld);
	}
	else if (strcmp(inputString, "CREATEACTOR:") == 0)
	{
		getNextArg(file, inputString, MAX_LEN);
		int ID = getNextArgInt(file);
		float xPos = getNextArgFloat(file);
		float yPos = getNextArgFloat(file);
		return CreateActor(inputString, ID, xPos, yPos, GameWorld);
	}
	else if (strcmp(inputString, "RELEASEACTOR:") == 0)
	{
		getNextArg(file, inputString, MAX_LEN);
		return ReleaseActor(inputString, GameWorld);
	}
	else if (strcmp(inputString, "SETACTORLAYER:") == 0)
	{
		getNextArg(file, inputString, MAX_LEN);
		return SetActorLayer(inputString, getNextArgInt(file), GameWorld);
	}
	else if (strcmp(inputString, "PLAYSOUND:") == 0)
	{
		getNextArg(file, inputString, MAX_LEN);
		float volume = getNextArgFloat(file);
		int channel = getNextArgInt(file);

		return SceneAction_PlaySound(inputString, channel, volume, GameWorld);
	}
	else if (strcmp(inputString, "SETCHANNELVOLUME:") == 0 || strcmp(inputString, "SETCHANNELVOL:") == 0)
	{
		int channel = getNextArgFloat(file);
		float volume = getNextArgFloat(file);
		return SceneAction_SetSoundChannelVolume(channel, volume, GameWorld);
	}
	else if (strcmp(inputString, "CHANGECHANNELVOLUME:") == 0 || strcmp(inputString, "CHANGECHANNELVOL:") == 0)
	{
		int channel = getNextArgInt(file);
		float volume = getNextArgFloat(file);
		return SceneAction_ChangeSoundChannelVolume(channel, volume, GameWorld);
	}
	else if (strcmp(inputString, "SETCAMERAPOS:") == 0)
	{
		if (hasNextArgNumber(file))
		{
			float xPos = getNextArgFloat(file);
			float yPos = getNextArgFloat(file);
			return SceneAction_SetCameraPosition(xPos, yPos, GameWorld);
		}
		else
		{
			char name[OBJECT_NAME_LENGTH] = {0};
			getNextArg(file, name, OBJECT_NAME_LENGTH);

			return SceneAction_MoveCameraToObject(name, 0.0, GameWorld);
		}	
	}
	else if (strcmp(inputString, "MOVECAMERA:") == 0)
	{
		float xMove = getNextArgFloat(file);
		float yMove = getNextArgFloat(file);
		return SceneAction_MoveCamera(xMove, yMove, GameWorld);
	}
	else if (!strcmp(inputString, "SMOOTHMOVECAMERATO:") || strcmp(inputString, "MOVECAMERATO:") == 0)
	{
		if (hasNextArgNumber(file))
		{
			float xPos = getNextArgFloat(file);
			float yPos = getNextArgFloat(file);

			return SceneAction_MoveCameraTo(xPos, yPos, getNextArgFloat(file), GameWorld);
		}
		else
		{
			char name[OBJECT_NAME_LENGTH] = {0};
			getNextArg(file, name, OBJECT_NAME_LENGTH);
			return SceneAction_MoveCameraToObject(name, getNextArgFloat(file), GameWorld);
		}
	}
	else if (strcmp(inputString, "SETCAMERAMODE:") == 0 || strcmp(inputString, "SETCAMMODE:") == 0)
	{
		CameraState mode = (CameraState)getNextArgInt(file);
		return SceneAction_SetCameraMode(mode, GameWorld);
	}
	else if (!strcmp(inputString, "SETCAMERAZOOM:") || !strcmp(inputString, "SETZOOM:"))
	{
		float xZoom = getNextArgFloat(file);
		float yZoom = getNextArgFloat(file);
		return SceneAction_SetZoom(xZoom, yZoom, GameWorld);
	}
	else if (!strcmp(inputString, "CHANGECAMERAZOOM:") || !strcmp(inputString, "CHANGEZOOM:"))
	{
		float xZoom = getNextArgFloat(file);
		float yZoom = getNextArgFloat(file);
		return SceneAction_ChangeZoom(xZoom, yZoom, GameWorld);
	}
	else if (!strcmp(inputString, "CHANGEZOOMTOSMOOTH:") || !strcmp(inputString, "CHANGECAMERAZOOMTO:") || !strcmp(inputString, "CHANGEZOOMTO:"))
	{
		float xZoom = getNextArgFloat(file);
		float yZoom = getNextArgFloat(file);
		return SceneAction_ChangeZoomTo(xZoom, yZoom, getNextArgFloat(file), GameWorld);
	}
	else if (!strcmp(inputString, "PLACEWALL:") || !strcmp(inputString, "PLACEINVISWALL:") || !strcmp(inputString, "PLACEINVISIBLEWALL:"))
	{
		int xPos = getNextArgInt(file);
		int yPos = getNextArgInt(file);
		int xSize = getNextArgInt(file);
		int ySize = getNextArgInt(file);

		// add 'CamRelative' or 'OnScreen' after the command to place the wall relative to the camera position
		int filePos = file->index;

		getNextArg(file, inputString, MAX_LEN); 
		StringToUpper(inputString, MAX_LEN);

		if (!strcmp(inputString, "CAMRELATIVE") || !strcmp(inputString, "ONSCREEN"))
		{
			return placeInvisibleWall(xPos + (int)GameWorld->MainCamera.CameraX, yPos + (int)GameWorld->MainCamera.CameraY, xSize, ySize, GameWorld);
		}
		else
		{
			file->index = filePos;
			
			return placeInvisibleWall(xPos, yPos, xSize, ySize, GameWorld);
		}
	}
	else if (!strcmp(inputString, "ENABLEPLAYER") || !strcmp(inputString, "ALLOWPLAYERCONTROL"))
	{
		return enablePlayer(GameWorld);
	}
	else if (!strcmp(inputString, "DISABLEPLAYER") || !strcmp(inputString, "REMOVEPLAYERCONTROL"))
	{
		return disablePlayer(GameWorld);
	}
	else if (!strcmp(inputString, "STATICSCENE:"))
	{
		bool staticScene = getNextArgBool(file);

		if (!staticScene)
		{
			GameWorld->GameState = GAMEPLAY;
		}
	}
	else if (!strcmp(inputString, "REPEAT:"))
	{
		int repeatTimes = getNextArgInt(file);

		int count = loadBracketedSceneActions(file, GameWorld);

		return Repeat(repeatTimes, count, GameWorld);
	}
	else if (!strcmp(inputString, "REPEATUNTIL:"))
	{
		ConditionString condition;
		condition.length = CopyStatementUntil(file, condition.stringEncoding, '{', MESSAGE_LENGTH);
		// ConditionalStatement condition = {0};
		// LoadConditionalStatement(file, &condition);

		int count = loadBracketedSceneActions(file, GameWorld);

		return RepeatUntil(condition, count, GameWorld);
	}
	else if (!strcmp(inputString, "REPEATWHILE:"))
	{
		ConditionString condition;
		condition.length = CopyStatementUntil(file, condition.stringEncoding, '{', MESSAGE_LENGTH);

		int count = loadBracketedSceneActions(file, GameWorld);

		return RepeatWhile(condition, count, GameWorld);	
	}
	else 
	{
		putConsoleError("Couldn't identify '%s' as a scene action.", inputString);
	}


	return NULL;
}

int loadBracketedSceneActions(LemonFile *file, World *GameWorld)
{
	char buffer[MAX_LEN] = {0};
	getNextArg(file, buffer, MAX_LEN);

	if (buffer[0] != '{')
	{
		return 0;
	}

	SceneAction *firstInstruction = GameWorld->SceneManager.ActionQueue;
	while (firstInstruction != NULL && firstInstruction->nextAction != NULL)
	{
		firstInstruction = firstInstruction->nextAction;
	}

	while (!EndOfFile(file))
	{
		getNextArg(file, buffer, MAX_LEN);

		if (buffer[0] == '}')
		{
			break;
		}

		loadSceneAction(buffer, GameWorld, file);
	}

	if (firstInstruction == NULL)
	{
		firstInstruction = GameWorld->SceneManager.ActionQueue;
	}

	int count = 0;
	while (firstInstruction != NULL && firstInstruction->nextAction != NULL)
	{
		firstInstruction = firstInstruction->nextAction;
		count++;
	}

	return count;
}


const static char ActionNames[SCENE_ACTION_COUNT][EVENT_NAME_MAX_LEN] = {
	[SCENE_END] = "End Cutscene",
	[SCENE_REPEAT] = "Repeat",
	[SCENE_REPEAT_UNTIL] = "Repeat Until",
	[SCENE_REPEAT_WHILE] = "Repeat While",
	[SCENE_SKIP_INSTRUCTIONS] = "Skip Instructions",
	[SCENE_IF_STATEMENT] = "If Statement",
	[SCENE_SWITCH_CUTSCENE] = "Switch cutscene",
	[SCENE_TRIGGER_GAME_EVENT] = "Trigger Game Event",
	[SCENE_DISABLE_PLAYER] = "Disable player",
	[SCENE_ENABLE_PLAYER] = "Enable player",
	[SCENE_WAIT] = "Wait",
	[SCENE_CHANGE_FLAG_BY] = "Change variable by",
	[SCENE_SET_FLAG_TO] = "Set variable to",
	[SCENE_CHANGE_FLAG_BY_FLAG] = "Change variable by",
	[SCENE_SET_FLAG_TO_FLAG] = "Set variable to",
	[SCENE_SAY_TEXT] = "Say Text",
	[SCENE_PLACE_INVISIBLE_WALL] = "Place invisible wall",
	[SCENE_CREATE_ACTOR] = "Create Actor",
	[SCENE_RELEASE_ACTOR] = "Release Actor",
	[SCENE_SHOW_ACTOR] = "Show Actor",
	[SCENE_HIDE_ACTOR] = "Hide Actor",
	[SCENE_ANIMATE_ACTOR] = "Animate Actor",
	[SCENE_ANIMATE_ACTOR_WAIT] = "Animate Actor And Wait",
	[SCENE_SET_ACTOR_SPRITE] = "Set actor sprite",
	[SCENE_SET_ACTOR_POS] = "Set Actor Position",
	[SCENE_SET_ACTOR_SIZE] = "Set Actor Size",
	[SCENE_MOVE_ACTOR] = "Move Actor",
	[SCENE_MOVE_ACTOR_X] = "Move Actor X",
	[SCENE_MOVE_ACTOR_Y] = "Move Actor Y",
	[SCENE_MOVE_ACTOR_TO] = "Move actor to",
	[SCENE_ROTATE_ACTOR] = "Rotate Actor",
	[SCENE_SET_ACTOR_DIRECTION] = "Set actor direction",
	[SCENE_SET_ACTOR_LAYER] = "Set actor layer",
	[SCENE_PLAY_SOUND] = "Play sound",
	[SCENE_SET_CHANNEL_VOL] = "Set channel volume",
	[SCENE_CHANGE_CHANNEL_VOL] = "Change channel volume",
	[SCENE_SET_ACTOR_LAYER] = "Set Actor Layer",
	[SCENE_SET_CAMERA_POS] = "Set Camera Position",
	[SCENE_SET_CAMERA_MODE] = "Set camera mode",
	[SCENE_MOVE_CAMERA] = "Move Camera",
	[SCENE_MOVE_CAMERA_TO] = "Move Camera To",
	[SCENE_MOVE_CAMERA_TO_OBJECT] = "Move Camera To Object",
	[SCENE_SET_CAMERA_ZOOM] = "Set Camera Zoom",
	[SCENE_CHANGE_CAMERA_ZOOM] = "Change Camera Zoom",
	[SCENE_CHANGE_CAMERA_ZOOM_TO] = "Change Camera Zoom To"
};

const char* GetSceneActionName(SceneActionID input)
{
	if (input < 0 || input >= SCENE_ACTION_COUNT)
	{
		return "Unmapped SceneAction";
	}

	return ActionNames[input];
}


int EndCutscene(World *GameWorld)
{
	if (GameWorld == NULL)
	{
		return MISSING_DATA;
	}

	CutsceneManager *manager = &GameWorld->SceneManager;

	deleteAllSceneActions(manager);

	if (GameWorld->GameState == CUTSCENE)
	{
		GameWorld->GameState = GAMEPLAY;
	}

	// release player if exists
	Object *PlayerObject = GetObject(GameWorld->Player.PlayerRef);

	if (PlayerObject != NULL)
	{
		PlayerObject->reserved &= ~RFLAG_CUTSCENE_IMMUNITY;
	
		if (PlayerObject->State == ACTOR_STATE)
		{
			PlayerObject->State = DEFAULT_STATE;
		}
	}

	// if this was not a scheduled/named cutscene (i.e: textboxes, dynamic scenes where the player could move, etc.) dont delete actors
	if (manager->CurrentCutscene[0] == '\0')
	{
		return EXECUTION_UNNECESSARY;
	}
	
	GameWorld->MainCamera.CameraMode = FOLLOW_PLAYER;
	manager->CurrentCutscene[0] = '\0';

	// By default, any objects that were not manually released from Actor state will be deleted
	Object *currentObject = GameWorld->ObjectList.firstObject;

	while (currentObject != NULL)
	{
		if (currentObject->State == ACTOR_STATE)
		{
			MarkObjectForDeletion(currentObject);
		}

		currentObject = currentObject->nextObject;
	}

	return LEMON_SUCCESS;
}


SceneAction* SceneAction_SwitchCutscene(char sceneName[], World *GameWorld)
{
	if (sceneName == NULL || GameWorld == NULL)
	{
		return NULL;
	}

	SceneAction *newAction = createSceneAction(SCENE_SWITCH_CUTSCENE, &GameWorld->SceneManager);

	if (newAction == NULL)
	{
		return NULL;
	}

	CopyString(newAction->ActionData.SceneName, sceneName, CUTSCENE_NAME_MAX);

	return newAction;
}

SceneAction* SceneAction_TriggerGameEvent(GameEvent *inputEvent, World *GameWorld)
{
	if (inputEvent == NULL || GameWorld == NULL)
	{
		return NULL;
	}

	SceneAction *newAction = createSceneAction(SCENE_TRIGGER_GAME_EVENT, &GameWorld->SceneManager);

	if (newAction == NULL)
	{
		return NULL;
	}

	removeEventToTriggerLater(inputEvent, &newAction->ActionData.TriggerEvent, GameWorld);

	return newAction;
}

SceneAction* enablePlayer(World *GameWorld)
{
	if (GameWorld == NULL)
	{
		return NULL;
	}

	return createSceneAction(SCENE_ENABLE_PLAYER, &GameWorld->SceneManager);
}

SceneAction* disablePlayer(World *GameWorld)
{
	if (GameWorld == NULL)
	{
		return NULL;
	}

	return createSceneAction(SCENE_DISABLE_PLAYER, &GameWorld->SceneManager);
}

SceneAction* Wait(float seconds, World *GameWorld)
{
	if (seconds < 0.001 || GameWorld == NULL)
	{
		return NULL;
	}

	SceneAction *newAction = createSceneAction(SCENE_WAIT, &GameWorld->SceneManager);

	if (newAction == NULL)
	{
		return NULL;
	}

	newAction->ActionData.WaitTicks[0] = (int)(seconds * (float)EngineSettings.GameTicksPerSecond);
	newAction->ActionData.WaitTicks[1] = newAction->ActionData.WaitTicks[0];

	return newAction;
}

SceneAction* Repeat(int repeatTimes, int instructions, World *GameWorld)
{
	if (GameWorld == NULL)
	{
		return NULL;
	}

	SceneAction *newAction = createSceneAction(SCENE_REPEAT, &GameWorld->SceneManager);

	if (newAction == NULL)
	{
		return NULL;
	}

	newAction->ActionData.loop.repeatTimes = repeatTimes;
	newAction->ActionData.loop.instructionCount = instructions;

	return newAction;
}

SceneAction* RepeatUntil(ConditionString condition, int instructions, World *GameWorld)
{
	if (GameWorld == NULL)
	{
		return NULL;
	}

	SceneAction *newAction = createSceneAction(SCENE_REPEAT_UNTIL, &GameWorld->SceneManager);

	if (newAction == NULL)
	{
		return NULL;
	}

	newAction->ActionData.loopUntil.condition = condition;
	newAction->ActionData.loopUntil.instructionCount = instructions;

	return newAction;
}

SceneAction* RepeatWhile(ConditionString condition, int instructions, World *GameWorld)
{
	if (GameWorld == NULL)
	{
		return NULL;
	}

	SceneAction *newAction = createSceneAction(SCENE_REPEAT_WHILE, &GameWorld->SceneManager);

	if (newAction == NULL)
	{
		return NULL;
	}

	newAction->ActionData.loopUntil.condition = condition;
	newAction->ActionData.loopUntil.instructionCount = instructions;

	return newAction;
}

SceneAction* setFlagTo(int variableIndex, int value, World *GameWorld)
{
	if (!inRange(variableIndex, 0, GAME_FLAG_COUNT - 1) || GameWorld == NULL)
	{
		return NULL;
	}

	SceneAction *newAction = createSceneAction(SCENE_SET_FLAG_TO, &GameWorld->SceneManager);

	if (newAction == NULL)
	{
		return NULL;
	}

	newAction->ActionData.variableArgs[0] = variableIndex;
	newAction->ActionData.variableArgs[1] = value;
	

	return newAction;
}

SceneAction* changeFlagBy(int variableIndex, int value, World *GameWorld)
{
	if (!inRange(variableIndex, 0, GAME_FLAG_COUNT - 1) || GameWorld == NULL)
	{
		return NULL;
	}

	SceneAction *newAction = createSceneAction(SCENE_CHANGE_FLAG_BY, &GameWorld->SceneManager);

	if (newAction == NULL)
	{
		return NULL;
	}

	newAction->ActionData.variableArgs[0] = variableIndex;
	newAction->ActionData.variableArgs[1] = value;
	

	return newAction;
}

SceneAction* setFlagToFlag(int variableIndex, int otherIndex, World *GameWorld)
{
	if (!inRange(variableIndex, 0, GAME_FLAG_COUNT - 1) || otherIndex < 0 || GameWorld == NULL)
	{
		return NULL;
	}

	SceneAction *newAction = createSceneAction(SCENE_SET_FLAG_TO_FLAG, &GameWorld->SceneManager);

	if (newAction == NULL)
	{
		return NULL;
	}

	newAction->ActionData.variableArgs[0] = variableIndex;
	newAction->ActionData.variableArgs[1] = otherIndex;
	

	return newAction;
}

SceneAction* changeFlagByFlag(int variableIndex, int otherIndex, World *GameWorld)
{
	if (!inRange(variableIndex, 0, GAME_FLAG_COUNT - 1) || otherIndex < 0 || GameWorld == NULL)
	{
		return NULL;
	}

	SceneAction *newAction = createSceneAction(SCENE_CHANGE_FLAG_BY_FLAG, &GameWorld->SceneManager);

	if (newAction == NULL)
	{
		return NULL;
	}

	newAction->ActionData.variableArgs[0] = variableIndex;
	newAction->ActionData.variableArgs[1] = otherIndex;
	

	return newAction;
}

SceneAction* AnimateActor(char objName[], const char animName[], int loopCount, World *GameWorld)
{
	if (GameWorld == NULL || objName == NULL || animName == NULL)
	{
		return NULL;
	}

	SceneAction *newAction = createSceneAction(SCENE_ANIMATE_ACTOR, &GameWorld->SceneManager);
	if (newAction == NULL)
	{
		return NULL;
	}

	ActorAnimation *animate = &newAction->ActionData.animate;
	InitialiseObjectCache(&animate->actor, objName);
	CopyString(animate->animationName, animName, ANIMATION_NAME_LENGTH);
	animate->loopCount = loopCount;

	return newAction;
}

SceneAction* AnimateActorAndWait(char objName[], const char animName[], int loopCount, World *GameWorld)
{
	if (GameWorld == NULL || objName == NULL || animName == NULL)
	{
		return NULL;
	}

	SceneAction *newAction = createSceneAction(SCENE_ANIMATE_ACTOR_WAIT, &GameWorld->SceneManager);
	if (newAction == NULL)
	{
		return NULL;
	}

	ActorAnimation *animate = &newAction->ActionData.animate;
	InitialiseObjectCache(&animate->actor, objName);
	CopyString(animate->animationName, animName, ANIMATION_NAME_LENGTH);
	animate->loopCount = loopCount;

	return newAction;
}

SceneAction* SwitchActorSprite(char objName[], const char spriteName[], World *GameWorld)
{
	if (GameWorld == NULL || objName == NULL || spriteName == NULL)
	{
		return NULL;
	}

	SceneAction *newAction = createSceneAction(SCENE_SET_ACTOR_SPRITE, &GameWorld->SceneManager);
	if (newAction == NULL)
	{
		return NULL;
	}

	InitialiseObjectCache(&newAction->ActionData.sprite.actor, objName);
	CopyString(newAction->ActionData.sprite.spriteName, spriteName, SPRITE_NAME_LENGTH);

	return newAction;
}


SceneAction* SetActorPosition(char objName[], float xPosition, float yPosition, World *GameWorld)
{
	if (GameWorld == NULL || objName == NULL)
	{
		return NULL;
	}

	SceneAction *newAction = createSceneAction(SCENE_SET_ACTOR_POS, &GameWorld->SceneManager);
	if (newAction == NULL)
	{
		return NULL;
	}

	InitialiseObjectCache(&newAction->ActionData.movement.actor, objName);
	newAction->ActionData.movement.x = xPosition;
	newAction->ActionData.movement.y = yPosition;

	return newAction;
}

SceneAction* SetActorSize(char objName[], float xSize, float ySize, World *GameWorld)
{
	if (GameWorld == NULL || objName == NULL)
	{
		return NULL;
	}

	SceneAction *newAction = createSceneAction(SCENE_SET_ACTOR_SIZE, &GameWorld->SceneManager);
	if (newAction == NULL)
	{
		return NULL;
	}

	InitialiseObjectCache(&newAction->ActionData.movement.actor, objName);
	newAction->ActionData.movement.x = xSize;
	newAction->ActionData.movement.y = ySize;

	return newAction;
}


SceneAction* MoveActor(char objName[], float xMovement, float yMovement, World *GameWorld)
{
	if (GameWorld == NULL || objName == NULL)
	{
		return NULL;
	}

	SceneAction *newAction = createSceneAction(SCENE_MOVE_ACTOR, &GameWorld->SceneManager);
	if (newAction == NULL)
	{
		return NULL;
	}
			
	InitialiseObjectCache(&newAction->ActionData.movement.actor, objName);
	newAction->ActionData.movement.x = xMovement;
	newAction->ActionData.movement.y = yMovement;

	return newAction;
}


SceneAction* MoveActorX(char objName[], float xMovement, World *GameWorld)
{
	if (GameWorld == NULL || objName == NULL)
	{
		return NULL;
	}

	SceneAction *newAction = createSceneAction(SCENE_MOVE_ACTOR_X, &GameWorld->SceneManager);
	if (newAction == NULL)
	{
		return NULL;
	}

	InitialiseObjectCache(&newAction->ActionData.movement.actor, objName);
	newAction->ActionData.movement.x = xMovement;

	return newAction;
}


SceneAction* MoveActorY(char objName[], float yMovement, World *GameWorld)
{
	if (GameWorld == NULL || objName == NULL)
	{
		return NULL;
	}

	SceneAction *newAction = createSceneAction(SCENE_MOVE_ACTOR_Y, &GameWorld->SceneManager);
	if (newAction == NULL)
	{
		return NULL;
	}

	InitialiseObjectCache(&newAction->ActionData.movement.actor, objName);
	newAction->ActionData.movement.y = yMovement;

	return newAction;
}


SceneAction* SetActorDirection(char objName[], double rotation, World *GameWorld)
{
	if (GameWorld == NULL || objName == NULL)
	{
		return NULL;
	}

	SceneAction *newAction = createSceneAction(SCENE_SET_ACTOR_DIRECTION, &GameWorld->SceneManager);
	if (newAction == NULL)
	{
		return NULL;
	}

	InitialiseObjectCache(&newAction->ActionData.rotate.actor, objName);
	newAction->ActionData.rotate.direction = rotation;

	return newAction;
}


SceneAction* RotateActor(char objName[], double rotation, World *GameWorld)
{
	if (GameWorld == NULL || objName == NULL)
	{
		return NULL;
	}

	SceneAction *newAction = createSceneAction(SCENE_ROTATE_ACTOR, &GameWorld->SceneManager);
	if (newAction == NULL)
	{
		return NULL;
	}

	InitialiseObjectCache(&newAction->ActionData.rotate.actor, objName);
	newAction->ActionData.rotate.direction = rotation;

	return newAction;
}


SceneAction* HideActor(char objName[], World *GameWorld)
{
	if (GameWorld == NULL || objName == NULL)
	{
		return NULL;
	}

	SceneAction *newAction = createSceneAction(SCENE_HIDE_ACTOR, &GameWorld->SceneManager);
	if (newAction == NULL)
	{
		return NULL;
	}

	InitialiseObjectCache(&newAction->ActionData.actor, objName);

	return newAction;
}


SceneAction* ShowActor(char objName[], World *GameWorld)
{
	if (GameWorld == NULL || objName == NULL)
	{
		return NULL;
	}

	SceneAction *newAction = createSceneAction(SCENE_SHOW_ACTOR, &GameWorld->SceneManager);
	if (newAction == NULL)
	{
		return NULL;
	}

	InitialiseObjectCache(&newAction->ActionData.actor, objName);

	return newAction;
}

SceneAction* SetActorLayer(char objName[], Layer destLayer, World *GameWorld)
{
	if (GameWorld == NULL || objName == NULL)
	{
		return NULL;
	}

	SceneAction *newAction = createSceneAction(SCENE_SET_ACTOR_LAYER, &GameWorld->SceneManager);
	if (newAction == NULL)
	{
		return NULL;
	}

	InitialiseObjectCache(&newAction->ActionData.layer.actor, objName);
	newAction->ActionData.layer.layer = destLayer;

	return newAction;
}

SceneAction* CreateActor(char objName[], ObjectType actorID, float xPos, float yPos, World *GameWorld)
{
	if (GameWorld == NULL || objName == NULL)
	{
		return NULL;
	}

	if (FindObject(objName, GameWorld) != NULL)
	{
		return NULL;
	}

	SceneAction *newAction = createSceneAction(SCENE_CREATE_ACTOR, &GameWorld->SceneManager);
	if (newAction == NULL)
	{
		return NULL;
	}

	ActorCreation *newActor = &newAction->ActionData.newActor;
	strcpy(newActor->name, objName);
	newActor->objectID = actorID;
	newActor->xPos = xPos;
	newActor->yPos = yPos;

	return newAction;
}

SceneAction* ReleaseActor(char objName[], World *GameWorld)		// use if you dont want an actor to be deleted when the cutscene ends
{
	if (GameWorld == NULL || objName == NULL)
	{
		return NULL;
	}

	SceneAction *newAction = createSceneAction(SCENE_RELEASE_ACTOR, &GameWorld->SceneManager);
	if (newAction == NULL)
	{
		return NULL;
	}

	InitialiseObjectCache(&newAction->ActionData.actor, objName);

	return newAction;
}

SceneAction* placeInvisibleWall(int xPos, int yPos, int xSize, int ySize, World *GameWorld)
{
	if (GameWorld == NULL)
	{
		return NULL;
	}


	SceneAction *newAction = createSceneAction(SCENE_PLACE_INVISIBLE_WALL, &GameWorld->SceneManager);
	if (newAction == NULL)
	{
		return NULL;
	}

	newAction->ActionData.box.x = xPos;
	newAction->ActionData.box.y = yPos;
	newAction->ActionData.box.w = xSize;
	newAction->ActionData.box.h = ySize;

	return newAction;
}


SceneAction* SceneAction_PlaySound(char soundName[], ChannelName soundChannel, float volume, World *GameWorld)
{
	if (GameWorld == NULL || soundName == NULL)
	{
		return NULL;
	}

	if (strlen(soundName) >= MAX_LEN)
	{
		return NULL;
	}

	SceneAction *newAction = createSceneAction(SCENE_PLAY_SOUND, &GameWorld->SceneManager);
	if (newAction == NULL)
	{
		return NULL;
	}

	strcpy(newAction->ActionData.soundData.soundName, soundName);
	newAction->ActionData.soundData.channel = soundChannel;
	newAction->ActionData.soundData.volume = volume;

	return newAction;
}



SceneAction* SceneAction_SetSoundChannelVolume(ChannelName soundChannel, float newVolume, World *GameWorld)
{
	if (GameWorld == NULL)
	{
		return NULL;
	}

	SceneAction *newAction = createSceneAction(SCENE_SET_CHANNEL_VOL, &GameWorld->SceneManager);
	if (newAction == NULL)
	{
		return NULL;
	}

	strcpy(newAction->ActionData.soundData.soundName, "noSound");
	newAction->ActionData.soundData.channel = soundChannel;
	newAction->ActionData.soundData.volume = newVolume;

	return newAction;
}

SceneAction* SceneAction_ChangeSoundChannelVolume(ChannelName soundChannel, float change, World *GameWorld)
{
	if (GameWorld == NULL)
	{
		return NULL;
	}

	SceneAction *newAction = createSceneAction(SCENE_CHANGE_CHANNEL_VOL, &GameWorld->SceneManager);
	if (newAction == NULL)
	{
		return NULL;
	}

	strcpy(newAction->ActionData.soundData.soundName, "noSound");
	newAction->ActionData.soundData.channel = soundChannel;
	newAction->ActionData.soundData.volume = change;

	return newAction;
}


SceneAction* SceneAction_SetCameraPosition(float xPos, float yPos, World *GameWorld)
{
	if (GameWorld == NULL)
	{
		return NULL;
	}

	SceneAction *newAction = createSceneAction(SCENE_SET_CAMERA_POS, &GameWorld->SceneManager);
	if (newAction == NULL)
	{
		return NULL;
	}

//	InitialiseObjectCache(&newAction->ActionData.movement.actor, NULL);
	newAction->ActionData.movement.x = xPos;
	newAction->ActionData.movement.y = yPos;
	newAction->ActionData.movement.speed = 0.0;

	return newAction;
}

SceneAction* SceneAction_MoveCamera(float xVel, float yVel, World *GameWorld)
{
	if (GameWorld == NULL)
	{
		return NULL;
	}

	SceneAction *newAction = createSceneAction(SCENE_MOVE_CAMERA, &GameWorld->SceneManager);
	if (newAction == NULL)
	{
		return NULL;
	}

	newAction->ActionData.movement.x = xVel;
	newAction->ActionData.movement.y = yVel;

	return newAction;
}


SceneAction* SceneAction_MoveCameraTo(float xPos, float yPos, float coefficient, World *GameWorld)
{
	if (GameWorld == NULL || coefficient < 0.1)
	{
		return NULL;
	}

	SceneAction *newAction = createSceneAction(SCENE_MOVE_CAMERA_TO, &GameWorld->SceneManager);
	if (newAction == NULL)
	{
		return NULL;
	}

	newAction->ActionData.movement.x = xPos;
	newAction->ActionData.movement.y = yPos;
	newAction->ActionData.movement.speed = coefficient;

	return newAction;
}

SceneAction* SceneAction_MoveCameraToObject(char objName[], float coefficient, World *GameWorld)
{
	if (GameWorld == NULL || objName == NULL)
	{
		return NULL;
	}

	SceneAction *newAction = createSceneAction(SCENE_MOVE_CAMERA_TO_OBJECT, &GameWorld->SceneManager);
	if (newAction == NULL)
	{
		return NULL;
	}


	InitialiseObjectCache(&newAction->ActionData.movement.actor, objName);
	newAction->ActionData.movement.speed = coefficient;

	return newAction;
}

SceneAction* SceneAction_SetCameraMode(CameraState mode, World *GameWorld)
{
	if (GameWorld == NULL)
	{
		return NULL;
	}

	SceneAction *newAction = createSceneAction(SCENE_SET_CAMERA_MODE, &GameWorld->SceneManager);
	if (newAction == NULL)
	{
		return NULL;
	}

	newAction->ActionData.cameraMode = mode;

	return newAction;
}

SceneAction* SceneAction_SetZoom(float zoomX, float zoomY, World *GameWorld)
{
	if (GameWorld == NULL)
	{
		return NULL;
	}

	SceneAction *newAction = createSceneAction(SCENE_SET_CAMERA_ZOOM, &GameWorld->SceneManager);
	if (newAction == NULL)
	{
		return NULL;
	}

	newAction->ActionData.movement.x = zoomX;
	newAction->ActionData.movement.y = zoomY;

	return newAction;
}


SceneAction* SceneAction_ChangeZoom(float zoomX, float zoomY, World *GameWorld)
{
	if (GameWorld == NULL)
	{
		return NULL;
	}

	SceneAction *newAction = createSceneAction(SCENE_CHANGE_CAMERA_ZOOM, &GameWorld->SceneManager);
	if (newAction == NULL)
	{
		return NULL;
	}

	newAction->ActionData.movement.x = zoomX;
	newAction->ActionData.movement.y = zoomY;

	return newAction;
}

SceneAction* SceneAction_ChangeZoomTo(float zoomX, float zoomY, float coefficient, World *GameWorld)
{
	if (GameWorld == NULL)
	{
		return NULL;
	}

	SceneAction *newAction = createSceneAction(SCENE_CHANGE_CAMERA_ZOOM_TO, &GameWorld->SceneManager);
	if (newAction == NULL)
	{
		return NULL;
	}

	newAction->ActionData.movement.x = zoomX;
	newAction->ActionData.movement.y = zoomY;
	newAction->ActionData.movement.speed = coefficient;

	return newAction;
}


SceneAction* createSceneAction(SceneActionID newActionID, CutsceneManager *manager)
{
	if (manager == NULL || manager->SceneActionCount >= EngineSettings.MaxSceneActions)
	{
		return NULL;
	}

	if (newActionID >= SCENE_ACTION_COUNT || newActionID < 0)
	{
		return NULL;
	}

	SceneAction *newAction = malloc(sizeof(SceneAction));

	if (newAction == NULL)
	{
		return NULL;
	}

	memset(newAction, 0, sizeof(SceneAction));

	if (manager->ActionQueue == NULL)
	{
		manager->ActionQueue = newAction;
		manager->nextAction = newAction;
		newAction->prevAction = NULL;
	}
	else
	{
		SceneAction *actionPtr = manager->ActionQueue;

		while (actionPtr->nextAction != NULL)
		{
			actionPtr = actionPtr->nextAction;
		}

		actionPtr->nextAction = newAction;
		newAction->prevAction = actionPtr;
	}

	manager->SceneActionCount++;

	newAction->nextAction = NULL;

	newAction->ActionID = newActionID;

	if (DebugSettings.showSceneActions)
	{
		putConsoleTS("Running scene action ID: %d (%s)", newActionID, GetSceneActionName(newActionID));
	}

	return newAction;
}


SceneAction* deleteSceneAction(SceneAction *deleteAction, CutsceneManager *manager)
{
	if (deleteAction == NULL || manager == NULL)
	{
		return NULL;
	}

	if (deleteAction->ActionID == SCENE_SAY_TEXT)
	{
		TextBox *text = &deleteAction->ActionData.sceneText;

		if (text->textTypeSetting == TEXTBOX_OPTION_PROMPT)
		{
			TextOptionPrompt *optionData = &text->textTypeData.OptionPrompt;
			if (optionData->optionTriggers != NULL)
			{
				free(optionData->optionTriggers);
				optionData->optionTriggers = NULL;
			}
		}
		else if (text->textTypeSetting == TEXTBOX_TRIGGER_EVENT)
		{
			if (text->textTypeData.TriggerEvent != NULL)
			{
				free(text->textTypeData.TriggerEvent);
				text->textTypeData.TriggerEvent = NULL;
			}
		}

		deleteTextBox(text, manager);
	}

	SceneAction *prevAction = deleteAction->prevAction;
	SceneAction *nextAction = deleteAction->nextAction;

	if (prevAction != NULL)
	{
		prevAction->nextAction = nextAction;
	}
	else
	{
		manager->ActionQueue = nextAction;
	}

	if (nextAction != NULL)
	{
		nextAction->prevAction = prevAction;
	}

	manager->SceneActionCount--;
	free(deleteAction);


	return nextAction;
}


int deleteAllSceneActions(CutsceneManager *manager)
{
	if (manager == NULL || manager->ActionQueue == NULL)
	{
		return MISSING_DATA;
	}

	while (manager->ActionQueue != NULL)
	{
		deleteSceneAction(manager->ActionQueue, manager);
	}

	manager->nextAction = NULL;

	return LEMON_SUCCESS;
}
