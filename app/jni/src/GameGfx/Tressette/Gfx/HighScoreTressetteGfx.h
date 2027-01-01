#ifndef _HIGHSCORE_TRESSETTE_GFX_H__
#define _HIGHSCORE_TRESSETTE_GFX_H__

#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>

#include <string>

#include "ErrorInfo.h"
#include "Traits.h"

using namespace traits;

class FadeAction;
class MusicManager;
class GameSettings;

namespace tressette {

typedef struct {
    std::string Name;
    uint16_t Score;
    uint8_t NumCard;
    uint16_t Wins;
    uint16_t Losts;
} ScoreInfo;

class HighScoreTressetteGfx {
    enum { NUMOFSCORE = 10 };
    enum eState {
        READY_TO_START,
        WAIT_FOR_FADING,
        INIT,
        IN_PROGRESS,
        IN_PROGRESS_WAIT,
        DONE,
        TERMINATED
    };

   public:
    HighScoreTressetteGfx();
    ~HighScoreTressetteGfx();
    LPErrInApp Load();
    LPErrInApp Save();
    LPErrInApp SaveScoreWin(const std::string& playerName);
    LPErrInApp SaveScoreLost(const std::string& playerName);
    LPErrInApp Show(SDL_Surface* screen, SDL_Surface* pSurfTitle,
                    UpdateScreenCb& fnUpdateScreen);
    LPErrInApp HandleEvent(SDL_Event* pEvent);
    LPErrInApp HandleIterate(bool& done);
    bool IsOngoing() { return (_state != READY_TO_START); }
    void Reset() { _state = READY_TO_START; }
    void UpdateScreen(SDL_Surface* pScreen);

   private:
    int findOrAddPlayer(const std::string& name, bool isWin);
    void sortScores();

   private:
    ScoreInfo _scoreInfo[NUMOFSCORE];
    FadeAction* _p_FadeAction;
    UpdateScreenCb _fnUpdateScreen;
    SDL_Surface* _p_surfScreen;
    SDL_Surface* _p_SurfTitle;
    eState _state;
    GameSettings* _p_GameSettings;
    MusicManager* _p_MusicManager;
    bool _ignoreMouseEvent;
    Uint64 _start_time;
    eState _stateAfter;
    Uint64 _lastUpTimestamp;
};

}  // namespace tressette

#endif
