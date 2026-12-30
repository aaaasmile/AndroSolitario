#include "ButtonGfx.h"

#include "GameSettings.h"
#include "GfxUtil.h"

static bool IsPointInsideCtrl(const SDL_Rect& rct, const SDL_Point& pt) {
    if (pt.x >= rct.x && pt.x <= rct.x + rct.w && pt.y >= rct.y &&
        pt.y <= rct.y + rct.h) {
        return true;
    }
    return false;
}

ButtonGfx::ButtonGfx() {
    _visibleState = INVISIBLE;
    _p_fontText = 0;
    _butID = 0;
    _enabled = true;
    _p_buttonSurface = 0;
    _mouseIsDown = false;
    _buttonType = TEXT_BUTTON;
    _mouseState = MouseState::OUTSIDE;
    _p_GameSettings = GameSettings::GetSettings();
    _normalTextColor = GFX_UTIL_COLOR::White;
}

ButtonGfx::~ButtonGfx() {
    if (_p_buttonSurface) {
        SDL_DestroySurface(_p_buttonSurface);
        _p_buttonSurface = NULL;
    }
}

void ButtonGfx::Initialize(SDL_Rect* pRect, SDL_Surface* pScreen,
                           TTF_Font* pFont, int iButID,
                           ClickCb& fncbClickEvent) {
    _fncbClickEvent = fncbClickEvent;
    _rctButton = *pRect;

    if (_p_buttonSurface) {
        SDL_DestroySurface(_p_buttonSurface);
        _p_buttonSurface = NULL;
    }
    _p_buttonSurface = GFX_UTIL::SDL_CreateRGBSurface(
        _rctButton.w, _rctButton.h, 32, 0, 0, 0, 0);

    SDL_FillSurfaceRect(_p_buttonSurface, NULL,
                        SDL_MapRGB(SDL_GetPixelFormatDetails(pScreen->format),
                                   NULL, 255, 0, 0));

    SDL_SetSurfaceBlendMode(_p_buttonSurface, SDL_BLENDMODE_BLEND);
    SDL_SetSurfaceAlphaMod(_p_buttonSurface, 127);
    _p_fontText = pFont;
    _butID = iButID;
    _mouseIsDown = false;
    _buttonType = TEXT_BUTTON;
}

void ButtonGfx::InitializeAsSymbol(SDL_Rect* pRect, SDL_Surface* pScreen,
                                   TTF_Font* pFont, int iButID,
                                   ClickCb& fncbClickEvent) {
    _fncbClickEvent = fncbClickEvent;
    _rctButton = *pRect;

    if (_p_buttonSurface) {
        SDL_DestroySurface(_p_buttonSurface);
        _p_buttonSurface = NULL;
    }
    _p_buttonSurface = GFX_UTIL::SDL_CreateRGBSurface(
        _rctButton.w, _rctButton.h, 32, 0, 0, 0, 0);

    SDL_FillSurfaceRect(_p_buttonSurface, NULL,
                        SDL_MapRGB(SDL_GetPixelFormatDetails(pScreen->format),
                                   NULL, 255, 0, 0));

    SDL_SetSurfaceBlendMode(_p_buttonSurface, SDL_BLENDMODE_BLEND);
    SDL_SetSurfaceAlphaMod(_p_buttonSurface, 127);
    _p_fontText = pFont;
    _butID = iButID;
    _mouseIsDown = false;
    _buttonType = SYMBOL_BT;
}

bool ButtonGfx::MouseMove(SDL_Event* pEvent, const SDL_Point& targetPos) {
    if (_p_GameSettings->InputType == InputTypeEnum::TouchWithoutMouse) {
        return false;
    }
    MouseState previous = _mouseState;
    if (_visibleState == VISIBLE && _enabled) {
        if (targetPos.x >= _rctButton.x &&
            targetPos.x <= _rctButton.x + _rctButton.w &&
            targetPos.y >= _rctButton.y &&
            targetPos.y <= _rctButton.y + _rctButton.h) {
            _mouseState = MouseState::INSIDE;
        } else {
            _mouseState = MouseState::OUTSIDE;
        }
    }

    return previous != _mouseState;
}

bool ButtonGfx::MouseDown(SDL_Event* pEvent, const SDL_Point& targetPos) {
    if (_p_GameSettings->InputType == InputTypeEnum::TouchWithoutMouse) {
        return false;
    }
    _mouseIsDown = false;
    if (_visibleState == VISIBLE && _enabled) {
        if (targetPos.x >= _rctButton.x &&
            targetPos.x <= _rctButton.x + _rctButton.w &&
            targetPos.y >= _rctButton.y &&
            targetPos.y <= _rctButton.y + _rctButton.h) {
            _mouseIsDown = true;
        }
    }
    return _mouseIsDown;
}

void ButtonGfx::FingerDown(SDL_Event* pEvent) {
    if (_visibleState != VISIBLE || !_enabled) {
        return;
    }
    SDL_Point pt;
    _p_GameSettings->GetTouchPoint(pEvent->tfinger, &pt);
    if (IsPointInsideCtrl(_rctButton, pt)) {
        if ((_fncbClickEvent.tc) != NULL)
            (_fncbClickEvent.tc)->Click(_fncbClickEvent.self, _butID);
    }
}

bool ButtonGfx::MouseUp(SDL_Event* pEvent, const SDL_Point& targetPos) {
    if (_p_GameSettings->InputType == InputTypeEnum::TouchWithoutMouse) {
        return false;
    }
    if (_visibleState == VISIBLE && _enabled) {
        if (IsPointInsideCtrl(_rctButton, targetPos)) {
            if ((_fncbClickEvent.tc) != NULL)
                (_fncbClickEvent.tc)->Click(_fncbClickEvent.self, _butID);
            _mouseState = MouseState::INSIDE;
        } else {
            _mouseState = MouseState::OUTSIDE;
        }
    }
    _mouseIsDown = false;
    return _mouseState == MouseState::INSIDE;
}

void ButtonGfx::DrawButton(SDL_Surface* pScreen) {
    if (_visibleState == INVISIBLE) {
        return;
    }
    if (!_enabled) {
        return;
    }

    SDL_Color colorText;
    // Remeber Mouse coordinate are on viewport, this is get with mouse move
    if (_mouseState == MouseState::INSIDE) {
        colorText = GFX_UTIL_COLOR::Orange;
    } else {
        colorText = _normalTextColor;
    }

    GFX_UTIL::DrawStaticSpriteEx(pScreen, 0, 0, _rctButton.w, _rctButton.h,
                                 _rctButton.x, _rctButton.y, _p_buttonSurface);
    int tx = 0;
    int ty = 0;
    if (_buttonType == TEXT_BUTTON) {
        TTF_GetStringSize(_p_fontText, _buttonText.c_str(), 0, &tx, &ty);
    } else {
        size_t len = 0;
        TTF_MeasureString(_p_fontText, _buttonText.c_str(), 1, _rctButton.w,
                          &tx, &len);
        // TRACE_DEBUG("TTF_MeasureString is tx: %d ty: %d \n", tx, hh);
        tx += 5;
        ty = 32;  // fixed symbol height!
    }

    int iXOffSet = (_rctButton.w - tx) / 2;
    if (iXOffSet < 0) {
        iXOffSet = 1;
    }
    int iYOffset = (_rctButton.h - ty) / 2;
    GFX_UTIL::DrawString(pScreen, _buttonText.c_str(), _rctButton.x + iXOffSet,
                         _rctButton.y + iYOffset, colorText, _p_fontText);

    // draw border
    GFX_UTIL::DrawRect(pScreen, _rctButton.x - 1, _rctButton.y - 1,
                       _rctButton.x + _rctButton.w + 1,
                       _rctButton.y + _rctButton.h + 1, GFX_UTIL_COLOR::Gray);
    GFX_UTIL::DrawRect(pScreen, _rctButton.x - 2, _rctButton.y - 2,
                       _rctButton.x + _rctButton.w + 2,
                       _rctButton.y + _rctButton.h + 2, GFX_UTIL_COLOR::Black);
    GFX_UTIL::DrawRect(pScreen, _rctButton.x, _rctButton.y,
                       _rctButton.x + _rctButton.w, _rctButton.y + _rctButton.h,
                       colorText);
}
