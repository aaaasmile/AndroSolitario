#ifndef APPGFX__H
#define APPGFX__H

#ifdef _WINDOWS
#pragma warning(disable : 4786)
#endif

#include <SDL3/SDL.h>

#include <stack>
#include <string>

#include "ErrorInfo.h"
#include "GameSettings.h"
#include "Traits.h"

class MusicManager;
class MenuMgr;
class GameSelector;
class GameHelp;

using namespace traits;

class AppGfx {
   public:
    AppGfx();
    ~AppGfx();

    LPErrInApp Init();
    LPErrInApp MainLoopEvent(SDL_Event* pEvent, SDL_AppResult& res);
    LPErrInApp MainLoopIterate();
    std::string GetPlayerName() { return _p_GameSettings->PlayerName; }
    void SetPlayerName(std::string strVal) {
        _p_GameSettings->PlayerName = strVal;
    }
    void ParseCmdLine(int argc, char* argv[], SDL_AppResult& res);
    LPErrInApp LeaveMenu();
    LPErrInApp EnterMenu(MenuItemEnum menuItem);
    LPErrInApp SettingsChanged(bool backGroundChanged, bool languageChanged);
    LPErrInApp ChangeSceneBackground(SDL_Surface** ppSceneBackground);
    LPErrInApp ChangeGameSceneBackground();
    void UpdateScreen(SDL_Surface* pScreen);
    LPErrInApp updateComponentsScreen();
    void RenderTexture(SDL_Texture* pScreenTexture);

   private:
    LPErrInApp startGameLoop();
    LPErrInApp createWindow();
    LPErrInApp selectLayout(int w, int h);
    LPErrInApp createScreenLayout();
    void terminate();
    LPErrInApp loadProfile();
    void loadHighScore();
    void updateScreenTexture();
    void presentPendingScreen();
    LPErrInApp showHelp();
    LPErrInApp showCredits();
    LPErrInApp showHighScore();
    LPErrInApp showGeneralOptions();
    void backToMenuRootWithMusic();
    void backToMenuRootSameMusic();
    void transformMouseToTarget(int windowX, int windowY,
                                SDL_Point* pTargetPos);

    MenuDelegator prepMenuDelegator();
    OptionDelegator prepOptionDelegator();
    UpdateScreenCb prepScreenUpdater();

    void clearBackground();
    LPErrInApp loadSceneBackground(SDL_Surface** ppSceneBackground,
                                   SceneBackgroundContext context);

   private:
    SDL_Surface* _p_Screen;
    SDL_Surface* _p_SceneBackground;
    SDL_Surface* _p_GameSceneBackground;
    SDL_Surface* _p_OptionsSceneBackground;
    SDL_Surface* _p_CreditTitle;
    SDL_Texture* _p_ScreenTexture;
    SDL_Window* _p_Window;
    SDL_Renderer* _p_sdlRenderer;
    GameSettings* _p_GameSettings;
    GameSelector* _p_GameSelector;
    MusicManager* _p_MusicManager;
    HighScoreGfxCb _p_HighScore;
    CreditsGfxCb _p_Credits;
    bool _highScoreLoaded;
    MenuMgr* _p_MenuMgr;
    OptionsGfxCb _p_OptGfx;
    GameHelp* _p_GameHelp;

    int _Bpp;
    bool _fullScreen;
    std::stack<MenuItemEnum> _histMenu;
    Uint64 _lastMainLoopticks;
    // set when the screen texture was presented; once the screen has been
    // idle for a short time, the main loop presents it once more, so that the
    // last frame of a fast burst of presents reaches the window
    bool _isPresentPending;
    Uint64 _lastPresentTicks;
    GameGfxCb _fnGameGfxCb;
};

#endif
