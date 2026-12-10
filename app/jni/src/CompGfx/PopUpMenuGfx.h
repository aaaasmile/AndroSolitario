#ifndef POPUP_MENUGFX_H__
#define POPUP_MENUGFX_H__

#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>

#include "Config.h"

class PopUpMenuGfx {
    typedef std::vector<STRING> VCT_STRING;

   public:
    PopUpMenuGfx();
    ~PopUpMenuGfx();

    void Show(SDL_Rect* pRect, SDL_Surface* pScreen, TTF_Font* pFont);
    void HandleEvent(SDL_Event* pEvent, const SDL_Point& targetPos);
    void DrawCtrl(SDL_Surface* pScreen);
    void AddLineText(LPCSTR strLine);
    int GetSlectedIndex() { return _currDataIndex; }
    bool MenuIsSelected() { return _menuSelected; }

   private:
    SDL_Rect _msgBox;
    SDL_Surface* _p_SurfBar;
    TTF_Font* _p_FontText;
    SDL_Color _colorCurrent;
    bool _terminated;
    VCT_STRING _vctDataStrings;
    int _currDataIndex;
    bool _menuSelected;
};

#endif
