#include "LemonEngine.h"


int InitialisePlayerObject(Object *Player, World *GameWorld)
{
	if (GameWorld == NULL || Player == NULL)
	{
		return MISSING_DATA;
	}

	PhysicsBox *PlayerBox = getBox(Player);

	PlayerBox->xSize = 32;
	PlayerBox->ySize = 50;
	PlayerBox->solid = BODY;

	setDisplayLayer(Player, MIDDLEGROUND_2);
	
	setRotateMode(Player, LEFT_RIGHT_ROTATION);
	addPhysics(Player, true, GameWorld);
	addParryAbility(Player, 60, 20, GameWorld);

	//addObjectHealthWithHitbox(Player, 100, GROUP_FRIENDLY, 0, 0, 32, 32, GameWorld);

	return LEMON_SUCCESS;
}


PlayerData* InitialisePlayerData(PlayerData *Player)
{
	if (Player == NULL)
	{
		return NULL;
	}


	resetPhysicsBox(&Player->InteractBox);


	// Player set-up
	Player->coinCount = 0;

	Player->jumpProgress = 0;
	Player->jumpHeld = false;
	Player->coyoteFrames = 7;
	Player->jumpRange = 11;
	Player->cancelRange = 11;
	Player->jumpForce = 14.0;

	Player->PlayerPtr = NULL;
	ClearObjectReference(&Player->PlayerRef);

	return Player;
}


int ResetPlayer(PlayerData *Player)
{
	if (Player == NULL || Player->PlayerPtr == NULL)
	{
		return MISSING_DATA;
	}

	PhysicsBox *PlayerBox = getBox(Player->PlayerPtr);
	DisplayData *PlayerDisplay = getDisplay(Player->PlayerPtr);

	PlayerBox->forwardVelocity = 0.0;
	PlayerBox->xVelocity = 0.0;
	PlayerBox->yVelocity = 0.0;
	PlayerBox->PhysicsXVelocity = 0.0;
	PlayerBox->PhysicsYVelocity = 0.0;
	PlayerBox->crouch = false;
	
	StopAnimation(PlayerDisplay);
	SwitchSprite(1, PLAYER_OBJECT, PlayerDisplay);

	return LEMON_SUCCESS;
}


int PlayerObjectAboutToBeDeleted(PlayerData *Player)
{
	Player->PlayerPtr = NULL;

	return LEMON_SUCCESS;
}


FuncResult UpdatePlayer(World *GameWorld)
{
	PlayerData *Player = &GameWorld->Player;

	if (ObjectDeleted(Player->PlayerRef))
	{
		Player->PlayerPtr = NULL;
		ClearObjectReference(&Player->PlayerRef);
		return MISSING_DATA;
	}

	if (DebugSettings.noclip)
	{
		playerNoclip(Player, GameWorld);
		return LEMON_SUCCESS;
	}

	if (GameWorld->PhysicsType == PLATFORMER)
	{
		PlayerPlatformerPhysics(Player, GameWorld);
	}
	else
	{
		PlayerTopDownPhysics(Player, GameWorld);
	}

	animatePlayer(Player, GameWorld);

	return LEMON_SUCCESS;
}


void playerNoclip(PlayerData *Player, World *GameWorld)
{
	PhysicsBox *playerBox = getBox(Player->PlayerPtr);
	playerBox->solid = UNSOLID;

	if (ButtonHeld(LMN_LEFT))
	{
		playerBox->xVelocity -= 2.5;
	}

	if (ButtonHeld(LMN_RIGHT))
	{
		playerBox->xVelocity += 2.5;
	}

	if (ButtonHeld(LMN_UP))
	{
		playerBox->yVelocity += 2.5;
	}

	if (ButtonHeld(LMN_DOWN))
	{
		playerBox->yVelocity -= 2.5;
	}

	playerBox->xVelocity *= 0.88;
	playerBox->yVelocity *= 0.88;
	playerBox->forwardVelocity = 0.0;

	HandlePlayerInteract(Player, GameWorld);
	
	return;
}


int PlayerPlatformerPhysics(PlayerData *Player, World *GameWorld)
{
	if (Player == NULL || Player->PlayerPtr == NULL)
	{
		return MISSING_DATA;
	}

	Object *PlayerObject = Player->PlayerPtr; 
	PhysicsComponent *phys = getPhysicsComponent(PlayerObject, GameWorld);

	if (phys == NULL)
	{
		return MISSING_DATA;
	}

	PhysicsBox *PlayerBox = getBox(Player->PlayerPtr);

	float hAxis = getGamePadLeftStickX();
	float vAxis = getGamePadLeftStickY();
	bool jump = false;

	// Player input
	if (fabs(hAxis) < 0.001)
	{
		hAxis = (float)(ButtonHeld(LMN_RIGHT) - ButtonHeld(LMN_LEFT));
	}

	if (fabs(vAxis) < 0.001)
	{
		vAxis = (float)(ButtonHeld(LMN_UP) - ButtonHeld(LMN_DOWN));
	}

	if (ButtonHeld(LMN_JUMP))
	{
		jump = true;
	}
	else if (PlayerBox->yVelocity <= 0.0)
	{
		Player->jumpHeld = false;
	}

	if (ButtonPressed(LMN_INTERACT3))
	{
		activateParry(Player->PlayerPtr, GameWorld);
	}

	HandlePlayerInteract(Player, GameWorld);


	if (hAxis > 0.0)
	{
		PlayerBox->xFlip = 1;
	}
	else if (hAxis < 0.0)
	{
		PlayerBox->xFlip = -1;
	}

	bool parrying = isParrying(Player->PlayerPtr, GameWorld);

	// Movement velocity acceleration/decceleration
	float forwardFriction = 1.0;

	if (phys->inAir > 0)
	{
		PlayerBox->forwardVelocity += hAxis * 0.85;
		forwardFriction = 0.91;
	}
	else
	{
		if (hAxis == 0)
		{
			forwardFriction = 0.7;
		}
		else
		{
			forwardFriction = 0.89;
		}

		if (!parrying)
		{
			PlayerBox->forwardVelocity += hAxis;
		}
	}

	if (PlayerBox->crouch != 0 && phys->inAir < 1)
	{
		forwardFriction *= 0.9;
	}

	ApplyFriction(PlayerBox, forwardFriction, forwardFriction, 1.0);


	PlayerBox->yPos += 20.0;
	bool spaceAboveHead = (GetCollidingObject(PlayerBox, &GameWorld->ObjectList) == NULL);
	PlayerBox->yPos -= 20.0;

	if (phys->inAir < 1)
	{
		Player->jumpProgress = 0;	
	}

	if (vAxis < -0.75)
	{
		PlayerBox->crouch = 1;
		PlayerBox->ySize = 32;
	}
	else if (vAxis >= -0.5 && spaceAboveHead)
	{
		PlayerBox->crouch = 0;
		PlayerBox->ySize = 50;
	}

	if ((!parrying && jump && !Player->jumpHeld && phys->inAir < Player->coyoteFrames && Player->jumpProgress == 0) || (PlayerBox->yVelocity > 0.0 && Player->jumpProgress > 0) )
	{
		PlayerJump(Player, jump, GameWorld);
	}


	float worldBoundX = GetConVarAsFloat("ply_boundx");
	float worldBoundY = GetConVarAsFloat("ply_boundy");
	PlayerBox->xPos = fClamp(PlayerBox->xPos, -worldBoundX, worldBoundX - PlayerBox->xSize);
	PlayerBox->yPos = fClamp(PlayerBox->yPos, -worldBoundY, worldBoundY - PlayerBox->ySize);

	return LEMON_SUCCESS;
}



int PlayerTopDownPhysics(PlayerData *Player, World *GameWorld)
{
	if (Player == NULL)
	{
		return MISSING_DATA;
	}

	Object *PlayerObject = Player->PlayerPtr;
	PhysicsBox *PlayerBox = getBox(PlayerObject);

	if (PlayerObject == NULL || PlayerBox == NULL)
	{
		return MISSING_DATA;
	}

	float speed = 14.0;

	int hAxis = 0;
	int vAxis = 0;


	// Player input

	hAxis = (ButtonHeld(LMN_RIGHT) - ButtonHeld(LMN_LEFT));
	
	vAxis = (ButtonHeld(LMN_UP) - ButtonHeld(LMN_DOWN));

	HandlePlayerInteract(Player, GameWorld);
	

	if (hAxis != 0 || vAxis != 0)
	{
		double radDirection = atan2((double)hAxis, (double)vAxis);

		if (hAxis != 0)
		{
			PlayerBox->xVelocity = speed * sin(radDirection);
		}
		else
		{
			PlayerBox->xVelocity = 0.0;
		}
		
		if (vAxis != 0)
		{
			PlayerBox->yVelocity = speed * cos(radDirection);
		}
		else
		{
			PlayerBox->yVelocity = 0.0;
		}

		PlayerBox->direction = radDirection * RADIAN_TO_DEGREE_PI;
	}
	else
	{
		PlayerBox->xVelocity = 0.0;
		PlayerBox->yVelocity = 0.0;
	}

	float worldBoundX = GetConVarAsFloat("ply_boundx");
	float worldBoundY = GetConVarAsFloat("ply_boundy");
	PlayerBox->xPos = fClamp(PlayerBox->xPos, -worldBoundX, worldBoundX - PlayerBox->xSize);
	PlayerBox->yPos = fClamp(PlayerBox->yPos, -worldBoundY, worldBoundY - PlayerBox->ySize);

	return LEMON_SUCCESS;
}


int PlayerJump(PlayerData *Player, bool jump, World *GameWorld)
{
	// Jump handling - Player jump must be less than 0, and third condition ensures that the
	// Player must be moving upwards or not be holding the button from previous jump to continue jumping/jump again
	// Jumping is set up this way both for variable jumping heights and coyote frames

	PhysicsBox *PlayerBox = getBox(Player->PlayerPtr);
	DisplayData *PlayerDisplay = getDisplay(Player->PlayerPtr);

	if (Player->jumpProgress < Player->jumpRange && jump)
	{
		if (Player->jumpProgress < 1)
		{
			PlaySound("Player/Jump", PLAYER_SFX, 0.8);
			PlayNewAnimation("Jump", PlayerDisplay, GameWorld);
			SetAnimationLoopCount(0, PlayerDisplay);
			PlayerBox->yVelocity = Player->jumpForce;
			Player->jumpHeld = true;
			Player->jumpProgress = 0;	// in case jump progress is somehow negative
		}
		else
		{
			PlayerBox->yVelocity = Player->jumpForce * 0.9;
		}
	}

	if (Player->jumpProgress < Player->cancelRange && !jump)
	{
		PlayerBox->yVelocity *= 0.5;
		Player->jumpProgress = Player->jumpRange;
	}
	
	if (Player->jumpProgress < 100)
	{
		Player->jumpProgress++;
	}

	return LEMON_SUCCESS;
}


int HandlePlayerInteract(PlayerData *Player, World *GameWorld)
{
	if (Player == NULL)
	{
		return MISSING_DATA;
	}

	PhysicsBox *InteractBox = &Player->InteractBox;

	if (Player->PlayerPtr->State == ACTOR_STATE || GameWorld->SceneManager.CurrentCutscene[0] != '\0')
	{
		InteractBox->xSize = 0;
		InteractBox->ySize = 0;

		return ACTION_DISABLED;
	}

	PhysicsBox *PlayerBox = getBox(Player->PlayerPtr);
	
	if (ButtonPressed(LMN_INTERACT))
	{
		InteractBox->xSize = 50;
		InteractBox->ySize = 50;
		float playerCenterX = PlayerBox->xPos + (PlayerBox->xSize/ 2);
		float playerCenterY = PlayerBox->yPos + (PlayerBox->ySize/ 2);

		InteractBox->xPos = playerCenterX - (InteractBox->xSize/ 2) + (PlayerBox->xFlip << 4);
		InteractBox->yPos = playerCenterY - (InteractBox->ySize/ 2);
	}
	else
	{
		InteractBox->xSize = 0;
		InteractBox->ySize = 0;
	}

	return LEMON_SUCCESS;
}


bool PlayerInteractingWithBox(PhysicsBox *inputBox, World *GameWorld)
{
	if (inputBox == NULL || GameWorld == NULL)
	{
		return false;
	}

	PhysicsBox *interactBox = &GameWorld->Player.InteractBox;

	if (CheckBoxOverlapsBoxBroad(inputBox, interactBox))
	{
		interactBox->xSize = 0;
		return true;
	}

	return false;
}


int animatePlayer(PlayerData *Player, World *GameWorld)
{
	if (Player == NULL || Player->PlayerPtr == NULL)
	{
		return MISSING_DATA;
	}

	Object *PlayerObj = Player->PlayerPtr;
	PhysicsBox *PlayerBox = getBox(PlayerObj);
	DisplayData *PlayerDisplay = getDisplay(PlayerObj);
	int inAir = getPhysicsAirTime(PlayerObj, GameWorld);


	if (isParrying(PlayerObj, GameWorld))
	{
		if (inAir == 0)
		{
			SwitchAnimation("Parry", PlayerDisplay, GameWorld);
		}
		else
		{
			SwitchAnimation("ParryAir", PlayerDisplay, GameWorld);	
		}

		return LEMON_SUCCESS;
	}

	if (hitParry(PlayerObj, GameWorld))
	{
		if (inAir == 0)
		{
			SwitchAnimation("ParryHit", PlayerDisplay, GameWorld);
		}
		else
		{
			SwitchAnimation("ParryHitAir", PlayerDisplay, GameWorld);	
			PlayerBox->yVelocity = 1.0;
		}

		return LEMON_SUCCESS;
	}
	
	if (Player->jumpProgress > 0)
	{
		return LEMON_SUCCESS;
	}

	if (inAir > 0)
	{
		PlayNewAnimation("Fall", PlayerDisplay, GameWorld);
		SetAnimationLoopCount(0, PlayerDisplay);

		return LEMON_SUCCESS;
	}

	if (fabs(PlayerBox->forwardVelocity) > 7.0)
	{
		PlayNewAnimation("Run", PlayerDisplay, GameWorld);
	}
	else if (fabs(PlayerBox->forwardVelocity) > 0.03)
	{
		PlayNewAnimation("Walk", PlayerDisplay, GameWorld);
	}
	else
	{
		PlayNewAnimation("Stand", PlayerDisplay, GameWorld);
	}

	SetAnimationLoopCount(0, PlayerDisplay);


	return LEMON_SUCCESS;
}

