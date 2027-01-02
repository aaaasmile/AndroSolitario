#include "ExpanderGfx.h"

#include <algorithm>

#include "GameSettings.h"
#include "GfxUtil.h"

static const int CHEVRON_THICKNESS = 3;
static const Uint8 BACKGROUND_ALPHA = 127;

static bool isPointInsideCtrl(const SDL_Rect& rct, const SDL_Point& pt) {
    return pt.x >= rct.x && pt.x <= rct.x + rct.w && pt.y >= rct.y &&
           pt.y <= rct.y + rct.h;
}

ExpanderGfx::ExpanderGfx() {
    _p_Background = NULL;
    _p_GameSettings = GameSettings::GetSettings();
    _butID = 0;
    _mouseState = MouseState::OUTSIDE;
    _visibleState = INVISIBLE;
    _rctCtrl = {0, 0, 0, 0};
    _enabled = true;
    _isExpanded = false;
    _fncbClickEvent.tc = NULL;
    _fncbClickEvent.self = NULL;
}

ExpanderGfx::~ExpanderGfx() { SDL_DestroySurface(_p_Background); }

LPErrInApp ExpanderGfx::Initialize(const SDL_Rect& rct, int butID,
                                   const ClickCb& fncbClickEvent) {
    _fncbClickEvent = fncbClickEvent;
    _rctCtrl = rct;
    _butID = butID;

    SDL_DestroySurface(_p_Background);
    _p_Background =
        GFX_UTIL::SDL_CreateRGBSurface(rct.w, rct.h, 32, 0, 0, 0, 0);
    if (_p_Background == NULL) {
        return ERR_UTIL::ErrorCreate("Cannot create expander surface: %s",
                                     SDL_GetError());
    }
    SDL_SetSurfaceBlendMode(_p_Background, SDL_BLENDMODE_BLEND);
    SDL_SetSurfaceAlphaMod(_p_Background, BACKGROUND_ALPHA);
    return NULL;
}

void ExpanderGfx::SetPosition(int x, int y) {
    _rctCtrl.x = x;
    _rctCtrl.y = y;
}

bool ExpanderGfx::MouseMove(SDL_Event* pEvent, const SDL_Point& targetPos) {
    if (_p_GameSettings->InputType == InputTypeEnum::TouchWithoutMouse) {
        return false;
    }
    const MouseState previous = _mouseState;
    _mouseState = isActive() && isPointInsideCtrl(_rctCtrl, targetPos)
                      ? MouseState::INSIDE
                      : MouseState::OUTSIDE;
    return previous != _mouseState;
}

bool ExpanderGfx::MouseUp(SDL_Event* pEvent, const SDL_Point& targetPos) {
    if (_p_GameSettings->InputType == InputTypeEnum::TouchWithoutMouse) {
        return false;
    }
    if (!isActive() || !isPointInsideCtrl(_rctCtrl, targetPos)) {
        return false;
    }
    toggle();
    return true;
}

void ExpanderGfx::FingerDown(SDL_Event* pEvent) {
    if (!isActive()) {
        return;
    }
    SDL_Point pt;
    _p_GameSettings->GetTouchPoint(pEvent->tfinger, &pt);
    if (isPointInsideCtrl(_rctCtrl, pt)) {
        toggle();
    }
}

void ExpanderGfx::toggle() {
    _isExpanded = !_isExpanded;
    if (_fncbClickEvent.tc != NULL) {
        (_fncbClickEvent.tc)->Click(_fncbClickEvent.self, _butID);
    }
}

void ExpanderGfx::Draw(SDL_Surface* pScreen) {
    if (!isActive() || _p_Background == NULL) {
        return;
    }
    const bool isMouseInside = _mouseState == MouseState::INSIDE;
    SDL_FillSurfaceRect(
        _p_Background, NULL,
        SDL_MapRGB(SDL_GetPixelFormatDetails(_p_Background->format), NULL,
                   isMouseInside ? 255 : 0, 0, 0));
    GFX_UTIL::DrawStaticSpriteEx(pScreen, 0, 0, _rctCtrl.w, _rctCtrl.h,
                                 _rctCtrl.x, _rctCtrl.y, _p_Background);
    GFX_UTIL::DrawRect(pScreen, _rctCtrl.x, _rctCtrl.y, _rctCtrl.x + _rctCtrl.w,
                       _rctCtrl.y + _rctCtrl.h, GFX_UTIL_COLOR::Gray);
    drawChevron(pScreen,
                isMouseInside ? GFX_UTIL_COLOR::Orange : GFX_UTIL_COLOR::White);
}

// It points to where the border goes with the next click: up when the panel is
// collapsed, down when it is expanded
void ExpanderGfx::drawChevron(SDL_Surface* pScreen,
                              const SDL_Color& color) const {
    const int armSize = std::min(_rctCtrl.w, _rctCtrl.h) * 2 / 5;
    const int centerX = _rctCtrl.x + _rctCtrl.w / 2;
    const int topY =
        _rctCtrl.y + (_rctCtrl.h - armSize - CHEVRON_THICKNESS) / 2 + 1;
    const Uint32 pixel = SDL_MapRGB(SDL_GetPixelFormatDetails(pScreen->format),
                                    NULL, color.r, color.g, color.b);
    for (int i = 0; i <= armSize; i++) {
        const int y = topY + (_isExpanded ? armSize - i : i);
        GFX_UTIL::FillRect(pScreen, centerX - i, y, 1, CHEVRON_THICKNESS,
                           pixel);
        GFX_UTIL::FillRect(pScreen, centerX + i, y, 1, CHEVRON_THICKNESS,
                           pixel);
    }
}
