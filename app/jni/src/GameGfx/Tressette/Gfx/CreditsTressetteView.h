#ifndef CREDITS_TRESSETTE_VIEW_H__
#define CREDITS_TRESSETTE_VIEW_H__

#include <SDL3/SDL.h>

#include "ErrorInfo.h"
#include "Traits.h"

using namespace traits;

class FadeAction;
class GameSettings;
class MusicManager;

namespace tressette {

class CreditsTressetteView {
    enum eState {
        READY_TO_START,
        WAIT_FOR_FADING,
        INIT,
        IN_PROGRESS,
        DONE,
        TERMINATED
    };

   public:
    CreditsTressetteView();
    ~CreditsTressetteView();

    void Show(SDL_Surface* pScreen, SDL_Surface* pSurfTitle,
              UpdateScreenCb& fnUpdateScreen);
    void UpdateScreen(SDL_Surface* pScreen);
    LPErrInApp HandleEvent(SDL_Event* pEvent);
    LPErrInApp HandleIterate(bool& done);
    bool IsOngoing() { return (_state != READY_TO_START); }
    void Reset() { _state = READY_TO_START; }

   private:
    void draw_text(const char* str);

    FadeAction* _p_FadeAction;
    bool _ignoreMouseEvent;
    GameSettings* _p_GameSettings;
    MusicManager* _p_MusicManager;
    UpdateScreenCb _fnUpdateScreen;
    SDL_Surface* _p_surfScreen;
    SDL_Surface* _p_SurfTitle;

    eState _state;
    eState _stateAfter;
    uint32_t _scroll;
    uint32_t _line;
    Uint64 _start_time;
    Uint64 _lastUpTimestamp;
};

}  // namespace tressette

#endif
