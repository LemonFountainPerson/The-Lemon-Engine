SpriteSet* loadSpriteSetFromFile(const char FileName[], SpriteSetList *setList, int desiredID);

void loadFrameEvents(LemonFile *file, AnimationFrame *newFrame, Animation *anim);


FuncResult StopAnimation(DisplayData *inputData);

FuncResult startThisAnimation(Animation *anim, DisplayData *inputData, World *GameWorld);

FuncResult SetAnimationLoopCount(int loopCount, DisplayData *input);


FuncResult PlayAnimation(const char desiredName[], DisplayData *inputData, World *GameWorld);

FuncResult PlayObjectAnimation(const char desiredName[], Object *input, World *GameWorld);


FuncResult PlayAnimationByIndex(int index, DisplayData *inputData, World *GameWorld);

FuncResult PlayObjectAnimationByIndex(int index, Object *input, World *GameWorld);


FuncResult PlayNewAnimation(const char desiredName[], DisplayData *inputData, World *GameWorld);


FuncResult SwitchAnimation(const char desiredName[], DisplayData *inputData, World *GameWorld);


int getAnimationIndex(const char animationName[], DisplayData *inputData);


bool PlayingAnimation(DisplayData *inputData);

bool PlayingThisAnimation(DisplayData *inputData, const char name[]);

bool objectPlayingAnimation(Object *input);

bool objectPlayingThisAnimation(Object *input, const char name[]);


FuncResult iterateAnimation(DisplayData *inputData, float deltaTime, World *GameWorld);

FuncResult ExecuteAnimationEvents(DisplayData *input, World *GameWorld);


Animation* initialiseNewAnimation(const char animationName[], float frameRate, SpriteSet *inputSet);

int addSoundToAnimation(const char name[], float volume, int channel, Animation *anim);

AnimationFrame* addSpriteToAnimation(const char spriteName[], Animation *inputAnimation, SpriteSet *sourceSet);


AnimationFrame* addSpriteToAnimationWithAttributes(const char spriteName[], Animation *inputAnimation, SpriteSet *sourceSet, float XOffset, float YOffset, float rotation);


int deleteFirstAnimation(SpriteSet *inputSet);


// tile set stuff

int makeNewBackgroundTileMap(TilePlane *input, int gridWidth, int gridHeight);

int loadTileSetBackground(const char *name, int spriteSet, BackgroundData *bg);