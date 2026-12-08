void drawHitboxes(Camera inputCamera, World *GameWorld, SDL_Renderer *Screen);

int renderHitbox(Camera inputCamera, PhysicsBox *inputBox, SDL_Renderer *Screen);

void drawPlayerHitboxes(Camera inputCamera, World *gameWorld, SDL_Renderer *Screen);



void DisplayDebugInfo(Camera renderCamera, World *GameWorld, SDL_Renderer *Screen);


int DisplayObjectDebugInfo(Object *input, int objectNumber, bool goToMouse, Camera renderCamera, World *GameWorld);


Text* addDebugText(const char inputPhrase[], float x, float y, int wrapwidth, DebugTextFormatting format);

bool InitialiseDebugText(Text *input, const char inputPhrase[], float x, float y, int wrapwidth, DebugTextFormatting format);

Text* addDebugTextWithName(const char textPhrase[], const char name[], float xPos, float yPos, int wrapWidth, DebugTextFormatting format);

Text* getDebugTextWithName(const char name[]);

int removeDebugTextWithName(const char name[]);
