#ifndef _BALLOON_GFX_H
#define _BALLOON_GFX_H

#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>
#include "Config.h"

class BalloonGfx  
{
public:
    enum eStyle
    {
        ARROW_DWN_LEFT,
        ARROW_DWN_RIGHT,
        ARROW_UP
    };
public:
	BalloonGfx();
	virtual ~BalloonGfx();

    void Initialize(SDL_Rect* pRect, SDL_Surface* pImageBall, TTF_Font* pFont, int alphaVal);
    void SetStyle(eStyle eVal, SDL_Surface* pImageArrow);
    void Draw(SDL_Surface* pScreen);
    void StartShow(LPCSTR lpszText);
    void StartShow(LPCSTR lpszText, Uint32 uiTick);
    void Disable();
    // Returns true when the balloon changed its visibility (it has just been
    // started or its show time is elapsed) and the scene has to be redrawn.
    bool Iterate();
    bool IsVisible() const { return _isVisible; }

private:
    void    startshow(LPCSTR lpszText, Uint32 uiTick);

private:
    SDL_Rect      _destWin;
    SDL_Rect      _arrowWin;
    SDL_Surface*  _p_ImageBall;
    SDL_Surface*  _p_ImageArrow;
    STRING        _text;
    STRING        _text2;
    Uint32        _initTick;
    Uint32        _showTick;
    TTF_Font*	  _p_FontText;
    SDL_Color     _colorCurrent;
    eStyle        _style;
	int           _alphaVal;
    bool          _isVisible;
    bool          _needRedraw;
};

#endif
