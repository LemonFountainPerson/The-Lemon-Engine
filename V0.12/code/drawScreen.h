// Draws objects from gameWorld to screen 
int drawObjects(Camera inputCamera, World *GameWorld, SDL_Renderer *Screen);

int renderObject(Camera inputCam, Object *inputObject, SDL_Renderer *Screen, World *GameWorld);

int renderTiledSprite(SDL_Renderer *Screen, Camera inputCamera, DisplayData inputData, SDL_FRect *renderBox, TileMap *map);



int CameraControl(World *GameWorld, Camera *inputCamera);

int restrictCameraToBounds(Camera *inputCamera);

void SetCameraSize(Camera *input, int width, int height);

void SetCameraZoom(Camera *input, float zoomX, float zoomY);

void ChangeCameraZoom(Camera *input, float zoomX, float zoomY);

void enableMenuCamera(Camera *input, float xPos, float yPos);

void disableMenuCamera(Camera *input, CameraState camMode);


int renderBackGroundSprite(Camera inputCamera, BackgroundData *WorldBackground, SDL_Renderer *Screen);


int getTileAtPosition(float x, float y, TilePlane *input);


void RenderTextElements(Camera renderCamera, World *GameWorld, SDL_Renderer *Screen);

void RenderText(Text *input, TextSystem *system, Camera inputCamera, SDL_Renderer *Screen);

void RenderTextSystem(TextSystem *system, Camera inputCamera, SDL_Renderer *Screen);



void InitialiseCameraViews(CameraViewList *list);

EXPORT CameraView* addCameraViewToList(float camX, float camY, int camWidth, int camHeight, float viewPosX, float viewPosY, float width, float height, bool useMain, CameraViewList *list);

EXPORT CameraView* addCameraView(float camX, float camY, int camWidth, int camHeight, float viewX, float viewY, float viewWidth, float viewHeight, World *GameWorld);

EXPORT CameraView* addMainCameraView(float viewX, float viewY, float width, float height, World *GameWorld);

EXPORT void attachCameraViewToObject(CameraView *input, Object *attach);

EXPORT CameraView* getCameraView(World *GameWorld, int id);

void printCameraViewInfo(CameraViewList *list);

void removeCameraView(CameraView *input);

void removeAllCameraViewsFromList(CameraViewList *list);

void removeAllCameraViews(World *GameWorld);

void renderCameraViews(Camera mainCam, World *GameWorld, SDL_Renderer *Screen, Layer drawLayer);