#include "PopUpMenuGfx.h"

#include "GfxUtil.h"

PopUpMenuGfx::PopUpMenuGfx() {
    _p_FontText = 0;
    _p_SurfBar = 0;
    _terminated = false;
    _currDataIndex = 0;
    _menuSelected = true;
}

PopUpMenuGfx::~PopUpMenuGfx(void) {
    if (_p_SurfBar) {
        SDL_DestroySurface(_p_SurfBar);
        _p_SurfBar = NULL;
    }
}

void PopUpMenuGfx::Show(SDL_Rect* pRect, SDL_Surface* pScreen,
                        TTF_Font* pFont) {
    SDL_assert(pRect);
    SDL_assert(pScreen && pFont);
    _msgBox = *pRect;
    _p_FontText = pFont;
    if (_p_SurfBar) {
        SDL_DestroySurface(_p_SurfBar);
    }
    _p_SurfBar = GFX_UTIL::SDL_CreateRGBSurface(_msgBox.w, _msgBox.h,
                                                 32, 0, 0, 0, 0);
    SDL_FillSurfaceRect(_p_SurfBar, NULL,
                        SDL_MapRGBA(SDL_GetPixelFormatDetails(pScreen->format),
                                    NULL, 40, 0, 0, 0));

    SDL_SetSurfaceBlendMode(_p_SurfBar, SDL_BLENDMODE_BLEND);
    SDL_SetSurfaceAlphaMod(_p_SurfBar, 125);

    _colorCurrent = GFX_UTIL_COLOR::White;
}

void PopUpMenuGfx::HandleEvent(SDL_Event* pEvent, const SDL_Point& targetPos) {
    if (pEvent->type == SDL_EVENT_KEY_DOWN) {
        if (pEvent->key.key == SDLK_RETURN) {
            // key on focus
            _terminated = true;
        } else if (pEvent->key.key == SDLK_ESCAPE) {
            _terminated = true;
            _menuSelected = false;
        }
    }
    if (pEvent->type == SDL_EVENT_MOUSE_MOTION) {
        // move the current selection in the menu
        if (pEvent->motion.x >= _msgBox.x &&
            pEvent->motion.x <= _msgBox.x + _msgBox.h &&
            pEvent->motion.y >= _msgBox.y &&
            pEvent->motion.y <= _msgBox.y + _msgBox.h) {
            int iEmptySpaceOn_Y = 7;
            int tx, ty;
            TTF_GetStringSize(_p_FontText, _vctDataStrings[0].c_str(), 0, &tx,
                              &ty);
            // mouse inside the menu
            for (Uint32 i = 0; i < _vctDataStrings.size(); i++) {
                if (pEvent->motion.y >=
                        (Sint32)((ty + iEmptySpaceOn_Y) * i + _msgBox.y) &&
                    pEvent->motion.y <=
                        (Sint32)(iEmptySpaceOn_Y +
                                 (ty + iEmptySpaceOn_Y) * (i + 1) +
                                 _msgBox.y)) {
                    // i is the selected index
                    _currDataIndex = i;
                    break;
                }
            }
            _menuSelected = true;
        } else {
            _menuSelected = false;
        }
    }
    if (pEvent->type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
        _terminated = true;
    }
}

void PopUpMenuGfx::DrawCtrl(SDL_Surface* pScreen) {
    if (_vctDataStrings.size() == 0) {
        return;
    }

    _terminated = false;
    _menuSelected = true;

    // search the max string len
    int iMaxIndex = 0;
    int iMaxLen = 0;
    for (Uint32 i = 0; i < _vctDataStrings.size(); i++) {
        int iLenCurr = (int)_vctDataStrings[i].length();
        if (iLenCurr > iMaxLen) {
            iMaxIndex = i;
            iMaxLen = iLenCurr;
        }
    }

    int iEmptySpaceOn_Y = 7;
    int tx, ty;
    TTF_GetStringSize(_p_FontText, _vctDataStrings[iMaxIndex].c_str(), 0, &tx,
                      &ty);
    // resize control to best fit the text
    int iNew_W = tx + 5;
    int iNew_H = (int)((ty + iEmptySpaceOn_Y) * _vctDataStrings.size() +
                       iEmptySpaceOn_Y);

    if (iNew_W < 100)
        iNew_W = 100;

    _msgBox.w = iNew_W;
    _msgBox.h = iNew_H;

    // fit the box in the screen: change position if it is clipped
    if ((_msgBox.h + _msgBox.y) > pScreen->h) {
        _msgBox.y = pScreen->h - _msgBox.h - 5;
    }
    if ((_msgBox.w + _msgBox.y) > pScreen->w) {
        _msgBox.x = pScreen->w - _msgBox.w - 5;
    }

    // the menu box
    GFX_UTIL::DrawStaticSpriteEx(pScreen, 0, 0, _msgBox.w, _msgBox.h,
                                 _msgBox.x, _msgBox.y, _p_SurfBar);

    if (_menuSelected) {
        // draw selected bar
        SDL_Rect rectHeader;
        rectHeader.x = _msgBox.x + 1;
        rectHeader.y = _msgBox.y +
                       (ty + iEmptySpaceOn_Y) * _currDataIndex +
                       iEmptySpaceOn_Y;
        rectHeader.h = ty;
        rectHeader.w = _msgBox.w - 1;
        SDL_FillSurfaceRect(
            pScreen, &rectHeader,
            SDL_MapRGB(SDL_GetPixelFormatDetails(pScreen->format), NULL, 255, 0,
                       0));
    }

    // draw the text
    for (Uint32 i = 0; i < _vctDataStrings.size(); i++) {
        STRING strText = _vctDataStrings[i];

        int iXOffSet = 5;
        int iYOffset = iEmptySpaceOn_Y + i * (ty + iEmptySpaceOn_Y);

        GFX_UTIL::DrawString(pScreen, strText.c_str(), _msgBox.x + iXOffSet,
                             _msgBox.y + iYOffset, _colorCurrent,
                             _p_FontText);
    }

    // draw border
    GFX_UTIL::DrawRect(pScreen, _msgBox.x - 1, _msgBox.y - 1,
                       _msgBox.x + _msgBox.w + 1,
                       _msgBox.y + _msgBox.h + 1, GFX_UTIL_COLOR::Gray);
    GFX_UTIL::DrawRect(pScreen, _msgBox.x - 2, _msgBox.y - 2,
                       _msgBox.x + _msgBox.w + 2,
                       _msgBox.y + _msgBox.h + 2,
                       GFX_UTIL_COLOR::Black);
    GFX_UTIL::DrawRect(pScreen, _msgBox.x, _msgBox.y,
                       _msgBox.x + _msgBox.w,
                       _msgBox.y + _msgBox.h, _colorCurrent);
}

void PopUpMenuGfx::AddLineText(LPCSTR strLine) {
    _vctDataStrings.push_back(strLine);
}
