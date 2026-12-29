EXPORT void StartTyping(SDL_Window *window, Text *inputTypingText, TextSystem *textSource, TypedInputCallback callback);

EXPORT void StopTyping(SDL_Window *window);

EXPORT void PauseTyping(SDL_Window *window);

EXPORT void ResumeTyping(SDL_Window *window);

EXPORT void UpdateTyping(SDL_Window *window, TypedInput *userInput, World *GameWorld);

EXPORT void InputTyping(const char input[], TypedInput *dest);

void SetCursorPos(void);

void ClearTypedInput(TypedInput *input);


int UpdateUIText(World *GameWorld, Object *UIText);

void adjustTextScale(int prevScreenWidth, int prevScreenHeight, RenderFrame *ScreenData, World *GameWorld);


TextBox* SayText(const char inputPhrase[], const char Portrait[], TextPreset inputPreset, World *GameWorld);				// Equivalent to calling createText and then applyTextPresets

//TextBox* SayTextOption(const char inputPhrase[], const char Portrait[], TextPreset inputPreset, World *GameWorld, int numberOfOptions, ...);

int SayTextAndTriggerEvent(const char inputPhrase[], const char Portrait[], TextPreset inputPreset, World *GameWorld, GameEvent *inputEvent);

TextBox* SayTextOption(const char inputPhrase[], const char Portrait[], TextPreset inputPreset, World *GameWorld);

bool AddTextOption(TextBox *input, const char optionText[], GameEvent *event, World *GameWorld);


int ApplyTextPresets(TextBox *inputText, World *GameWorld);

int insertLineBreaks(char *input, int maxLength);

void removeControlCharacters(TextBox *input, int characterCount);


int updateTextBoxes(World *GameWorld);

int TextInteraction(TextBox *currentText, World *GameWorld);

int handleOptionPrompt(TextBox *inputText, World *GameWorld);

int displayText(TextBox *currentText, World *GameWorld);

int displayNextCharacter(TextBox *inputText, World *GameWorld);

void setTextBoxColor(TextBox *inputText, int *decodedIndex);

int playTextVoice(TextBox *currentText);

Text* placeTextCharacter(TextBox *input, int decodedChar, World *GameWorld);


Text* AddText(const char *textPhrase, float xPos, float yPos, World *GameWorld);

Text* AddTextWithName(const char textPhrase[], const char name[], float xPos, float yPos, World *GameWorld);

Text* getTextWithName(const char name[], TextSystem *system);

Text* AddTextWithFont(const char textPhrase[], float xPos, float yPos, const char *desiredFont, TextSystem *system);


void ModifyText(Text *input, const char newPhrase[]);

void ModifyTextWithName(const char name[], const char newPhrase[], World *GameWorld);

void AttachTextToObject(Text *input, Object *obj);

void AttachTextWithNameToObject(const char name[], Object *input, World *GameWorld);

void MoveText(Text *input, float xPos, float yPos);

void MoveTextWithName(const char name[], float xPos, float yPos, World *GameWorld);

void SetTextTransparency(Text *input, float transparency);

void SetTextWithNameTransparency(const char name[], float transparency, World *GameWorld);

void SetTextColour(Text *input, SDL_Color colour);

void SetTextColourWithName(const char name[], SDL_Color colour, World *GameWorld);

void SetTextWrapWidth(Text *input, int wrapWidth);

void SetTextName(Text *input, const char name[]);

int RemoveTextFromWorld(Text *input, World *GameWorld);

int RemoveText(Text *input, TextSystem *system);

int RemoveTextWithName(const char name[], TextSystem *system);

void RemoveConsoleText(void);



void InitialiseTextSystem(TextSystem *input);

void printTextListinfo(TextSystem *sys, const char name[]);

void RemoveAllTextsFromWorld(World *GameWorld);

void RemoveObjectDebugTexts(void);

void RemoveAttachedTexts(Object *input, World *GameWorld);

void SetAttachedTextsLayer(Object *input, World *GameWorld);



void CloseFont(Font *input, TextSystem *system);

Font* LoadFont(const char *desiredFont, const char *newName, TextSystem *system);

Font* LoadFontWithSize(const char *desiredFont, const char *newName, float pointSize, TextSystem *system);

Font* GetFont(const char *name, TextSystem *system);

void SetFontSize(const char *name, float size, TextSystem *system);


void cleanUpTextSystem(TextSystem *list);

void cleanUpTextData(RenderFrame *ScreenData);



int initialiseTextCharacter(Object *inputCharacter, char charValue, World *GameWorld);

Object* createTextBoxSprite(float xPos, float yPos, const char textBoxName[], World *GameWorld);

Object* createTextBoxPortrait(TextBox *inputText, PortraitPosition position, World *GameWorld);


int mapTextToCharacter(Object *inputText, int characterValue);

float getCharacterSpacing(char input);


int endTextBox(TextBox *text, World *GameWorld);

int deleteTextBox(TextBox *input, CutsceneManager *manager);


TextBox* getCurrentTextBox(CutsceneManager *manager);