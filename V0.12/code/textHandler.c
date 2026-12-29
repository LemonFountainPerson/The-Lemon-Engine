#include "LemonEngine.h"
#include "utf8Decoder.h"


void StartTyping(SDL_Window *window, Text *inputTypingText, TextSystem *textSource, TypedInputCallback callback)
{
	if (TextSettings.Typing)
	{
		return;
	}

	SDL_StartTextInput(window);
	
	ClearTypedInput(&TextSettings.userInput);

	DisableInput(9);

	TextSettings.cursorXPos = 0.0;
	TextSettings.cursorYPos = 0.0;

	TextSettings.Typing = true;
	TextSettings.TypingPaused = false;

	TextSettings.typingCallback = callback;

	if (inputTypingText != NULL && inputTypingText->text != NULL)
	{
		TextSettings.typingText = inputTypingText;
		ModifyText(inputTypingText, "");
		TextSettings.typingTextSource = textSource;
	}
	else
	{
		TextSettings.typingText = NULL;
	}

	return;
}

void StopTyping(SDL_Window *window)
{
	if (!TextSettings.Typing)
	{
		return;
	}

	if (!TextSettings.TypingPaused)
	{
		SDL_StopTextInput(window);
		RestoreInputLevel(9);
	}

	TextSettings.Typing = false;
	TextSettings.cursorXPos = 0.0;
	TextSettings.cursorYPos = 0.0;

	TextSettings.typingCallback = NULL;

	if (TextSettings.typingText != NULL)
	{
		RemoveText(TextSettings.typingText, TextSettings.typingTextSource);
		TextSettings.typingText = NULL;
	}

	TextSettings.typingTextSource = NULL;

	return;
}

void PauseTyping(SDL_Window *window)
{
	if (!TextSettings.Typing || TextSettings.TypingPaused)
	{
		return;
	}

	TextSettings.TypingPaused = true;
	SDL_StopTextInput(window);
	RestoreInputLevel(9);

	return;
}

void ResumeTyping(SDL_Window *window)
{
	if (!TextSettings.Typing || !TextSettings.TypingPaused)
	{
		return;
	}

	TextSettings.TypingPaused = false;
	SDL_StartTextInput(window);
	DisableInput(9);

	return;
}

void UpdateTyping(SDL_Window *window, TypedInput *userInput, World *GameWorld)
{
	if (!TextSettings.Typing || TextSettings.TypingPaused || userInput == NULL)
	{
		return;
	}

	char *string = userInput->string;

	EnableInput(9);

	if (ButtonPressed(LMN_BACKSPACE) && userInput->index > 0)
	{
		AcknowledgeButton(LMN_BACKSPACE);
		userInput->index--;				

		char buffer[TYPED_INPUT_MAX_LEN] = {0};
		if (userInput->index < TYPED_INPUT_MAX_LEN - 1)
		{
			strcpy(buffer, string + userInput->index + 1);
		}
			
		string[userInput->index] = 0;
		strcat(string, buffer);

		if (TextSettings.typingText != NULL)
		{
			ModifyText(TextSettings.typingText, string);
		}

		SetCursorPos();
	}

	// paste
	if (ButtonHeld(LMN_LCONTROL) && ButtonPressed('V'))
	{
		if (SDL_HasClipboardText())
		{
			char *text = SDL_GetClipboardText();
			InputTyping(text, &TextSettings.userInput);

			SDL_free(text);
		}
	}
	// copy
	if (ButtonHeld(LMN_LCONTROL) && ButtonPressed('C'))
	{
		SDL_SetClipboardText(TextSettings.userInput.string);
	}

	if (ButtonPressed(LMN_LEFTARROW))
	{
		AcknowledgeButton(LMN_LEFTARROW);
		userInput->index = clamp(userInput->index - 1, 0, TYPED_INPUT_MAX_LEN);
		SetCursorPos();
	}

	if (ButtonPressed(LMN_RIGHTARROW))
	{
		AcknowledgeButton(LMN_RIGHTARROW);
		userInput->index = clamp(userInput->index + 1, 0, strlen(string));
		SetCursorPos();
	}

	if (ButtonPressed(LMN_TYPING_END))
	{
		AcknowledgeButton(LMN_TYPING_END);
		TypedInputCallback function = TextSettings.typingCallback;
		StopTyping(window);
		if (function != NULL)
		{
			function(userInput, GameWorld);
		}
	}
	
	RestoreInputLevel(9);

	return;
}

void InputTyping(const char input[], TypedInput *dest)
{
	if (input == NULL || dest == NULL)
	{
		return;
	}

	char *output = dest->string;

	output[TYPED_INPUT_MAX_LEN - 1] = '\0';
	int prevLength = strlen(output);
	dest->index = clamp(dest->index, 0, TYPED_INPUT_MAX_LEN - 1);

	if (dest->index >= TYPED_INPUT_MAX_LEN - 1 || prevLength >= TYPED_INPUT_MAX_LEN - 1)
	{
		return;
	}

	char buffer[TYPED_INPUT_MAX_LEN] = {0};

	if (output[dest->index] != '\0')
	{
		strcpy(buffer, output + dest->index);
	}
	
	int bytesAvailable = TYPED_INPUT_MAX_LEN - prevLength - 1;

	int copiedLetters = CopyStringSafe(output + dest->index, input, bytesAvailable);
	StringCat(output, buffer, TYPED_INPUT_MAX_LEN);

	dest->index += copiedLetters;

	if (TextSettings.typingText != NULL)
	{
		ModifyText(TextSettings.typingText, output);
	}

	SetCursorPos();

	return;
}

void SetCursorPos(void)
{
	if (TextSettings.userInput.index < 1)
	{
		TextSettings.cursorXPos = 0.0;
		TextSettings.cursorYPos = 0.0;
		return;
	}

	TTF_Font *font = NULL;


	int wrapWidth = 0;

	Text *typingText = TextSettings.typingText;

	if (typingText == NULL)
	{
		Font *debugfont = GetFont("DebugFont", &DebugSettings.DebugTexts);
		if (debugfont != NULL)
		{
			font = debugfont->font;
		}
		return;
	}
	else
	{
		font = typingText->usedFont->font;

		TTF_GetTextWrapWidth(typingText->text, &wrapWidth);
	}
	
	if (font == NULL)
	{
		return;
	}
	

	int width = 0;
	char *inputString = TextSettings.userInput.string;
	int index = TextSettings.userInput.index;

	if (wrapWidth > 0)
	{
		int height = 0;

		TTF_GetStringSizeWrapped(font, inputString, index, wrapWidth, &width, &height);

		int lineHeight = TTF_GetFontHeight(font);

		TTF_SubString lastLine = {0};
		TTF_GetTextSubStringForLine(typingText->text, (height / lineHeight) - 1, &lastLine);

		TTF_GetStringSize(font, inputString + lastLine.offset, index - lastLine.offset, &width, NULL);
		TextSettings.cursorYPos = (float)(height - lineHeight);
	}
	else
	{
		TTF_GetStringSize(font, inputString, index, &width, NULL);

		TextSettings.cursorYPos = 0.0;
	}

	TextSettings.cursorXPos = (float)width;

    return;
}

void ClearTypedInput(TypedInput *input)
{
	if (input == NULL)
	{
		return;
	}

	memset(input->string, 0, TYPED_INPUT_MAX_LEN);
	input->index = 0;

	return;
}


int InitialiseUIText(Object *UIText, World *GameWorld)
{
	if (GameWorld == NULL || UIText == NULL)
	{
		return MISSING_DATA;
	}

	setDisplayLayer(UIText, HUD);
	setCollideLayer(UIText, HUD);
	UIText->reserved |= RFLAG_CUTSCENE_IMMUNITY; // mark this object as immune to being frozen during cutscenes

	switch(getSubType(UIText))
	{
	case TEXT_OPTION_CURSOR:
		UIText->arg2 = -1;
		initialiseTextCharacter(UIText, '>', GameWorld);
		SwitchSpriteByName("TextCursor", 0, getDisplay(UIText));
		break;

	case TEXT_CHARACTER:
		initialiseTextCharacter(UIText, UIText->arg2, GameWorld);
		break;

	default:
		break;
	}

	return LEMON_SUCCESS;
}


int UpdateUIText(World *GameWorld, Object *UIText)
{
	if (GameWorld == NULL || UIText == NULL)
	{
		return MISSING_DATA;
	}

	return LEMON_SUCCESS;
}


void adjustTextScale(int prevScreenWidth, int prevScreenHeight, RenderFrame *ScreenData, World *GameWorld)
{
	if (prevScreenWidth == ScreenData->screenWidth && prevScreenHeight == ScreenData->screenHeight)
	{
		return;
	}

	if (prevScreenWidth < 1 || prevScreenHeight < 1 || GameWorld == NULL)
	{
		// just in case to avoid division by zero
		return;
	}

	//float differenceValueX = (float)ScreenData->screenWidth / (float)prevScreenWidth;
	float differenceValueY = (float)ScreenData->screenHeight / (float)prevScreenHeight;

	ScreenData->TextXRatio = (float)ScreenData->screenWidth/(float)ScreenData->HUDWidth;
	ScreenData->TextYRatio = (float)ScreenData->screenHeight/(float)ScreenData->HUDHeight;

	
	Font *fontList = GameWorld->TextSystem.fonts;
	float oldSize = 0;

	for (int i = 0; i < MAX_LOADED_FONTS; i++)
	{
		if (fontList[i].font != NULL)
		{
			oldSize = TTF_GetFontSize(fontList[i].font);
			TTF_SetFontSize(fontList[i].font, oldSize * differenceValueY);
		}
	}

	fontList = DebugSettings.DebugTexts.fonts;

	for (int i = 0; i < MAX_LOADED_FONTS; i++)
	{
		if (fontList[i].font != NULL)
		{
			oldSize = TTF_GetFontSize(fontList[i].font);
			TTF_SetFontSize(fontList[i].font, oldSize * differenceValueY);
		}
	}

	return;
}



TextBox* SayText(const char inputPhrase[], const char Portrait[], TextPreset preset, World *GameWorld)
{
	if (GameWorld == NULL || inputPhrase == NULL)
	{
		return NULL;
	}

	SceneAction *newAction = createSceneAction(SCENE_SAY_TEXT, &GameWorld->SceneManager);

	if (newAction == NULL)
	{
		return NULL;
	}

	// get Text Box within scene action
	TextBox *newText = &newAction->ActionData.sceneText;

	memset(newText->textPhrase, 0, MAX_TEXT_LENGTH);
	CopyString(newText->textPhrase, inputPhrase, MAX_TEXT_LENGTH);

	newText->Portrait[0] = '\0';
	if (Portrait != NULL)
	{
		CopyString(newText->Portrait, Portrait, SPRITE_NAME_LENGTH);
	}
	
	memset(newText->voice, 0, MAX_LEN);

	ClearObjectReference(&newText->Box);
	memset(&newText->textTypeData, 0, sizeof(TextTypeData));
	newText->textTypeSetting = TEXTBOX_REGULAR_TEXT;

	newText->preset = preset;

	newText->boxStartPosX = 0;
	newText->boxStartPosY = 0;
	newText->currentXPos = 0;
	newText->currentYPos = 0;
	newText->boxOffsetX = 0;
	newText->boxOffsetY = 0;
	newText->textLengthSize = 0;
	newText->currentIndex = 0;
	newText->textTimer = 0;
	newText->textDelayTime = 0;
	newText->LineSpacing = 50;
	newText->TextSize = TextSettings.defaultTextPointSize;	

	memset(newText->font, 0, FONT_FILE_NAME_MAX);
	newText->Skippable = true;
	newText->voiceMode = VOICE_EACH_CHARACTER;

	newText->color.r = 255;
	newText->color.b = 255;
	newText->color.g = 255;
	newText->color.a = 255;
	newText->defaultColor = newText->color;

	return newText;
}


void disableProvidedGameEvents(va_list *args, int numberOfOptions, World *GameWorld)
{
	GameEvent *eventTrigger;

	for (int i = 0; i < numberOfOptions; i++)
    {
    	va_arg(*args, char*);

    	eventTrigger = va_arg(*args, GameEvent*);

    	if (eventTrigger != NULL)
    	{
			cancelEvent(eventTrigger, GameWorld);	
	    }
    }

    return;
}

// TextBox* SayTextOption(const char inputPhrase[], const char Portrait[], TextPreset inputPreset, World *GameWorld, int numberOfOptions, ...)
// {
// 	if (inputPhrase == NULL || numberOfOptions < 1 || numberOfOptions > MAX_TEXT_OPTIONS)
// 	{
// 		return NULL;
// 	}

// 	TextBox *newText = SayText(inputPhrase, Portrait, inputPreset, GameWorld);

// 	va_list args;
//     va_start(args, numberOfOptions);

//     if (newText == NULL)
// 	{
// 		disableProvidedGameEvents(&args, numberOfOptions, GameWorld);

//     	return NULL;
//     }

//     GameEvent *eventTrigger;
//     TextOptionPrompt optionData = {0};	// temp location for arguments
//     optionData.numberOfOptions = numberOfOptions;
//     optionData.optionTriggers = malloc(sizeof(GameEvent) * numberOfOptions);

//     if (optionData.optionTriggers == NULL)
// 	{
// 		disableProvidedGameEvents(&args, numberOfOptions, GameWorld);

//     	return NULL;
//     }

//     for (int i = 0; i < numberOfOptions; i++)
//     {
//     	strcpy(optionData.optionNames[i], va_arg(args, char*));

//     	eventTrigger = va_arg(args, GameEvent*);

//     	if (eventTrigger != NULL)
//     	{
// 			removeEventToTriggerLater(eventTrigger, &optionData.optionTriggers[i], GameWorld);	
// 	    }
// 	    else
// 	    {
// 	    	memset(&optionData.optionTriggers[i], 0, sizeof(GameEvent));
// 	    	optionData.optionTriggers[i].EventID = NO_EVENT;
// 	    }
//     }

//     va_end(args);


// 	newText->textTypeSetting = TEXTBOX_OPTION_PROMPT;
// 	optionData.setUpComplete = false;	// initialising to 0 already sets this, but just in case

// 	memcpy(&newText->textTypeData.OptionPrompt, &optionData, sizeof(TextOptionPrompt));
	

// 	return newText;
// }


TextBox* SayTextOption(const char inputPhrase[], const char Portrait[], TextPreset inputPreset, World *GameWorld)
{
	TextBox *newText = SayText(inputPhrase, Portrait, inputPreset, GameWorld);

	if (newText == NULL)
	{
		return NULL;
	}

	newText->textTypeSetting = TEXTBOX_OPTION_PROMPT;

	newText->textTypeData.OptionPrompt.setUpComplete = false;
	newText->textTypeData.OptionPrompt.numberOfOptions = 0;
	newText->textTypeData.OptionPrompt.optionTriggers = NULL;
	

	return newText;
}

bool AddTextOption(TextBox *input, const char optionText[], GameEvent *event, World *GameWorld)
{
	if (input == NULL || input->textTypeSetting != TEXTBOX_OPTION_PROMPT || input->textTypeData.OptionPrompt.numberOfOptions >= MAX_TEXT_OPTIONS)
	{
		cancelEvent(event, GameWorld);
		return false;
	}

	TextOptionPrompt *optionData = &input->textTypeData.OptionPrompt;
	int index = optionData->numberOfOptions;

	GameEvent *list = realloc(optionData->optionTriggers, sizeof(GameEvent) * (index + 1));
	if (list == NULL)
	{
		cancelEvent(event, GameWorld);
		return false;
	}

	optionData->optionTriggers = list;
	optionData->numberOfOptions++;
	removeEventToTriggerLater(event, &list[index], GameWorld);	
	CopyString(optionData->optionNames[index], optionText, OPTION_TEXT_MAX_LEN);

	return true;
}

int SayTextAndTriggerEvent(const char inputPhrase[], const char Portrait[], TextPreset inputPreset, World *GameWorld, GameEvent *inputEvent)
{
	if (inputEvent == NULL || GameWorld == NULL)
	{
		return MISSING_DATA;
	}

	TextBox *newText = SayText(inputPhrase, Portrait, inputPreset, GameWorld);

	if (newText == NULL)
	{
		cancelEvent(inputEvent, GameWorld);
		return LEMON_ERROR;
	}

	newText->textTypeData.TriggerEvent = malloc(sizeof(GameEvent));
	if (newText->textTypeData.TriggerEvent == NULL)
	{
		cancelEvent(inputEvent, GameWorld);
		return LEMON_ERROR;
	}

	newText->textTypeSetting = TEXTBOX_TRIGGER_EVENT;

	removeEventToTriggerLater(inputEvent, newText->textTypeData.TriggerEvent, GameWorld);

	return LEMON_SUCCESS;
}


int ApplyTextPresets(TextBox *inputText, World *GameWorld)
{
	if (inputText == NULL)
	{
		return MISSING_DATA;
	}

	float topTextLocation = (float)(ScreenData.HUDHeight / 2) - 360;
	float bottomTextLocation = 40 - (float)(ScreenData.HUDHeight / 2);
	
	// Default settings
	inputText->boxStartPosX = -600;
	inputText->boxStartPosY = bottomTextLocation;

	inputText->boxOffsetX = 30;
	inputText->boxOffsetY = 240;
	inputText->textLengthSize = 1150;
	inputText->textDelayTime = 3;
	inputText->LineSpacing = SPACE_BETWEEN_TEXT;

	inputText->TextSize = TextSettings.defaultTextPointSize;

	char TextBoxSprite[MAX_LEN] = "TextBox_BasicFade";
	PortraitPosition PortraitPos = PORTRAIT_INSIDE_BOX_LEFT;

	if (!OBJECT_BASED_TEXT_BOXES)
	{
		strcpy(inputText->font, DEFAULT_FONT);
	}
	else
	{
		strcpy(inputText->font, "Pixel_White");
	}


	switch (inputText->preset)
	{
		case BLUE_FADE:
		inputText->color.r = 140;
		inputText->color.g = 216;
		inputText->color.b = 255;
		break;

		case COMIC_TEXT:
		strcpy(inputText->font, "ComicSans");
		break;

		case COMIC_TOP:
		strcpy(inputText->font, "ComicSans");
		inputText->currentYPos = topTextLocation;
		break;

		case PLAINTEXT_BOTTOM:
		strcpy(inputText->voice, "Voices/Text_snd");
		memset(TextBoxSprite, 0, MAX_LEN);
		break;

		case PLAINTEXT_TOP:
		inputText->currentYPos = topTextLocation;
		strcpy(inputText->voice, "Voices/Text_snd");
		memset(TextBoxSprite, 0, MAX_LEN);
		break;

		case BLACK_TOP:
		strcpy(TextBoxSprite, "TextBox_White");
		inputText->currentYPos = topTextLocation;
		inputText->color.r = 0;
		inputText->color.g = 0;
		inputText->color.b = 0;
		strcpy(inputText->voice, "Voices/Text_snd");
		break;

		case BLACK_TEXT:
		strcpy(TextBoxSprite, "TextBox_White");
		inputText->color.r = 0;
		inputText->color.g = 0;
		inputText->color.b = 0;
		strcpy(inputText->voice, "Voices/Text_snd");
		break;

		case BASIC_TEXT:
		strcpy(inputText->voice, "Voices/Text_snd");
		break;

		case BASIC_TOP:
		inputText->currentYPos = topTextLocation;
		strcpy(inputText->voice, "Voices/Text_snd");
		break;

		case BASIC_FAST:
		strcpy(inputText->voice, "Voices/Text_snd");
		inputText->textDelayTime = 1;
		break;

		case BASIC_FLIP:
		strcpy(inputText->voice, "Voices/Text_snd");
		PortraitPos = PORTRAIT_INSIDE_BOX_RIGHT;
		break;

		case BASIC_TOP_FLIP:
		inputText->currentYPos = topTextLocation;
		strcpy(inputText->voice, "Voices/Text_snd");
		PortraitPos = PORTRAIT_INSIDE_BOX_RIGHT;
		break;

		case SILENT_TOP:
		inputText->currentYPos = topTextLocation;
		break;

		default:
		break;
	}

	inputText->defaultColor = inputText->color;
	Object *Box = createTextBoxSprite(inputText->boxStartPosX, inputText->boxStartPosY, TextBoxSprite, GameWorld);

	if (Box == NULL)
	{
		return LEMON_ERROR;
	}

	SetObjectReference(&inputText->Box, Box);

	if (!OBJECT_BASED_TEXT_BOXES)
	{
		LoadFontWithSize(inputText->font, inputText->font, inputText->TextSize * ((float)ScreenData.screenHeight / (float)ScreenData.HUDHeight), &GameWorld->TextSystem);
	}

	// Create portrait
	if (inputText->Portrait[0] > 32 && !StringEquals(inputText->Portrait, "NO_PORTRAIT"))
	{
		createTextBoxPortrait(inputText, PortraitPos, GameWorld);
	}

	if (GameWorld->SceneManager.CurrentCutscene[0] == '\0')
	{
		GameWorld->GameState = CUTSCENE;
	}
	
	return LEMON_SUCCESS;
}


int insertLineBreaks(char *input, int maxLength)
{
	if (input == NULL || input[0] == 0 || !OBJECT_BASED_TEXT_BOXES)
	{
		return MISSING_DATA;
	}

	char decoded = 0;
	int distance = 0;
	int lastSpace = -1;
	int Index = 0;
	int length = strlen(input);

	while (Index < length)
	{
		decoded = utf8_decode_next(input, Index, length);

		distance += getCharacterSpacing(decoded);
		
		if (decoded == '\n')
		{
			distance = 0;
		}
		else if (decoded <= ' ')
		{
			lastSpace = Index;
		}

		Index = utf8_getIndex();

		if (distance > maxLength)
		{
			distance = 0;
			if (lastSpace >= 1)
			{
				input[lastSpace] = '\n';
				Index = lastSpace + 1;
			}
		}
	}


	return LEMON_SUCCESS;
}

void removeControlCharacters(TextBox *input, int characterCount)
{
	const char *string = input->textPhrase;
	int index = 0;
	if (characterCount >= MAX_TEXT_LENGTH)
	{
		characterCount = MAX_TEXT_LENGTH;
	}

	while (index < characterCount)
	{
		for (int i = index; i < MAX_TEXT_LENGTH - 1 && string[i] != '\n' && string[i] < 32; i++)
		{
			index++;
			input->currentIndex++;
		}

		index++;
	}

	return;
}


// Play the text at the first slot in the linked list, then delete and shift everything up when done with that textbox
int displayText(TextBox *currentText, World *GameWorld)
{
	if (currentText == NULL)
	{
		return MISSING_DATA;
	}

	int response = LEMON_SUCCESS;

	// Skip text animation if skip button is held
	if (ButtonHeld(LMN_TEXT_SKIP) && currentText->Skippable == true)
	{
		while (currentText->currentIndex >= 0 && response == LEMON_SUCCESS)
		{
			response = displayNextCharacter(currentText, GameWorld);
		}
	}
	else
	{
		currentText->textTimer++;

		if (currentText->textTimer < currentText->textDelayTime && currentText->currentIndex != 0)
		{
			return ACTION_DISABLED;
		}

		currentText->textTimer = 0;

		response = displayNextCharacter(currentText, GameWorld);
	}

	if (response != LEMON_SUCCESS)
	{
		return response;
	}

	playTextVoice(currentText);

	return LEMON_SUCCESS;
}

int displayNextCharacter(TextBox *inputText, World *GameWorld)
{
	if (inputText == NULL || inputText->currentIndex < 0)
	{
		return MISSING_DATA;
	}

	if (inputText->Box.obj == NULL)
	{
		ApplyTextPresets(inputText, GameWorld);

		if (inputText->Box.obj == NULL)
		{
			endTextBox(inputText, GameWorld);
			return LEMON_ERROR;
		}

		insertLineBreaks(inputText->textPhrase, inputText->textLengthSize - (int)inputText->TextSize);

		inputText->currentXPos = inputText->boxOffsetX;
		inputText->currentYPos = inputText->boxOffsetY;
	}

	int decodedIndex = inputText->currentIndex;
	int decodedChar = utf8_decode_next(inputText->textPhrase, decodedIndex, MAX_TEXT_LENGTH);
	inputText->currentIndex = utf8_getIndex();

	// Finished creating text
	if (decodedChar == '\0' || inputText->currentIndex >= MAX_TEXT_LENGTH || ObjectDeleted(inputText->Box))
	{
		inputText->currentIndex = -1;

		return EXECUTION_UNNECESSARY;
	}

	switch(decodedChar)
	{
		// '^N' indicates a waiting period of N ticks
		case '^':
		{
			char count[5] = {0};
			const char *string = inputText->textPhrase;

			decodedIndex++;
			int i = 0;
			while (decodedIndex < MAX_TEXT_LENGTH && i < 4 && inRange(string[decodedIndex], '0', '9'))
			{
				count[i] = string[decodedIndex];
				decodedIndex++;
				i++;
			}
			
			inputText->currentIndex = decodedIndex;
			inputText->textTimer = -atoi(count);
			
			return EXECUTION_UNNECESSARY;
		} break;

		case '<':
		{
			setTextBoxColor(inputText, &decodedIndex);
		} break;

		case '.':
		case '?':
		{
			inputText->textTimer = -12;
		} break;

		case ':':
		case ';':
		case ',':
		case '!':
		{
			inputText->textTimer = -8;
		} break;

		default:
		break;
	}

	// Spawn next character		
	if (inputText->currentXPos - inputText->boxOffsetX + inputText->TextSize > inputText->textLengthSize || decodedChar == '\n')
	{
		inputText->currentXPos = inputText->boxOffsetX;
		inputText->currentYPos -= inputText->LineSpacing + inputText->TextSize;
	}

	if (!OBJECT_BASED_TEXT_BOXES)
	{
		placeTextCharacter(inputText, decodedIndex, GameWorld);
	}
	else
	{
		AddObject(GameWorld, UI_TEXT, inputText->currentXPos, inputText->currentYPos, TEXT_CHARACTER, decodedChar, 0);

		inputText->currentXPos += getCharacterSpacing(decodedChar);
	}

	
	return LEMON_SUCCESS;
}


void setTextBoxColor(TextBox *inputText, int *decodedIndex)
{
	int index = *decodedIndex + 1;
	const char *string = inputText->textPhrase;

	if (index >= MAX_TEXT_LENGTH || !inRange(string[index], 'A', 'Z'))
	{
		return;
	}

	char color[16] = {0};

	int i = 0;
	while (index < MAX_TEXT_LENGTH && string[index] != '>' && i < 15)
	{
		color[i] = string[index];
		index++;
		i++;
	}

	if (index < MAX_TEXT_LENGTH && string[index] == '>')
	{
		index++;
	}

	if (!OBJECT_BASED_TEXT_BOXES)
	{
		if (strcmp(color, "DEFAULT") == 0 || strcmp(color, "DEF") == 0)
		{
			inputText->color = inputText->defaultColor;
		}
		else if (strcmp(color, "PINK") == 0 || strcmp(color, "PNK") == 0)
		{
			inputText->color.r = 255;
			inputText->color.g = 130;
			inputText->color.b = 130;
		}
		else if (strcmp(color, "WHITE") == 0 || strcmp(color, "WHT") == 0)
		{
			inputText->color.r = 255;
			inputText->color.g = 255;
			inputText->color.b = 255;
		}
		else if (strcmp(color, "BLACK") == 0 || strcmp(color, "BLK") == 0)
		{
			inputText->color.r = 0;
			inputText->color.g = 0;
			inputText->color.b = 0;
		}
		else if (strcmp(color, "RED") == 0)
		{
			inputText->color.r = 255;
			inputText->color.g = 64;
			inputText->color.b = 64;
		}
		else if (strcmp(color, "GREEN") == 0 || strcmp(color, "GRN") == 0)
		{
			inputText->color.r = 30;
			inputText->color.g = 255;
			inputText->color.b = 30;
		}
		else if (strcmp(color, "BLUE") == 0 || strcmp(color, "BLU") == 0)
		{
			inputText->color.r = 30;
			inputText->color.g = 144;
			inputText->color.b = 255;
		}
		else if (strcmp(color, "ORANGE") == 0 || strcmp(color, "ORA") == 0)
		{
			inputText->color.r = 255;
			inputText->color.g = 165;
			inputText->color.b = 0;
		}
		else if (strcmp(color, "YELLOW") == 0 || strcmp(color, "YLW") == 0)
		{
			inputText->color.r = 255;
			inputText->color.g = 255;
			inputText->color.b = 42;
		}
		else if (strcmp(color, "CYAN") == 0 || strcmp(color, "CYA") == 0)
		{
			inputText->color.r = 0;
			inputText->color.g = 255;
			inputText->color.b = 255;
		}
		else if (strcmp(color, "PURPLE") == 0 || strcmp(color, "PUR") == 0)
		{
			inputText->color.r = 200;
			inputText->color.g = 32;
			inputText->color.b = 200;
		}
		else if (strcmp(color, "VIOLET") == 0 || strcmp(color, "VIO") == 0)
		{
			inputText->color.r = 127;
			inputText->color.g = 0;
			inputText->color.b = 255;
		}
		else
		{
			return;
		}
	}

	*decodedIndex = index;
	utf8_decode_next(inputText->textPhrase, index, MAX_TEXT_LENGTH);
	inputText->currentIndex = utf8_getIndex();

	return;
}


int playTextVoice(TextBox *currentText)
{
	if (currentText == NULL)
	{
		return MISSING_DATA;
	}

	if (currentText->voice[0] > 32)
	{
		PlaySound(currentText->voice, SPEECH, 1.0);

		if (currentText->voiceMode == VOICE_ONCE)
		{
			currentText->voice[0] = 0;
		}
	}

	return LEMON_SUCCESS;
}


int TextInteraction(TextBox *currentText, World *GameWorld)
{
	if (currentText == NULL)
	{
		return MISSING_DATA;
	}
	 
	switch (currentText->textTypeSetting)
	{
		case TEXTBOX_OPTION_PROMPT:
			handleOptionPrompt(currentText, GameWorld);
		break;

		default:
			if (ButtonPressed(LMN_TEXT_CONFIRM) || ButtonPressed(MOUSE_LEFT))
			{
				endTextBox(currentText, GameWorld);
			}
		break;
	}


	return LEMON_SUCCESS;
}

int handleOptionPrompt(TextBox *inputText, World *GameWorld)
{
	if (ObjectDeleted(inputText->Box))
	{
		return MISSING_DATA;
	}

	TextOptionPrompt *optionData = &inputText->textTypeData.OptionPrompt;

	if (!optionData->setUpComplete)
	{
		if (optionData->numberOfOptions < 1)
		{
			inputText->textTypeSetting = TEXTBOX_REGULAR_TEXT;
			return ACTION_DISABLED;
		}

		if (inputText->textPhrase[0] != '\0')
		{
			inputText->currentYPos -= inputText->LineSpacing + inputText->TextSize;
		}

		if (optionData->SelectedOption > 0)
		{
			SwapStrings(inputText->textPhrase, optionData->optionNames[optionData->SelectedOption - 1], OPTION_TEXT_MAX_LEN);
		}

		SwapStrings(inputText->textPhrase, optionData->optionNames[optionData->SelectedOption], OPTION_TEXT_MAX_LEN);

		inputText->currentIndex = 0;

		inputText->currentXPos = inputText->boxOffsetX + (inputText->TextSize + SPACE_BETWEEN_TEXT);
		optionData->OptionYPositions[optionData->SelectedOption] = inputText->currentYPos;
		optionData->SelectedOption++;

		if (optionData->SelectedOption >= optionData->numberOfOptions)
		{
			optionData->setUpComplete = true;
			optionData->SelectedOption = 0;
		}

		return LEMON_SUCCESS;
	}

	if (ButtonPressed(LMN_UP))
	{
		optionData->SelectedOption = clamp(optionData->SelectedOption - 1, 0, optionData->numberOfOptions - 1);
	}

	if (ButtonPressed(LMN_DOWN))
	{
		optionData->SelectedOption = clamp(optionData->SelectedOption + 1, 0, optionData->numberOfOptions - 1);
	}

	bool selectOption = ButtonPressed(LMN_TEXT_CONFIRM);


	// detect mouse input
	Object *Box = inputText->Box.obj;
	PhysicsBox *boxRect = getBox(Box);
	float *optionY = optionData->OptionYPositions;
	float xSize = 600;
	float ySize = 50;
	float xPos = inputText->boxOffsetX + boxRect->xPos;
	float yPos;
	float mouseX = getMouseX();
	float mouseY = getMouseY();
	int numOptions = optionData->numberOfOptions;
	
	int i = 0;
	while (i < numOptions)
	{
		yPos = optionY[i] + boxRect->yPos;

		if (mouseX < xPos + xSize && mouseX > xPos && mouseY > yPos && mouseY < yPos + ySize)
		{
			optionData->SelectedOption = i;
			numOptions = 0;
		}
		else
		{
			i++;
		}
	}

	if (i >= optionData->numberOfOptions && ButtonPressed(MOUSE_LEFT))
	{
		selectOption = false;
	}

	xPos = inputText->boxOffsetX;
	yPos = optionY[optionData->SelectedOption];

	if (inputText->currentIndex == -1)
	{
		optionData->cursor = AddObjectWithParent(GameWorld, Box, UI_TEXT, xPos, yPos, TEXT_OPTION_CURSOR, -1, 0);
		inputText->currentIndex = -2;
		return LEMON_SUCCESS;
	}
	
	// Move cursor if mouse is over a new option
	Object *cursor = optionData->cursor;

	if (cursor != NULL && cursor->arg2 != optionData->SelectedOption)
	{
		PhysicsBox *cursorBox = getBox(cursor);
		cursorBox->parentYOffset = yPos - (boxRect->ySize / 2) + (inputText->TextSize / 2);

		cursor->arg2 = optionData->SelectedOption;
		playTextVoice(inputText);
	}
	


	if (selectOption || optionData->numberOfOptions < 1)
	{
		AcknowledgeHeldButtons();
		endTextBox(inputText, GameWorld);
	}

	return LEMON_SUCCESS;
}

Text* placeTextCharacter(TextBox *input, int decodedIndex, World *GameWorld)
{
	if (input == NULL || GameWorld == NULL)
	{
		return NULL;
	}

	// a subset of the string is used to handle UTF-8 characters
	float yRatio = (float)ScreenData.screenHeight / (float)ScreenData.HUDHeight;
	char subset[MAX_TEXT_LENGTH] = {0};
	int length = input->currentIndex - decodedIndex;
	memcpy(subset, input->textPhrase + decodedIndex, length);

	if (subset[0] < 32)
	{
		return NULL;
	}

	TextSystem *system = &GameWorld->TextSystem;

	Text *newText = AddTextWithFont(subset, input->currentXPos * yRatio, input->currentYPos * yRatio, input->font, system);

	if (newText == NULL)
	{
		return NULL;
	}

	// move position for next character
	int width = 0;
	TTF_GetTextSize(newText->text, &width, NULL);
	input->currentXPos += width / yRatio;

	if (subset[0] == ' ')
	{
		RemoveText(newText, system);
		return NULL;
	}

	AttachTextToObject(newText, input->Box.obj);
	SetTextColour(newText, input->color);

    return newText;
}


Text* AddText(const char textPhrase[], float xPos, float yPos, World *GameWorld)
{
	return AddTextWithFont(textPhrase, xPos, yPos, NULL, &GameWorld->TextSystem);
}

Text* AddTextWithName(const char textPhrase[], const char name[], float xPos, float yPos, World *GameWorld)
{
	if (GameWorld == NULL)
	{
		return NULL;
	}

	// If this name has already been used, do not allow it to be used again
	Text* text = getTextWithName(name, &GameWorld->TextSystem);
	if (text != NULL)	
	{
		return NULL;
	}

	text = AddTextWithFont(textPhrase, xPos, yPos, NULL, &GameWorld->TextSystem);

	SetTextName(text, name);

	return text;
}

Text* getTextWithName(const char name[], TextSystem *system)
{
	if (system == NULL || name[0] == '\0')
	{
		return NULL;
	}

	Text *list = system->texts;

	for (int i = 0; i < MAX_TEXTS; i++)
	{
		if (list[i].text != NULL && list[i].name[0] != '\0' && strcmp(name, list[i].name) == 0)
		{
			return &list[i];
		}
	}

	return NULL;
}

Text* AddTextWithFont(const char textPhrase[], float xPos, float yPos, const char *desiredFont, TextSystem *system)
{
	if (system == NULL)
	{
		return NULL;
	}

	Text *TextArray = system->texts;

	Text *newText = NULL;

	//  find an available slot
	int index = 0;
	while (index < MAX_TEXTS && newText == NULL)
	{
		if (TextArray[index].text == NULL)
		{
			newText = &TextArray[index];
		}

		index++;
	}

	if (newText == NULL)
	{
		return NULL;
	}

	// get or create new font
	Font *renderFont;

	if (desiredFont == NULL || desiredFont[0] == '\0')
	{
		renderFont = LoadFont(TextSettings.defaultFont, "DefaultFont", system);
		if (renderFont != NULL)
		{
			renderFont->deleteWhenUnused = false;
		}
	}
	else
	{
		renderFont = LoadFont(desiredFont, desiredFont, system);
	}

	if (renderFont == NULL)
	{
		return NULL;
	}
	

    if (newText->text == NULL)
    {
    	newText->text = TTF_CreateText(ScreenData.textEngine, renderFont->font, textPhrase, 0);
    }
	else // text object already present, no need to delete, just reset font and text
	{
    	TTF_SetTextFont(newText->text, renderFont->font);
    	TTF_SetTextString(newText->text, textPhrase, 0);
    	TTF_SetTextColor(newText->text, 255, 255, 255, 255);	// default colour is white
    	TTF_SetTextWrapWidth(newText->text, 0);
    }

    if (newText->text == NULL)
    {
    	return NULL;
    }

    int height = 0;
    TTF_GetTextSize(newText->text, NULL, &height);
    newText->xPos = xPos;
    newText->yPos = yPos + height;

    ClearObjectReference(&newText->attachedObject);
    newText->usedFont = renderFont;
    newText->name[0] = '\0';

    renderFont->textCount++;
    system->textCount++;

    return newText;
}	


void ModifyText(Text *input, const char newPhrase[])
{
	if (newPhrase == NULL || input == NULL)
	{
		return;
	}

	if (input->text != NULL)
	{
		TTF_SetTextString(input->text, newPhrase, 0);
	}

	return;
}

void ModifyTextWithName(const char name[], const char newPhrase[], World *GameWorld)
{
	if (newPhrase == NULL)
	{
		return;
	}

	Text *found = getTextWithName(name, &GameWorld->TextSystem);

	if (found == NULL)
	{
		return;
	}

	TTF_SetTextString(found->text, newPhrase, 0);
	
	return;
}

void AttachTextToObject(Text *input, Object *obj)
{
	if (input == NULL || obj == NULL)
	{
		return;
	}

	SetObjectReference(&input->attachedObject, obj);

	input->CameraRelative = (getDisplayLayer(obj) != HUD);

	return;
}

void AttachTextWithNameToObject(const char name[], Object *input, World *GameWorld)
{
	if (input == NULL || name == NULL || GameWorld == NULL)
	{
		return;
	}

	Text *list = GameWorld->TextSystem.texts;
	
	for (int i = 0; i < MAX_TEXTS; i++)
	{
		if (strcmp(name, list[i].name) == 0)
		{
			SetObjectReference(&list[i].attachedObject, input);

			list[i].CameraRelative = (getDisplayLayer(input) != HUD);

			return;
		}
	}

	return;
}

void MoveText(Text *input, float xPos, float yPos)
{
	if (input == NULL)
	{
		return;
	}

	if (input->text != NULL)
	{
		int height = 0;
		TTF_GetTextSize(input->text, NULL, &height);
		input->xPos = xPos;
		input->yPos = yPos + height;
	}

	return;
}

void MoveTextWithName(const char name[], float xPos, float yPos, World *GameWorld)
{
	Text *found = getTextWithName(name, &GameWorld->TextSystem);

	if (found == NULL)
	{
		return;
	}

	found->xPos = xPos;
	found->yPos = yPos;

	return;
}


void SetTextColour(Text *input, SDL_Color colour)
{
	if (input == NULL || input->text == NULL)
	{
		return;
	}

	TTF_SetTextColor(input->text, colour.r, colour.g, colour.b, colour.a);
	
	return;
}

void SetTextColourWithName(const char name[], SDL_Color colour, World *GameWorld)
{
	Text *found = getTextWithName(name, &GameWorld->TextSystem);

	if (found == NULL)
	{
		return;
	}

	TTF_SetTextColor(found->text, colour.r, colour.g, colour.b, colour.a);			

	return;
}

void SetTextTransparency(Text *input, float transparency)
{
	if (input == NULL || input->text == NULL)
	{
		return;
	}

	SDL_Color color = {0};
	TTF_GetTextColor(input->text, &color.r, &color.g, &color.b, &color.a);
	color.a = (Uint8)((1.0 - fClamp(transparency, 0.0, 1.0)) * 255.0);

	TTF_SetTextColor(input->text, color.r, color.g, color.b, color.a);
	
	return;
}

void SetTextWithNameTransparency(const char name[], float transparency, World *GameWorld)
{
	Text *found = getTextWithName(name, &GameWorld->TextSystem);

	SetTextTransparency(found, transparency);

	return;
}

void SetTextWrapWidth(Text *input, int wrapWidth)
{
	if (input == NULL || input->text == NULL)
	{
		return;
	}

	TTF_SetTextWrapWidth(input->text, wrapWidth);
	
	return;
}

void SetTextName(Text *input, const char name[])
{
	if (input != NULL && input->text != NULL)
	{
		CopyStringSafe(input->name, name, TEXT_NAME_MAX_LEN);
	}
	
	return;
}

void InitialiseTextSystem(TextSystem *input)
{
	Text *textList = input->texts;
	input->textCount = 0;

	for (int i = 0; i < MAX_TEXTS; i++)
	{
		textList[i].text = NULL;
		textList[i].usedFont = NULL;
		memset(textList[i].name, 0, TEXT_NAME_MAX_LEN);
		ClearObjectReference(&textList[i].attachedObject);
	}

	Font *fontList = input->fonts;
	input->fontCount = 0;

	for (int i = 0; i < MAX_LOADED_FONTS; i++)
	{
		fontList[i].font = NULL;
		memset(fontList[i].name, 0, FONT_FILE_NAME_MAX);
	}

	return;
}


void printTextListinfo(TextSystem *sys, const char name[])
{
	putConsole("\n%s: ", name);
	char buffer[MAX_LEN + TEXT_NAME_MAX_LEN + OBJECT_NAME_LENGTH] = {0};

	Text *array = sys->texts;

	for (int i = 0; i < MAX_TEXTS; i++)
	{
		if (array[i].name[0] != '\0')
		{
			snprintf(buffer, TEXT_NAME_MAX_LEN + 2, "'%s'", array[i].name);
		}
		else
		{
			strcpy(buffer, "(No name)");
		}

		
		if (array[i].text != NULL)
		{
			strcat(buffer, " (Data loaded)  ");
		}
		else
		{
			strcat(buffer, " (Data empty)   ");
		}

		Object *obj = GetObject(array[i].attachedObject);
		if (obj != NULL)
		{
			strcat(buffer, "(Connected to object '");
			strcat(buffer, obj->name);
			strcat(buffer, "')");
		}

		putConsole("Index: %d  x: %.2f y: %.2f  %s", i, array[i].xPos, array[i].yPos, buffer);
	}

	return;
}

int RemoveTextFromWorld(Text *input, World *GameWorld)
{
	return RemoveText(input, &GameWorld->TextSystem);
}

int RemoveText(Text *input, TextSystem *system)
{
	if (input->text == NULL)
	{
		return EXECUTION_UNNECESSARY;
	}

	if (input->usedFont != NULL)
	{
		Font *usedFont = input->usedFont;
		usedFont->textCount--;
		if (usedFont->textCount <= 0 && usedFont->deleteWhenUnused)
		{
			CloseFont(usedFont, system);
		}

		input->usedFont = NULL;
	}

	TTF_DestroyText(input->text);
	input->text = NULL;
	ClearObjectReference(&input->attachedObject);

	if (system != NULL)
	{
		system->textCount--;
	}
	
	return LEMON_SUCCESS;
}

int RemoveTextWithName(const char name[], TextSystem *system)
{
	return RemoveText(getTextWithName(name, system), system);
}

void RemoveConsoleText(void)
{
	RemoveText(&DebugSettings.ConsoleText[0], NULL);
	RemoveText(&DebugSettings.ConsoleText[1], NULL);
}


void RemoveAllTextsFromWorld(World *GameWorld)
{
	TextSystem *system = &GameWorld->TextSystem;
	Text *list = system->texts;

	int i = 0;
	while (i < MAX_TEXTS && system->textCount > 0)
	{
		RemoveText(&list[i], system);

		i++;
	}

	system->textCount = 0;

	return;
}

void RemoveObjectDebugTexts(void)
{
	TextSystem *sys = &DebugSettings.DebugTexts;
	Text *texts = sys->texts;

	int i = 0;
	while (i < MAX_TEXTS && sys->textCount > 0)
	{
		if (texts[i].text != NULL && texts[i].name[0] == '\0')
		{
			RemoveText(&texts[i], sys);
		}

		i++;
	}

	return;
}

void RemoveAttachedTexts(Object *input, World *GameWorld)
{
	if (input == NULL || GameWorld == NULL)
	{
		return;
	}

	TextSystem *sys = &GameWorld->TextSystem;

	if (sys->textCount < 1)
	{
		return;
	}

	Text *array = sys->texts;

	for (int i = 0; i < MAX_TEXTS; i++)
	{
		if (ObjectMatchesReference(array[i].attachedObject, input))
		{
			RemoveText(&array[i], sys);
		}
	}

	return;
}

void CloseFont(Font *input, TextSystem *system)
{
	if (input == NULL || input->textCount > 0)
	{
		return;
	}

	TTF_CloseFont(input->font);
	input->font = NULL;
	input->name[0] = '\0';

	if (system != NULL)
	{
		system->fontCount--;
	}

	return;
}

Font* LoadFont(const char *desiredFont, const char *newName, TextSystem *system)
{	
	if (system == NULL)
	{
		return NULL;
	}

	Font *newFont = GetFont(newName, system);
	if (newFont != NULL)
	{
		return newFont;
	}

	Font *list = system->fonts;

	int index = 0;
	while (index < MAX_LOADED_FONTS && newFont == NULL)
	{
		if (list[index].font == NULL)
		{
			newFont = &list[index];
		}
		index++;
	}

	if (newFont == NULL)
	{
		return NULL;
	}
	
	char fontName[PATH_MAX_LEN] = FONT_ROOT;
	StringCat(fontName, desiredFont, PATH_MAX_LEN);

	if (fontName[strlen(fontName) - 4] != '.')
	{
		StringCat(fontName, ".ttf", PATH_MAX_LEN);
	}

	newFont->font = TTF_OpenFont(fontName, TextSettings.defaultTextPointSize);

	if (newFont->font == NULL)
	{ 
    	putConsole("\nFailed to load font! (%s)\n", SDL_GetError());
    	return NULL;
	}

	strcpy(newFont->name, newName);
	newFont->pointSize = TextSettings.defaultTextPointSize;
	newFont->textCount = 0;
	newFont->deleteWhenUnused = true;

	system->fontCount++;

	return newFont;
}

Font* LoadFontWithSize(const char *desiredFont, const char *newName, float pointSize, TextSystem *system)
{
	Font *loaded = LoadFont(desiredFont, newName, system);

	if (loaded != NULL)
	{
		TTF_SetFontSize(loaded->font, pointSize);
		loaded->pointSize = pointSize;
	}

	return loaded;
}

Font* GetFont(const char *name, TextSystem *system)
{
	if (system == NULL || name[0] == '\0')
	{
		return NULL;
	}

	Font *list = system->fonts;

	for (int i = 0; i < MAX_LOADED_FONTS; i++)
	{
		if (strcmp(list[i].name, name) == 0 && list[i].font != NULL)
		{
			return &list[i];
		}
	}

	return NULL;
}

void SetFontSize(const char *name, float size, TextSystem *system)
{
	Font *font = GetFont(name, system);
	
	if (font == NULL)
	{
		return;
	}

	TTF_SetFontSize(font->font, size);
	font->pointSize = size;

	return;
}


void cleanUpTextSystem(TextSystem *system)
{
	if (system == NULL)
	{
		return;
	}

	Text *textList = system->texts;

	for (int i = 0; i < MAX_TEXTS; i++)
	{
		if (textList[i].text != NULL)
		{
			RemoveText(&textList[i], system);
		}
	}

	system->textCount = 0;

	Font *fontList = system->fonts;

	for (int i = 0; i < MAX_LOADED_FONTS; i++)
	{
		if (fontList[i].font != NULL)
		{
			TTF_CloseFont(fontList[i].font);
			fontList[i].font = NULL;
		}

		fontList[i].name[0] = '\0';
	}

	system->fontCount = 0;

	return;
}

void cleanUpTextData(RenderFrame *ScreenData)
{
	RemoveConsoleText();
	cleanUpTextSystem(&DebugSettings.DebugTexts);

	if (ScreenData->textEngine != NULL)
	{
		TTF_DestroyRendererTextEngine(ScreenData->textEngine);
		ScreenData->textEngine = NULL;
	}
	
	return;
}



int initialiseTextCharacter(Object *inputCharacter, char charValue, World *GameWorld)
{
	if (inputCharacter == NULL)
	{
		return MISSING_DATA;
	}

	TextBox *inputText = getCurrentTextBox(&GameWorld->SceneManager);

	if (inputText == NULL)
	{
		MarkObjectForDeletion(inputCharacter);
		return MISSING_DATA;
	}

	inputCharacter->Parent = GetObject(inputText->Box);
	inputCharacter->ParentLink = POSITION_LINK | HIDDEN_LINK;

	PhysicsBox *charBox = getBox(inputCharacter);
	PhysicsBox *Box = getBox(GetObject(inputText->Box));
	charBox->xSize = inputText->TextSize;
	charBox->ySize = inputText->TextSize;
	charBox->parentXOffset = charBox->xPos + (charBox->xSize / 2) - (Box->xSize / 2);
	charBox->parentYOffset = charBox->yPos + (charBox->ySize / 2) - (Box->ySize / 2);

	if (charValue > 32 && charValue < 123)
	{
		SwitchSpriteByName("Pixel_White", 0, getDisplay(inputCharacter));
		mapTextToCharacter(inputCharacter, charValue);
	}
	else
	{
		MarkObjectForDeletion(inputCharacter);

		// Just in case
		setRenderModeOverride(inputCharacter, DO_NOT_RENDER);
	}

	return LEMON_SUCCESS;
}


Object* createTextBoxSprite(float xPos, float yPos, const char textBoxName[], World *GameWorld)
{
	Object *Box = AddObject(GameWorld, UI_TEXT, xPos, yPos, TEXT_BOX, 0, 0);

	DisplayData *boxDisplay = getDisplay(Box);

	if (Box == NULL || boxDisplay == NULL)
	{
		return NULL;
	}

	SetObjectName(Box, "TextBox");

	if (textBoxName[0] == '\0')
	{
		boxDisplay->currentSprite = -1;
		boxDisplay->spriteBuffer = NULL;
		return Box;
	}

	SwitchSpriteByName(textBoxName, 0, boxDisplay);

	matchBoxToDisplayDimensions(Box);

	return Box;
}


Object* createTextBoxPortrait(TextBox *inputText, PortraitPosition position, World *GameWorld)
{
	if (inputText == NULL)
	{
		return NULL;
	}

	PhysicsBox *Box = getBox(GetObject(inputText->Box));

	Object *portrait = AddObjectWithParent(GameWorld, inputText->Box.obj, UI_TEXT, 0.0, 0.0, TEXT_PORTRAIT, 0, 0);

	if (portrait != NULL)
	{
		portrait->ParentLink = POSITION_LINK;
		SwitchSpriteByName(inputText->Portrait, USE_CURRENT_SPRITESET, getDisplay(portrait));

		PhysicsBox *portraitBox = getBox(portrait);

		portraitBox->xSize = TextSettings.portraitSize;
		portraitBox->ySize = TextSettings.portraitSize;

		if (position == PORTRAIT_INSIDE_BOX_LEFT)
		{
			portraitBox->parentXOffset = inputText->boxOffsetX + (TextSettings.portraitSize / 2) - (Box->xSize / 2);
			inputText->boxOffsetX += TextSettings.portraitSize + 30;
		}
		else if (position == PORTRAIT_INSIDE_BOX_RIGHT)
		{
			portraitBox->parentXOffset = (Box->xSize / 2) - (TextSettings.portraitSize / 2) - 30;
		}

		inputText->textLengthSize -= TextSettings.portraitSize + 30;

		ResetPreviousPosition(portrait);
	}

	return portrait;
}

int mapTextToCharacter(Object *inputText, int characterValue)
{
	DisplayData *charDisplay = getDisplay(inputText);

	if (inputText == NULL || charDisplay == NULL || charDisplay->spriteBuffer == NULL)
	{
		return MISSING_DATA;
	}

	int height = charDisplay->spriteBuffer->height - 50;
	charDisplay->pixelXOffset = 4 + (56 * ((characterValue - 32) % 16));
	charDisplay->pixelYOffset = height - (56 * floor((float)(characterValue - 32) / 16.0));

	return LEMON_SUCCESS;
}

float getCharacterSpacing(char input)
{
	float widthValue = 0;

	switch(input)
	{
		case 'i':
		case 'l':
		case '!':
		case 39:
		case 46:
			widthValue = 16;
		break;

		case 'r':
		case 'f':
		case 32:
			widthValue = 24;
		break;

		case 'O':
		case 'N':
		case 'J':
			widthValue = 40;
		break;

		case 'w':
		case 'W':
		case 'm':
		case 'M':
		case 'Q':
		case '-':
			widthValue = 48;
		break;

		case 8:
		case 10:
		case 11:
		case 12:
		case 13:
			widthValue = 0;
		break;

		default:
			widthValue = 32;
		break;

	}

	return widthValue;
}


int endTextBox(TextBox *text, World *GameWorld)
{
	if (text == NULL)
	{
		return MISSING_DATA;
	}

	switch (text->textTypeSetting)
	{
		case TEXTBOX_OPTION_PROMPT:
		{
			TextOptionPrompt *optionData = &text->textTypeData.OptionPrompt;
			optionData->setUpComplete = false;
			SwapStrings(text->textPhrase, optionData->optionNames[optionData->numberOfOptions - 1], OPTION_TEXT_MAX_LEN);
		
			if (optionData->SelectedOption < 0 || optionData->SelectedOption >= optionData->numberOfOptions)
			{
				optionData->SelectedOption = 0;
				break;
			}

			if (optionData->optionTriggers != NULL)
			{
				triggerGameEvent(&optionData->optionTriggers[optionData->SelectedOption], GameWorld);
			}

			optionData->SelectedOption = 0;
		} break;

		case TEXTBOX_TRIGGER_EVENT:
		{
			triggerGameEvent(text->textTypeData.TriggerEvent, GameWorld);
		} break;

		default:
			break;
	}


	AcknowledgeHeldButtons();
	deleteTextBox(text, &GameWorld->SceneManager);

	return LEMON_SUCCESS;
}


int deleteTextBox(TextBox *input, CutsceneManager *manager)
{
	if (input == NULL)
	{
		return MISSING_DATA;
	}

	MarkObjectReferenceForDeletion(input->Box);
	input->Box.obj = NULL;

	input->currentIndex = 0;

	return LEMON_SUCCESS;
}

TextBox* getCurrentTextBox(CutsceneManager *manager)
{
	if (manager == NULL || manager->ActionQueue == NULL)
	{
		return NULL;
	}

	SceneAction *currentAction = manager->nextAction;

	while (currentAction != NULL)
	{
		if (currentAction->ActionID == SCENE_SAY_TEXT)
		{
			return &currentAction->ActionData.sceneText;
		}

		currentAction = currentAction->nextAction;
	}	

	return NULL;
}
