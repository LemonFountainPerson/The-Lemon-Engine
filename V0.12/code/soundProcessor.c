#include "LemonEngine.h"


static MIX_Mixer *audioMixer = NULL;

static const char channelNames[CHANNEL_COUNT][CHANNEL_NAME_LENGTH] = {"Music", "Speech", "PlayerSfx", "ObjectSfx"};

static SoundChannel SoundChannels[CHANNEL_COUNT];

static CachedSoundList storedSounds = {0};

// async loader stuff
static PendingSoundList PendingSounds = {0};
SDL_Mutex *scheduleLock = NULL;
SDL_Mutex *threadLock = NULL;
SDL_Mutex *cacheLock = NULL;
static volatile bool closeAllThreads = false;


SoundInstance* PlaySound(const char fileName[], float volume, ChannelName channel)
{
	if (channel < 0 || channel >= CHANNEL_COUNT || fileName == NULL)
	{
		return NULL;
	}

	if (SoundChannels[channel].Pause == 1)
	{
		return NULL;
	}

	// find sound slot
	SoundInstance *newSound = getNewSound(channel);
	
	if (newSound == NULL)
	{
		putConsoleError("Failed to play '%s'", fileName);
		return NULL;
	}

	LemonStrncpy(newSound->name, fileName, MAX_LEN);
	newSound->volume = volume;
	newSound->channel = channel;

	// try to find sound if already loaded
	CachedSound *list = storedSounds.list;
	int index = 0;

	while (index < MAX_CACHED_SOUNDS && list[index].data != NULL)
	{
		if (StringEquals(fileName, list[index].name)) 
		{
			startSound(newSound, list[index].data);

			return newSound;
		}

		index++;
	}

	// find file
	char path[PATH_MAX_LEN] = {0};
	findSoundFile(fileName, path);

	long size = getFileSize(path);

	if (size > AUDIO_STREAM_SIZE_THRESHOLD)
	{
		// too big to load all at once, so stream it instead
		SDL_IOStream *loadedAudio = SDL_IOFromFile(path, "r");
		startSoundStream(newSound, loadedAudio);
	}
	else if (ASYNC_AUDIO_LOADER && (size > ASYNC_AUDIO_SIZE_THRESHOLD || EngineSettings.SlowDisk))
	{
		// data too large to load immediately; schedule it 
		while (!SDL_TryLockMutex(scheduleLock)) {}

		asyncScheduleSound(newSound);

		SDL_UnlockMutex(scheduleLock);
	}
	else
	{
		// load sound directly
		MIX_Audio *loadedAudio = MIX_LoadAudio(audioMixer, path, true);
		cacheAudio(loadedAudio, fileName);
		startSound(newSound, loadedAudio);
	}


	return newSound;
}


SoundInstance* getNewSound(ChannelName channel)
{
	SoundInstance *current = SoundChannels[channel].firstSound;

	while (current != NULL && current->state != SOUND_INACTIVE)
	{
		current = current->nextSound;
	}

	if (current == NULL)
	{
		return NULL;
	}

	current->volume = 1.0;
	current->repeats = 1;
	current->name[0] = '\0';
	current->panLevels.left = 1.0;
	current->panLevels.right = 1.0;
	current->positional = false;
	MIX_SetTrackFrequencyRatio(current->audio, 1.0);

	return current;
}


long getFileSize(const char path[])
{
	FILE *file = fopen(path, "rb");
	long size = -1;
	if (file != NULL)
	{
		fseek(file, 0, SEEK_END);
		size = ftell(file);
		fclose(file);
	}
	
	return size;
}


void findSoundFile(const char fileName[], char path[PATH_MAX_LEN])
{
	// Must load audio - Construct audio file path
	int pathLength = LemonStrncpy(path, SOUND_ROOT, PATH_MAX_LEN);
	pathLength = LemonStrcat(path, fileName, PATH_MAX_LEN - pathLength);

	if (!pathHasExtension(path, pathLength))
	{
		LemonStrcat(path, ".wav", PATH_MAX_LEN - pathLength);
	}

	return;
}

MIX_Audio* loadAudio(const char fileName[])
{	
	char path[PATH_MAX_LEN] = {0};
	findSoundFile(fileName, path);
	if (path[0] == '\0')
	{
		return NULL;
	}

	MIX_Audio *loadedAudio = MIX_LoadAudio(audioMixer, path, true);
	if (loadedAudio == NULL)
	{
		putConsoleError("Couldn't load audio file '%s'", path);
		return NULL;
	}

	// Store this sound at the next slot in 'storedSounds', to be used later without having to re-load this data
	cacheAudio(loadedAudio, fileName);
	
	return loadedAudio;
}

void cacheAudio(MIX_Audio *loadedAudio, const char fileName[])
{
	if (loadedAudio == NULL)
	{
		return;
	}

	while (!SDL_TryLockMutex(cacheLock)) {}

	CachedSound *list = storedSounds.list;
	int index = storedSounds.head;
	storedSounds.head = (storedSounds.head + 1) % MAX_CACHED_SOUNDS;
	if (list[index].data != NULL)	// overwrite previous data if circled around to beginning; this is a ring buffer
	{
		MIX_DestroyAudio(list[index].data);
	}

	LemonStrncpy(list[index].name, fileName, MAX_LEN);
	list[index].data = loadedAudio;

	SDL_UnlockMutex(cacheLock);

	return;
}

void startSound(SoundInstance *sound, MIX_Audio *audio)
{
	if (audio == NULL || !MIX_SetTrackAudio(sound->audio, audio))
	{
		putConsoleError("Couldn't play audio: \n%s", SDL_GetError());
		sound->state = SOUND_INACTIVE;
		return;
	}

	MIX_SetTrackGain(sound->audio, sound->volume * SoundChannels[sound->channel].channelVolume);

	MIX_SetTrackStereo(sound->audio, &sound->panLevels);

	MIX_TagTrack(sound->audio, channelNames[sound->channel]);

	if (SoundChannels[sound->channel].Pause == 0)
	{
		MIX_PlayTrack(sound->audio, 0);
		MIX_SetTrackLoops(sound->audio, sound->repeats - 1);
	}

	sound->state = SOUND_PLAYING;

	return;
}

void startSoundStream(SoundInstance *sound, SDL_IOStream *audio)
{
	if (audio == NULL || !MIX_SetTrackIOStream(sound->audio, audio, true))
	{
		putConsoleError("Couldn't play audio '%s': %s", sound->name, SDL_GetError());
		sound->state = SOUND_INACTIVE;

		if (audio != NULL)
		{
			SDL_CloseIO(audio);
		}

		return;
	}

	MIX_SetTrackGain(sound->audio, sound->volume * SoundChannels[sound->channel].channelVolume);

	MIX_SetTrackStereo(sound->audio, &sound->panLevels);

	MIX_TagTrack(sound->audio, channelNames[sound->channel]);

	if (SoundChannels[sound->channel].Pause == 0)
	{
		MIX_PlayTrack(sound->audio, 0);
		MIX_SetTrackLoops(sound->audio, sound->repeats - 1);
	}

	sound->state = SOUND_PLAYING;

	return;
}



SoundInstance* PlaySoundFadeIn(const char fileName[], ChannelName channel, float secondsToFade)
{
	SDL_PropertiesID propertiesContainer = SDL_CreateProperties();
	Sint64 milis = (Sint64)(1000.0 * secondsToFade);
	SDL_SetNumberProperty(propertiesContainer, MIX_PROP_PLAY_FADE_IN_MILLISECONDS_NUMBER, milis);
	SoundInstance *sound = PlaySound(fileName, 1.0, channel);
	SDL_SetNumberProperty(propertiesContainer, MIX_PROP_PLAY_FADE_IN_MILLISECONDS_NUMBER, 0);
	SDL_DestroyProperties(propertiesContainer);

	return sound;
}


SoundInstance* PlaySoundSpeed(const char fileName[], float volume, ChannelName channel, float speed)
{
	return SetSoundSpeed(PlaySound(fileName, volume, channel), speed);
}


SoundInstance* PlaySoundRepeat(const char fileName[], float volume, ChannelName channel, int repeatTimes)
{
	return RepeatSound(PlaySound(fileName, volume, channel), repeatTimes);
}


SoundInstance* SetSoundSpeed(SoundInstance *inputSound, float newSpeed)
{
	if (inputSound == NULL)
	{
		return NULL;
	}

	newSpeed = fClamp(newSpeed, 0.1, 10.0);
	MIX_SetTrackFrequencyRatio(inputSound->audio, newSpeed);

	return inputSound;
}

SoundInstance* RepeatSound(SoundInstance *input, int repeatTimes)
{
	if (input == NULL)
	{
		return NULL;
	}

	// 0 indicates to loop forever
	if (repeatTimes < 0 || repeatTimes > 32000)
	{
		return NULL;
	}

	input->repeats = repeatTimes;
	MIX_SetTrackLoops(input->audio, repeatTimes - 1);

	return input;
}


SoundInstance* PlaySoundPositional(const char fileName[], float xPos, float yPos, Camera positionCam)
{
	return PositionSound(PlaySound(fileName, 1.0, OBJECT_SFX), xPos, yPos, positionCam);
}

SoundInstance* updateSoundPosition(SoundInstance *input, Camera positionCam)
{
	if (input == NULL)
	{
		return NULL;
	}

	float x = (input->position.x - positionCam.CameraX);
	float y = (input->position.y - positionCam.CameraY);

	MIX_Point3D point = {x, y, 0.0};

	MIX_SetTrack3DPosition(input->audio, &point);

	return input;
}

SoundInstance* PositionSound(SoundInstance *input, float xPos, float yPos, Camera positionCam)
{
	if (input == NULL)
	{
		return NULL;
	}

	input->position.x = xPos;
	input->position.y = yPos;

	input->positional = true;

	updateSoundPosition(input, positionCam);

	return input;
}

SoundInstance* SetLRPan(SoundInstance *input, float pan)
{
	if (input == NULL)
	{
		return NULL;
	}

	input->panLevels.left = 1.0 - fClamp(pan, 0.0, 1.0);
	input->panLevels.right = 1.0 + fClamp(pan, -1.0, 0.0);

	MIX_SetTrackStereo(input->audio, &input->panLevels);

	return input;
}

SoundInstance* ChangeLRPan(SoundInstance *input, float pan)
{
	if (input == NULL)
	{
		return NULL;
	}

	float newPan = (input->panLevels.right - input->panLevels.left) + pan;

	SetLRPan(input, newPan);

	return input;
}

SoundInstance* fadeOutSound(SoundInstance *input, float secondsToFade)
{
	if (input == NULL || secondsToFade < 0.0)
	{
		return input;
	}

	Sint64 milis = (Sint64)(secondsToFade * 1000.0);
	MIX_StopTrack(input->audio, MIX_TrackMSToFrames(input->audio, milis));

	return input;
}


int setPanLevels(SoundInstance *input, float left, float right)
{
	if (input == NULL)
	{
		return MISSING_DATA;
	}

	input->panLevels.left = left;
	input->panLevels.right = right;

	MIX_SetTrackStereo(input->audio, &input->panLevels);

	return LEMON_SUCCESS;
}

int fadeOutChannel(ChannelName channel, float secondsToFade)
{
	if (channel >= CHANNEL_COUNT || channel < 0)
	{
		return INVALID_DATA;
	}

	SoundInstance *current = SoundChannels[channel].firstSound;
	int i = 0;

	if (secondsToFade < 0.001)
	{
		while (current != NULL && i < EngineSettings.MaxSoundsPerChannel)
		{
			MIX_StopTrack(current->audio, 0);

			current = current->nextSound;
			i++;
		}
	}
	else
	{
		Sint64 milis = (Sint64)(secondsToFade * 1000.0);

		while (current != NULL && i < EngineSettings.MaxSoundsPerChannel)
		{
			MIX_StopTrack(current->audio, MIX_TrackMSToFrames(current->audio, milis));

			current = current->nextSound;
			i++;
		}
	}
	

	return LEMON_SUCCESS;
}

SoundInstance* getSoundInstance(const char soundName[], ChannelName channel)
{
	if (channel >= CHANNEL_COUNT || channel < 0)
	{
		return NULL;
	}

	if (strlen(soundName) >= MAX_LEN)
	{
		return NULL;
	}

	SoundInstance *currentSound = SoundChannels[channel].firstSound;

	if (currentSound == NULL)
	{
		return NULL;
	}

	int i = SoundChannels[channel].soundCount;

	while (currentSound != NULL && i > 0)
	{
		if (strcmp(currentSound->name, soundName) == 0)
		{
			return currentSound;
		}

		currentSound = currentSound->nextSound;
		i--;
	}

	return NULL;
}

// NOT THREAD SAFE; 'scheduleLock' must be locked before calling this
bool asyncScheduleSound(SoundInstance *input)
{
	PendingSound *newRequest = malloc(sizeof(PendingSound));
	if (newRequest == NULL)
	{
		return false;
	}	

	if (PendingSounds.end != NULL)
	{
		PendingSounds.end->next = newRequest;
	}
	else
	{
		PendingSounds.start = newRequest;
	}
	PendingSounds.end = newRequest;
	PendingSounds.count++;

	newRequest->next = NULL;
	newRequest->sound = input;

	if (!PendingSounds.asyncLoaderOpen)
	{
		SDL_DetachThread(SDL_CreateThread(&asyncAudioLoader, "Audio Loader", NULL));
	}

	input->state = SOUND_LOADING;

	return true;
}

int asyncAudioLoader(void *data)
{
	if (!SDL_TryLockMutex(threadLock))	// another thread already exists!
	{
		return LEMON_SUCCESS;
	}

	SoundInstance *sound = NULL;
	PendingSounds.asyncLoaderOpen = true;		// IMPORTANT: this thread is the only place the asyncLoaderOpen variable should be modified

	putConsole("\nOpening async loader...");

	int count = 1;
	while(closeAllThreads == false && count > 0)
	{
		while (!SDL_TryLockMutex(scheduleLock)) { }
		PendingSounds.count--;
		count = PendingSounds.count;

		// remove from queue
		PendingSound *start = PendingSounds.start;
		sound = start->sound;
		PendingSounds.start = start->next;
		free(start);

		if (PendingSounds.start == NULL)
		{
			PendingSounds.end = NULL;
		}

		SDL_UnlockMutex(scheduleLock);

		char path[PATH_MAX_LEN] = {0};
		findSoundFile(sound->name, path);

		MIX_Audio *audioData = MIX_LoadAudio(audioMixer, path, true);
		cacheAudio(audioData, sound->name);
		startSound(sound, audioData);
		
		// sound is no longer safe to use on this thread

		// if none left, begin timer to close thread
		Uint64 startTime = SDL_GetTicks();
		while (count == 0 && SDL_GetTicks() - startTime < ASYNC_AUDIO_LOADER_PERSIST_MS && !closeAllThreads)
		{
			if (SDL_TryLockMutex(scheduleLock))
			{
				count = PendingSounds.count;
				SDL_UnlockMutex(scheduleLock);
			}
		}
	}


	while (!SDL_TryLockMutex(scheduleLock)) { }

	PendingSounds.asyncLoaderOpen = false;

	SDL_UnlockMutex(threadLock);
	SDL_UnlockMutex(scheduleLock);

	putConsole("Closing async loader...");

	return LEMON_SUCCESS;
}

int IterateAudio(Camera positionCam)
{
	for (int channel = 0; channel < CHANNEL_COUNT; channel++)
	{
		if (SoundChannels[channel].Pause == 1)
		{
			continue;
		}

		int k = 0;
		SoundInstance *sound = SoundChannels[channel].firstSound;

		while (sound != NULL && k < EngineSettings.MaxSoundsPerChannel)
		{
			k++;


			if (sound->state == SOUND_PLAYING)
			{
				if (!MIX_TrackPlaying(sound->audio) && MIX_GetTrackLoops(sound->audio) == 0)
				{
					sound->state = SOUND_INACTIVE;
				}
				else if (sound->positional)
				{
					updateSoundPosition(sound, positionCam);
				}
			}

			sound = sound->nextSound;
		}
	}

	return LEMON_SUCCESS;
}


int MuteChannel(ChannelName channel)
{
	if (channel >= CHANNEL_COUNT || channel < 0)
	{
		return INVALID_DATA;
	}

	SoundInstance *currentSound;
	currentSound = SoundChannels[channel].firstSound;
	int i = 0;

	while (currentSound != NULL && i < EngineSettings.MaxSoundsPerChannel)
	{
		MIX_SetTrackGain(currentSound->audio, 0.0);

		currentSound = currentSound->nextSound;
		i++;
	}
	
	return LEMON_SUCCESS;
}


int UnmuteChannel(ChannelName channel)
{
	return UpdateChannelGain(channel);
}


int UpdateChannelGain(ChannelName channel)
{
	if (channel >= CHANNEL_COUNT || channel < 0)
	{
		return INVALID_DATA;
	}

	SoundInstance *currentSound;
	currentSound = SoundChannels[channel].firstSound;
	int i = 0;

	while (currentSound != NULL && i < EngineSettings.MaxSoundsPerChannel)
	{
		MIX_SetTrackGain(currentSound->audio, currentSound->volume * SoundChannels[channel].channelVolume);
	
		currentSound = currentSound->nextSound;
		i++;
	}

	return LEMON_SUCCESS;
}


int SetChannelVolume(ChannelName channel, float newVolume)
{
	if (channel >= CHANNEL_COUNT || channel < 0)
	{
		return INVALID_DATA;
	}

	SoundChannels[channel].channelVolume = newVolume;

	UpdateChannelGain(channel);
	
	return LEMON_SUCCESS;
}


int ChangeChannelVolume(ChannelName channel, float changeVolume)
{
	if (channel >= CHANNEL_COUNT || channel < 0)
	{
		return INVALID_DATA;
	}

	SoundChannels[channel].channelVolume = SoundChannels[channel].channelVolume + changeVolume;

	UpdateChannelGain(channel);
	
	return LEMON_SUCCESS;
}


void SetAllVolume(float newVolume)
{
	for (int i = 0; i < CHANNEL_COUNT; i++)
	{
		SetChannelVolume(i, newVolume);
	}

	
	return;
}


void ChangeAllVolume(float changeVolume)
{
	for (int i = 0; i < CHANNEL_COUNT; i++)
	{
		ChangeChannelVolume(i, changeVolume);
	}

	
	return;
}


void MuteAllAudio(void)
{
	for (int i = 0; i < CHANNEL_COUNT; i++)
	{
		MuteChannel(i);
	}

	return;
}


void UnmuteAllAudio(void)
{
	for (int i = 0; i < CHANNEL_COUNT; i++)
	{
		UnmuteChannel(i);
	}

	return;
}

void StopAllAudio(void)
{
	for (int i = 0; i < CHANNEL_COUNT; i++)
	{
		StopAudioInChannel(i);
	}

	return;
}


void PauseAllAudio(void)
{
	for (int i = 0; i < CHANNEL_COUNT; i++)
	{
		PauseChannel(i);
	}

	return;
}


void ResumeAllAudio(void)
{
	for (int i = 0; i < CHANNEL_COUNT; i++)
	{
		ResumeChannel(i);
	}

	return;
}


int StopAudioInChannel(ChannelName channel)
{
	if (channel >= CHANNEL_COUNT || channel < 0)
	{
		return INVALID_DATA;
	}

	SoundInstance *current = SoundChannels[channel].firstSound;
	while(current != NULL)
	{
		MIX_StopTrack(current->audio, 0);
		current->state = SOUND_INACTIVE;
		current = current->nextSound;
	}

	return LEMON_SUCCESS;
}


int ToggleChannel(ChannelName channel)
{
	if (channel >= CHANNEL_COUNT || channel < 0)
	{
		return INVALID_DATA;
	}

	if (SoundChannels[channel].Pause == 0)
	{
		PauseChannel(channel);
	}
	else
	{
		ResumeChannel(channel);
	}

	return LEMON_SUCCESS;
}


int PauseChannel(ChannelName channel)
{
	if (channel >= CHANNEL_COUNT || channel < 0)
	{
		return INVALID_DATA;
	}

	SoundInstance *currentSound;
	currentSound = SoundChannels[channel].firstSound;
	int i = 0;

	while (currentSound != NULL && i < EngineSettings.MaxSoundsPerChannel)
	{
		MIX_PauseTrack(currentSound->audio);

		currentSound = currentSound->nextSound;
		i++;
	}

	SoundChannels[channel].Pause = 1;

	return LEMON_SUCCESS;
}


int ResumeChannel(ChannelName channel)
{
	if (channel >= CHANNEL_COUNT || channel < 0)
	{
		return INVALID_DATA;
	}

	SoundInstance *currentSound;
	currentSound = SoundChannels[channel].firstSound;
	int i = 0;

	while (currentSound != NULL && i < EngineSettings.MaxSoundsPerChannel)
	{
		MIX_ResumeTrack(currentSound->audio);

		currentSound = currentSound->nextSound;
		i++;
	}

	SoundChannels[channel].Pause = 0;

	return LEMON_SUCCESS;
}

SoundInstance* createNewSoundInstance(ChannelName Channel)
{
	SoundInstance *newSound = SoundChannels[Channel].firstSound;

	newSound = malloc(sizeof(SoundInstance));

	if (newSound == NULL)
	{
		return NULL;
	}

	newSound->state = SOUND_INACTIVE;
	newSound->volume = 1.0;
	newSound->audio = MIX_CreateTrack(audioMixer);
	memset(newSound->name, 0, MAX_LEN * sizeof(char));

	newSound->channel = Channel;
	newSound->positional = false;
	newSound->panLevels.left = 1.0;
	newSound->panLevels.right = 1.0;
	newSound->position.x = 0.0;
	newSound->position.y = 0.0;

	int count = 1;

	// Place new instance into sound channel linked list
	SoundInstance *currentSound = SoundChannels[Channel].firstSound; 

	if (currentSound != NULL)
	{
		while (currentSound->nextSound != NULL)
		{
			currentSound = currentSound->nextSound;
			count++;
		}
		count++;

		currentSound->nextSound = newSound;
		newSound->prevSound = currentSound;
	}
	else
	{
		SoundChannels[Channel].firstSound = newSound;
		newSound->prevSound = NULL;
	}

	SoundChannels[Channel].soundCount = count;
	newSound->nextSound = NULL;

	return newSound;
}


int InitialiseAudio(void)
{
	if (!MIX_Init())
	{
		SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Error", "Failed to initialise audio system! \nEnsure SDL3_mixer.dll is in directory with executable.", NULL);
		return LEMON_ERROR;
	}

	audioMixer = MIX_CreateMixerDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, NULL);

	if (audioMixer == NULL)
	{
		SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Error", "Failed to initialise the audio device! \nEnsure all audio drivers are compatible/up to date.", NULL);
		return LEMON_ERROR;
	}

	EngineSettings.MaxSoundsPerChannel = MAX_SOUNDS_PER_CHANNEL;

	for (int i = 0; i < CHANNEL_COUNT; i++) 
	{
        SoundChannels[i].firstSound = NULL;
		SoundChannels[i].soundCount = 0;
		SoundChannels[i].Pause = 0;
		SoundChannels[i].channelVolume = 1.0;
		SoundChannels[i].fadeVal = 0.0;

		for (int k = 0; k < EngineSettings.MaxSoundsPerChannel; k++)
		{
			createNewSoundInstance(i);
		}
    }

    storedSounds.head = 0;
    CachedSound *list = storedSounds.list;
    for (int i = 0; i < MAX_CACHED_SOUNDS; i++)
    {
    	list[i].data = NULL;
    	memset(list[i].name, 0, MAX_LEN);
    }

	PendingSounds.asyncLoaderOpen = false;
    PendingSounds.count = 0;
    PendingSounds.start = NULL;
    PendingSounds.end = NULL;

    if (ASYNC_AUDIO_LOADER)
	{
	    scheduleLock = SDL_CreateMutex();
	    threadLock = SDL_CreateMutex();
	    cacheLock = SDL_CreateMutex();
	    closeAllThreads = false;
	}

	return LEMON_SUCCESS;
}

int cleanUpAudioData(void)
{
	if (ASYNC_AUDIO_LOADER)
	{
		closeAllThreads = true;

		// loop until thread is closed
		while (!SDL_TryLockMutex(threadLock)) { }
		
		SDL_DestroyMutex(scheduleLock);
		scheduleLock = NULL;
		SDL_DestroyMutex(threadLock);
		threadLock = NULL;
	}

	for (int i = 0; i < CHANNEL_COUNT; i++) 
	{
		while (SoundChannels[i].firstSound != NULL)
		{
			deleteSoundInstance(SoundChannels[i].firstSound, i);
		}
    }

    storedSounds.head = 0;
    CachedSound *list = storedSounds.list;
    for (int i = 0; i < MAX_CACHED_SOUNDS; i++)
    {
    	if (list[i].data != NULL)
    	{
    		MIX_DestroyAudio(list[i].data);
    		list[i].data = NULL;
    	}

    	memset(list[i].name, 0, MAX_LEN);
    }

   	MIX_DestroyMixer(audioMixer);
    MIX_Quit();

	return LEMON_SUCCESS;
}


int deleteSoundInstance(SoundInstance *inputSound, ChannelName channel)	// somewhat unsafe as it assumes the channel value is correct
{
	if (inputSound == NULL || channel >= CHANNEL_COUNT || channel < 0)
	{
		return INVALID_DATA;
	}

	SoundInstance *previousSound = inputSound->prevSound;
	SoundInstance *nextSound = inputSound->nextSound;


	if (nextSound != NULL)
	{
		nextSound->prevSound = previousSound;
	}

	if (previousSound != NULL)
	{
		previousSound->nextSound = nextSound;
	}
	else
	{
		SoundChannels[channel].firstSound = nextSound;
	}
	
	if (SoundChannels[channel].firstSound == NULL)
	{
		SoundChannels[channel].soundCount = 0;
	}
	else
	{
		SoundChannels[channel].soundCount--;
	}


	inputSound->nextSound = NULL;
	inputSound->prevSound = NULL;

	if (inputSound->audio != NULL)
	{
		MIX_DestroyTrack(inputSound->audio);
	}

	free(inputSound);

	return LEMON_SUCCESS;
}



int DisplaySoundChannelDebugInfo(ChannelName channel)
{
	if (channel < 0 || channel >= CHANNEL_COUNT)
	{
		return INVALID_DATA;
	}

	SoundInstance *currentSound = SoundChannels[channel].firstSound;
	int i = 0;
	char buffer[DEBUG_TEXT_MAX_LENGTH] = {0};

	snprintf(buffer, DEBUG_TEXT_MAX_LENGTH, "Channel ID: %d  Channel vol: %.2f  \nSound Count: %d/%d", 
		channel, SoundChannels[channel].channelVolume, SoundChannels[channel].soundCount, EngineSettings.MaxSoundsPerChannel);
	addDebugText(buffer, (ScreenData.screenWidth >> 1) - 330, i, 0, DTFORMAT_LIST_SOUND);

	i += 2;

	while (currentSound != NULL && i < EngineSettings.MaxSoundsPerChannel + 2)
	{
		if (currentSound->state != SOUND_INACTIVE)
		{
			snprintf(buffer, DEBUG_TEXT_MAX_LENGTH, "%s  Volume: %.2f", currentSound->name, currentSound->volume);
		}
		else
		{
			snprintf(buffer, DEBUG_TEXT_MAX_LENGTH, "inactive sound slot");
		}

		addDebugText(buffer, (ScreenData.screenWidth >> 1) - (12 * strlen(buffer)), i, 0, DTFORMAT_LIST_SOUND);

		currentSound = currentSound->nextSound;
		i++;
	}

	return LEMON_SUCCESS;
}


void putConsoleCachedSounds(void)
{
	for (int i = 0; i < MAX_CACHED_SOUNDS; i++)
	{
		if (storedSounds.list[i].name[0] != '\0')
		{
			putConsole("%d: '%s'", i, storedSounds.list[i].name);
		}
	}
	

	return;
}