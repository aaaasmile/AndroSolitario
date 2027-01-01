#ifndef _MUSICMANAGER__H_
#define _MUSICMANAGER__H_

#include <SDL3_mixer/SDL_mixer.h>

#include <map>
#include <string>
#include <utility>
#include <vector>

#include "ErrorInfo.h"
#include "Traits.h"

class MusicManager {
   public:
    enum { MUSIC_INIT_SND, MUSIC_CREDITS_SND, MUSIC_PLAY_SND };
    enum eLoopType { LOOP_ON, LOOP_OFF };
    enum {
        EFFECT_OVER,
        SND_WAV_SYF_MONTE,
        SND_WAV_SYF_INVIDO,
        SND_WAV_SYF_TRASMAS,
        SND_WAV_SYF_NOEF,
        SND_WAV_SYF_FUORIGI,
        SND_WAV_SYF_PARTIDA,
        SND_WAV_SYF_VABENE,
        SND_WAV_SYF_VUVIA,
        SND_WAV_SYF_CHIADIPIU,
        SND_WAV_SYF_NO,
        SND_WAV_SYF_GIOCA,
        SND_IG_MONTE_NORM,
        SND_IG_INV_NORM,
        SND_IG_TRASMAS,
        SND_IG_TRASNOEF,
        SND_IG_FUORIGIOCO,
        SND_IG_PARTIDA,
        SND_IG_VABENE,
        SND_IG_VUVIA,
        SND_IG_CHIAMAPIU,
        SND_IG_NO,
        SND_IG_GIOCA,
        SND_IG_BORTOLO,
        SND_EFC_CLICK,
        SND_EFC_CARDFALSE,
    };
    explicit MusicManager(traits::MusicManagerCb musicManagerCb);
    virtual ~MusicManager();

    void AddSoundFileName(int id, const char* filename);
    void AddWavFileName(int id, const char* filename);
    LPErrInApp Initialize(bool musicEnabled);
    void Terminate();
    void StopMusic(int fadingMs);
    void PauseMusic();
    void ResumeMusic();
    bool PlayMusic(int iID, eLoopType eVal);
    void PlayCurrentMusic();
    bool PlayEffect(int iID);
    int PlayEffectOnChannel(int iID);
    bool IsChannelPlaying(int channel);
    LPErrInApp LoadMusicRes();
    bool IsPlayingMusic();
    void SetVolumeMusic(int iVal);
    void EnableMusic() {
        if (_musicHardwareAvail) {
            _musicDisabled = false;
        }
    }
    void DisableMusic() { _musicDisabled = true; }
    bool IsMusicEnabled() { return !_musicDisabled; }
    bool IsMusicPaused() { return _musicPaused; }

   private:
    std::vector<std::pair<int, std::string>> _map_SoundFileNames;
    std::vector<std::pair<int, std::string>> _map_WavFilenames;
    std::map<int, Mix_Chunk*> _map_MusicsWav;
    std::map<int, Mix_Music*> _map_Musics;
    bool _musicDisabled;
    bool _musicHardwareAvail;
    int _currentMusicID;
    eLoopType _currentLoop;
    bool _musicPaused;
};

#endif
