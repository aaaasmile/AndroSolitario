
#include "BalloonGfx.h"

#include "GfxUtil.h"

BalloonGfx::BalloonGfx() {
    _initTick = 0;
    _p_ImageBall = NULL;
    _showTick = 0;
    _p_FontText = NULL;
    _p_ImageArrow = NULL;
    _alphaVal = -1;
    _isVisible = false;
    _needRedraw = false;
}

BalloonGfx::~BalloonGfx() {
    // _p_ImageBall and _p_ImageArrow are destroyed from callee
}

void BalloonGfx::Initialize(SDL_Rect* pRect, SDL_Surface* pImageBall, 
                            TTF_Font* pFont, int alphaVal) {
    _destWin = *pRect;
    _alphaVal = alphaVal;
    _p_ImageBall = pImageBall;

    SDL_SetSurfaceBlendMode(_p_ImageBall, SDL_BLENDMODE_BLEND);
    SDL_SetSurfaceAlphaMod(_p_ImageBall, alphaVal);

    _colorCurrent = GFX_UTIL_COLOR::Black;
    _p_FontText = pFont;
}

void BalloonGfx::SetStyle(eStyle eVal, SDL_Surface* pImageArrow) {
    SDL_assert(_alphaVal != -1);
    
    _style = eVal;
    _p_ImageArrow = pImageArrow;

    SDL_SetSurfaceBlendMode(_p_ImageArrow, SDL_BLENDMODE_BLEND);
    SDL_SetSurfaceAlphaMod(_p_ImageArrow, _alphaVal);

    int iXbody_middle = (_destWin.x + _destWin.w / 2);

    _arrowWin.w = _p_ImageArrow->w;
    _arrowWin.h = _p_ImageArrow->h;
    if (_style == ARROW_DWN_LEFT || _style == ARROW_DWN_RIGHT) {
        _arrowWin.x = iXbody_middle - _p_ImageArrow->w / 2;
        _arrowWin.y = _destWin.y + _destWin.h;
    } else if (_style == ARROW_UP) {
        _arrowWin.x = iXbody_middle - _p_ImageArrow->w / 2;
        _arrowWin.y = _destWin.y - _p_ImageArrow->h;
    }
}

bool BalloonGfx::Iterate() {
    if (_isVisible) {
        Uint32 uiNowTime = SDL_GetTicks();
        if ((uiNowTime - _initTick) > _showTick) {
            _isVisible = false;
            _needRedraw = true;
        }
    }
    bool res = _needRedraw;
    _needRedraw = false;
    return res;
}

void BalloonGfx::Disable() {
    if (_isVisible) {
        _isVisible = false;
        _needRedraw = true;
    }
}

void BalloonGfx::Draw(SDL_Surface* pScreen) {
    if (!_isVisible) {
        return;
    }
    Uint32 uiNowTime = SDL_GetTicks();
    if ((uiNowTime - _initTick) > _showTick) {
        return;
    }
    int tx, ty;
    TTF_GetStringSize(_p_FontText, _text.c_str(), 0, &tx, &ty);

    // each line is centered horizontally on its own width
    int iXOffSet = (_destWin.w - tx) / 2;
    if (iXOffSet < 0) {
        iXOffSet = 1;
    }
    int iYOffset = (_destWin.h - ty) / 2 - 10;

    int iXOffSet2 = iXOffSet;
    if (_text2.length() > 0) {
        int tx2, ty2;
        TTF_GetStringSize(_p_FontText, _text2.c_str(), 0, &tx2, &ty2);
        iXOffSet2 = (_destWin.w - tx2) / 2;
        if (iXOffSet2 < 0) {
            iXOffSet2 = 1;
        }
    }

    // draw body
    SDL_BlitSurface(_p_ImageBall, NULL, pScreen, &_destWin);
    // draw arrow
    SDL_BlitSurface(_p_ImageArrow, NULL, pScreen, &_arrowWin);

    // text
    GFX_UTIL::DrawString(pScreen, _text.c_str(), _destWin.x + iXOffSet,
                         _destWin.y + iYOffset, _colorCurrent, _p_FontText);

    if (_text2.length() > 0) {
        GFX_UTIL::DrawString(
            pScreen, _text2.c_str(), _destWin.x + iXOffSet2,
            _destWin.y + 2 * iYOffset + 10, _colorCurrent, _p_FontText);
    }
}

void BalloonGfx::StartShow(LPCSTR lpszText) { startshow(lpszText, 2500); }

void BalloonGfx::StartShow(LPCSTR lpszText, Uint32 uiTick) {
    startshow(lpszText, uiTick);
}

void BalloonGfx::startshow(LPCSTR lpszText, Uint32 uiTick) {
    if (uiTick == 0) {
        Disable();
        return;
    }
    _isVisible = true;
    _needRedraw = true;
    _text2 = "";
    _initTick = SDL_GetTicks();
    _showTick = uiTick;
    _text = lpszText;
    if (_text.length() > 12) {
        // line too long: split it in two at the space nearest to the middle,
        // so that both lines have a similar length
        size_t middle = _text.length() / 2;
        size_t posBefore = _text.rfind(' ', middle);
        size_t posAfter = _text.find(' ', middle);
        size_t posSpace = STRING::npos;
        if (posBefore == STRING::npos) {
            posSpace = posAfter;
        } else if (posAfter == STRING::npos) {
            posSpace = posBefore;
        } else {
            posSpace =
                (middle - posBefore <= posAfter - middle) ? posBefore : posAfter;
        }
        if (posSpace != STRING::npos) {
            _text2 = _text.substr(posSpace + 1);
            _text = _text.substr(0, posSpace);
        }
    }
}
