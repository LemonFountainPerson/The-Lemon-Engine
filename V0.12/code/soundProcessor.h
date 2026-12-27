SoundInstance* PlaySound(const char fileName[], float volume, ChannelName channel);

SoundInstance* PlaySoundFadeIn(const char fileName[], ChannelName channel, float secondsToFade);

SoundInstance* PlaySoundSpeed(const char fileName[], float volume, ChannelName channel, float speed);

SoundInstance* PlaySoundRepeat(const char fileName[], float volume, ChannelName channel, int repeatTimes);

SoundInstance* PlaySoundPositional(const char fileName[], float xPos, float yPos, Camera positionCam);


SoundInstance* RepeatSound(SoundInstance *input, int repeatTimes);

SoundInstance* PositionSound(SoundInstance *input, float xPos, float yPos, Camera positionCam);

SoundInstance* SetSoundSpeed(SoundInstance *inputSound, float newSpeed);

SoundInstance* fadeOutSound(SoundInstance *input, float secondsToFade);

SoundInstance* SetLRPan(SoundInstance *input, float pan);

SoundInstance* ChangeLRPan(SoundInstance *input, float pan);

int setPanLevels(SoundInstance *input, float left, float right);



SoundInstance* getNewSound(ChannelName channel);

long getFileSize(const char path[]);

void findSoundFile(const char fileName[], char path[PATH_MAX_LEN]);

MIX_Audio* loadAudio(const char fileName[]);

void cacheAudio(MIX_Audio *loadedAudio, const char fileName[]);

void startSound(SoundInstance *sound, MIX_Audio *audio);

void startSoundStream(SoundInstance *sound, SDL_IOStream *audio);

SoundInstance* getSoundInstance(const char soundName[], ChannelName channel);

bool asyncScheduleSound(SoundInstance *input);

int asyncAudioLoader(void *data);

int IterateAudio(Camera positionCam);

int applyAudioPositionEffect(SoundInstance *input, Camera positionCam);


bool InitialiseAudio(void);

SoundInstance* createNewSoundInstance(ChannelName Channel);

int deleteSoundInstance(SoundInstance *inputSound, ChannelName channel);

void CleanUpAudioData(void);


int UpdateChannelGain(ChannelName channel);

int SetChannelVolume(ChannelName channel, float newVolume);

int ChangeChannelVolume(ChannelName channel, float changeVolume);

void SetAllVolume(float newVolume);

void ChangeAllVolume(float changeVolume);

int SetChannelSpeed(ChannelName channel, float newSpeed);

int MuteChannel(ChannelName channel);

int UnmuteChannel(ChannelName channel);

void MuteAllAudio(void);

void UnmuteAllAudio(void);

void StopAllAudio(void);

void ToggleAllAudio(void);

void PauseAllAudio(void);

void ResumeAllAudio(void);

int StopAudioInChannel(ChannelName channel);

int ToggleChannel(ChannelName channel);

int PauseChannel(ChannelName channel);

int ResumeChannel(ChannelName channel);


int DisplaySoundChannelDebugInfo(ChannelName channel);

void putConsoleCachedSounds(void);