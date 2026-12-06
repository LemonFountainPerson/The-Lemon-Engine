int SwitchBackGroundSprite(int spriteID, int desiredSetID, BackgroundData *inputData);

int SwitchBackGroundSpriteByName(const char spriteName[], int desiredSetID, BackgroundData *inputData);


void InitialiseSpriteSetList(SpriteSetList *input);

SpriteSet* getSpriteSet(SpriteSetList *setList, int desiredSetID);

SpriteSet* getSpriteSetFromDisplayData(DisplayData *input, int desiredSetID);

SpriteSet* createNewSpriteSet(SpriteSetList *setList, int desiredSetID);


int loadSpriteFromPath(Sprite *inputSprite, const char inputPath[]);

Sprite* loadSpriteIntoSpriteSet(const char path[], SpriteSet *inputSet, RenderMode renderMode);

Sprite* createSprite(const char path[], RenderMode renderMode);

int removeFileExtension(char input[], const char fileName[], int capacity);



int getSpriteIndex(const char spriteName[], SpriteSet *currentSet);

Sprite* getSprite(const char spriteName[], SpriteSet *currentSet);

int SwitchSprite(int spriteID, int spriteSet, DisplayData *inputData);

int SwitchSpriteByName(const char spriteName[], int spriteSet, DisplayData *inputData);


Sprite* loadObjectSprite(const char spriteName[], SpriteSet *inputSet, RenderMode renderMode);


int deleteSprite(Sprite *input);


int deleteSpriteSet(SpriteSet *inputSet, SpriteSetList *setList);

int deleteAllSpriteSets(SpriteSetList *setList);

int deleteExcessSpriteSets(ObjectManager *ObjectList, int numberToKeep);

