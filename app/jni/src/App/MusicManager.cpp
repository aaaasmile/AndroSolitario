#include "MusicManager.h"

#include <SDL3/SDL.h>

#include "Config.h"
#include "GameSettings.h"

MusicManager::MusicManager(traits::MusicManagerCb musicManagerCb) {
    musicManagerCb.tc->RegisterFiles(musicManagerCb.self, this);
    _musicHardwareAvail = false;
    _currentMusicID = MUSIC_INIT_SND;
    _currentLoop = LOOP_ON;
    _musicDisabled = true;
    _musicPaused = false;
}

static void setFileName(std::vector<std::pair<int, std::string>>& fileNames,
                        int id, const char* filename) {
    for (std::pair<int, std::string>& entry : fileNames) {
        if (entry.first == id) {
            entry.second = filename;
            return;
        }
    }
    fileNames.emplace_back(id, filename);
}

MusicManager::~MusicManager() { TRACE_DEBUG("Destroy music manager\n"); }

void MusicManager::AddSoundFileName(int id, const char* filename) {
    setFileName(_map_SoundFileNames, id, filename);
}

void MusicManager::AddWavFileName(int id, const char* filename) {
    setFileName(_map_WavFilenames, id, filename);
}

void MusicManager::Terminate() {
    TRACE_DEBUG("terminate Audio sub system\n");
    StopMusic(0);
    for (const std::pair<const int, Mix_Music*>& music : _map_Musics) {
        Mix_FreeMusic(music.second);
    }
    _map_Musics.clear();
    for (const std::pair<const int, Mix_Chunk*>& effect : _map_MusicsWav) {
        Mix_FreeChunk(effect.second);
    }
    _map_MusicsWav.clear();
    if (_musicHardwareAvail) {
        Mix_CloseAudio();
        Mix_Quit();
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
    }

    TRACE_DEBUG("Audio sub system shutdown\n");
}

LPErrInApp MusicManager::Initialize(bool musicEnabled) {
    _musicDisabled = true;
    _musicHardwareAvail = false;
    if (!SDL_Init(SDL_INIT_AUDIO)) {
        return ERR_UTIL::ErrorCreate("Error on audio initialize: %s",
                                     SDL_GetError());
    }
    SDL_AudioSpec audio_spec;
    audio_spec.freq = 44100;  // Sampling frequency in Hz
    audio_spec.format =
        SDL_AUDIO_S16LE;      // Sample format (16-bit signed integer)
    audio_spec.channels = 2;  // Number of channels (Stereo)

    if (!Mix_OpenAudio(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &audio_spec)) {
        return ERR_UTIL::ErrorCreate("Error on Mix_OpenAudio: %s",
                                     SDL_GetError());

    } else {
        _musicHardwareAvail = true;
        _musicDisabled = !musicEnabled;
    }

    if (_musicDisabled) {
        TRACE_DEBUG(
            "[WARN] Music is disabled (by settings? %s, hardware audio? %s)\n",
            !musicEnabled ? "true" : "false",
            _musicHardwareAvail ? "Ok" : "Failed");
    } else {
        TRACE("Music system initialized OK\n");
    }
    return NULL;
}

LPErrInApp MusicManager::LoadMusicRes() {
    if (!_musicHardwareAvail) {
        TRACE_DEBUG("Avoid load music because Audio Hardware \n");
        return NULL;
    }
    for (const std::pair<int, std::string>& soundFile : _map_SoundFileNames) {
        int id = soundFile.first;
        STRING strFileTmp2 = soundFile.second;
#ifdef WIN32
        STRING exeDirPath = GAMESET::GetExeAppFolder();
        STRING strFileFullPath = exeDirPath + '/' + strFileTmp2;
#else
        STRING strFileFullPath = strFileTmp2;
#endif
        TRACE_DEBUG("Loading music part %s\n", strFileFullPath.c_str());
        Mix_Music* music = Mix_LoadMUS(strFileFullPath.c_str());
        if (music == NULL) {
            return ERR_UTIL::ErrorCreate(
                "Unable to load %s music resource, error: %s\n",
                strFileFullPath.c_str(), SDL_GetError());
        }
        _map_Musics[id] = music;
    }

    for (const std::pair<int, std::string>& wavFile : _map_WavFilenames) {
        int id = wavFile.first;
        Mix_Chunk* effect = Mix_LoadWAV(wavFile.second.c_str());
        if (effect == NULL) {
            return ERR_UTIL::ErrorCreate(
                "Unable to load %s wav resource, error: %s\n",
                wavFile.second.c_str(), SDL_GetError());
        }
        _map_MusicsWav[id] = effect;
    }
    return NULL;
}

void MusicManager::StopMusic(int fadingMs) {
    if (_musicDisabled) {
        return;
    }
    Mix_FadeOutMusic(fadingMs);
    Mix_HaltMusic();
}

void MusicManager::PauseMusic() {
    TRACE_DEBUG("Pause music \n");
    if (_musicDisabled) {
        return;
    }
    Mix_PauseMusic();
    _musicPaused = true;
}

void MusicManager::ResumeMusic() {
    TRACE_DEBUG("Resume music \n");
    if (_musicDisabled) {
        return;
    }
    Mix_ResumeMusic();
    _musicPaused = false;
}

bool MusicManager::IsPlayingMusic() {
    if (_musicDisabled) {
        return true;
    }
    return Mix_PlayingMusic();
}

bool MusicManager::PlayMusic(int iID, eLoopType eVal) {
    if (_musicDisabled) {
        TRACE_DEBUG("Ignore PlayMusic because is disabled\n");
    } else {
        TRACE_DEBUG("Playing music id: %d, loop: %d\n", iID, eVal);
    }

    std::map<int, Mix_Music*>::const_iterator music = _map_Musics.find(iID);
    if (music == _map_Musics.end() || music->second == NULL) {
        return false;
    }
    _currentMusicID = iID;
    _currentLoop = eVal;
    if (_musicDisabled) {
        return false;
    }

    if (eVal == LOOP_OFF) {
        Mix_PlayMusic(music->second, 0);
    } else {
        Mix_PlayMusic(music->second, -1);
    }

    return true;
}

void MusicManager::PlayCurrentMusic() {
    if (_musicDisabled) {
        return;
    }
    PlayMusic(_currentMusicID, _currentLoop);
}

bool MusicManager::PlayEffect(int iID) {
    if (_musicDisabled) {
        return false;
    }
    std::map<int, Mix_Chunk*>::const_iterator effect = _map_MusicsWav.find(iID);
    if (effect == _map_MusicsWav.end() || effect->second == NULL) {
        return false;
    }
    Mix_PlayChannel(-1, effect->second, 0);
    return true;
}

// Plays an effect and returns the mixer channel used, or -1 when the effect
// is not played (music disabled, unknown id or no free channel).
int MusicManager::PlayEffectOnChannel(int iID) {
    if (_musicDisabled) {
        return -1;
    }
    std::map<int, Mix_Chunk*>::const_iterator effect = _map_MusicsWav.find(iID);
    if (effect == _map_MusicsWav.end() || effect->second == NULL) {
        return -1;
    }
    return Mix_PlayChannel(-1, effect->second, 0);
}

bool MusicManager::IsChannelPlaying(int channel) {
    if (_musicDisabled || channel < 0) {
        return false;
    }
    return Mix_Playing(channel) != 0;
}

void MusicManager::SetVolumeMusic(int iVal) {
    if (_musicDisabled) {
        return;
    }
    Mix_VolumeMusic(iVal);
}
