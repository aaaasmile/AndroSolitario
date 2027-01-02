#ifndef _EXPANDER_GFX_H
#define _EXPANDER_GFX_H

#include <SDL3/SDL.h>

#include "Config.h"
#include "ErrorInfo.h"
#include "Traits.h"

using namespace traits;
class GameSettings;

// A bar with a chevron, placed on the top border of a panel that grows upward.
// A click changes the expanded state and then calls the Click trait: the owner
// reads IsExpanded() and changes its panel.
class ExpanderGfx {
   public:
    enum VisbleState { VISIBLE, INVISIBLE };
    enum MouseState { OUTSIDE, INSIDE };

    ExpanderGfx();
    ~ExpanderGfx();

    // The expanded state is not changed
    LPErrInApp Initialize(const SDL_Rect& rct, int butID,
                          const ClickCb& fncbClickEvent);
    void SetPosition(int x, int y);
    bool MouseMove(SDL_Event* pEvent, const SDL_Point& targetPos);
    bool MouseUp(SDL_Event* pEvent, const SDL_Point& targetPos);
    void FingerDown(SDL_Event* pEvent);
    void Draw(SDL_Surface* pScreen);
    void Enable(bool val) { _enabled = val; }
    void SetVisibleState(VisbleState val) { _visibleState = val; }
    void SetExpanded(bool val) { _isExpanded = val; }
    bool IsExpanded() const { return _isExpanded; }
    void GetRect(SDL_Rect& rect) const { rect = _rctCtrl; }

   private:
    bool isActive() const { return _visibleState == VISIBLE && _enabled; }
    void toggle();
    void drawChevron(SDL_Surface* pScreen, const SDL_Color& color) const;

   private:
    SDL_Surface* _p_Background;
    GameSettings* _p_GameSettings;
    int _butID;
    MouseState _mouseState;
    VisbleState _visibleState;
    SDL_Rect _rctCtrl;
    bool _enabled;
    bool _isExpanded;
    ClickCb _fncbClickEvent;
};

#endif
