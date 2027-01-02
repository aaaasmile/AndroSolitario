#include "AppGfx.h"

#include <SDL3_image/SDL_image.h>
#include <SDL3_ttf/SDL_ttf.h>
#include <fcntl.h>
#include <limits.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>

#include "Config.h"
#include "ErrorInfo.h"
#include "GameHelp.h"
#include "GameSelector.h"
#include "GfxUtil.h"
#include "MenuMgr.h"
#include "MusicManager.h"

static const char* g_lpszIconProgFile = DATA_PREFIX "images/icona_asso.bmp";
static const Uint8 kGreenBackgroundValue = 128;

typedef struct ResolutionMgr {
    int targetWidth, targetHeight;
    int displayWidth, displayHeight;
    float scale;
    bool isDev;
    SDL_FRect viewport = {0.0, 0.0, 0.0, 0.0};
}* LPResolutionMgr;

static void resolutionMgr_UpdateViewport(ResolutionMgr& rm, int w, int h) {
    rm.displayWidth = w;
    rm.displayHeight = h;

    float scaledWidth = rm.targetWidth * rm.scale;
    float scaledHeight = rm.targetHeight * rm.scale;
    // Centered X, Centered Y
    rm.viewport.x = (rm.displayWidth - scaledWidth) * 0.5f;
    rm.viewport.y = (rm.displayHeight - scaledHeight) * 0.5f;
    rm.viewport.w = scaledWidth;
    rm.viewport.h = scaledHeight;

    TRACE_DEBUG(
        "[UpdateViewport] Resize win, new width %d, height %d, using scale %f, "
        "viewport_w=%f, viewport_h=%f "
        "\n",
        w, h, rm.scale, rm.viewport.w, rm.viewport.h);
}

static void resolutionMgr_InitScaledPortraitDev(ResolutionMgr& rm) {
    TRACE("[rm - InitScaledPortraitDev] scaled Portrait DEV mode \n");
    // this is used in a WSL desktop app to get the narrow portrait mode on
    // desktop typically to develop the portrait mode on the PC
    rm.targetWidth = 720;
    rm.targetHeight = 1280;
    rm.isDev = true;
    rm.scale = 0.7;
    rm.displayWidth = (int)(rm.targetWidth * rm.scale);
    rm.displayHeight = (int)(rm.targetHeight * rm.scale);
    resolutionMgr_UpdateViewport(rm, rm.displayWidth, rm.displayHeight);
}

static void resolutionMgr_InitLandscape(ResolutionMgr& rm) {
    TRACE("[rm - InitLandscape] Landscape mode \n");
    // for the desktop
    rm.targetWidth = 1024;
    rm.targetHeight = 768;
    rm.scale = 1.0;
    rm.isDev = false;
    rm.displayWidth = rm.targetWidth;
    rm.displayHeight = rm.targetHeight;
}

static void resolutionMgr_InitNarrowPortrait(ResolutionMgr& rm) {
    TRACE("[rm - InitNarrowPortrait] narrow portrait mode \n");
    // for the Phone
    rm.targetWidth = 720;
    rm.targetHeight = 1280;
    rm.scale = 1.0;
    rm.isDev = false;
    rm.displayWidth = rm.targetWidth;
    rm.displayHeight = rm.targetHeight;
}

static void resolutionMgr_InitWidePortrait(ResolutionMgr& rm) {
    TRACE("[rm - InitWidePortrait] wide portrait mode \n");
    // for the Tablet
    rm.targetWidth = 800;
    rm.targetHeight = 1024;
    rm.scale = 1.0;
    rm.isDev = false;
    rm.displayWidth = rm.targetWidth;
    rm.displayHeight = rm.targetHeight;
}

static void resolutionMgr_calcScale(ResolutionMgr& rm, int w, int h) {
    float scale_x = (float)w / (float)rm.targetWidth;
    float scale_y = (float)h / (float)rm.targetHeight;
    rm.scale = std::min(scale_x, scale_y);
}

static void resolutionMgr_SetNarrowPortrait(ResolutionMgr& rm, int w, int h) {
    TRACE_DEBUG("[SetNarrowPortrait] with w: %d, h: %d \n", w, h);
    rm.targetWidth = 720;
    rm.targetHeight = 1280;
    resolutionMgr_calcScale(rm, w, h);
    resolutionMgr_UpdateViewport(rm, w, h);
}

static void resolutionMgr_SetWidePortrait(ResolutionMgr& rm, int w, int h) {
    TRACE_DEBUG("[SetWidePortrait] with w: %d, h: %d \n", w, h);
    rm.targetWidth = 800;
    rm.targetHeight = 1024;
    resolutionMgr_calcScale(rm, w, h);
    resolutionMgr_UpdateViewport(rm, w, h);
}

static void resolutionMgr_SetLandscape(ResolutionMgr& rm, int w, int h) {
    TRACE_DEBUG("[SetLandscape] with w: %d, h: %d \n", w, h);
    rm.targetWidth = 1024;
    rm.targetHeight = 768;
    resolutionMgr_calcScale(rm, w, h);
    resolutionMgr_UpdateViewport(rm, w, h);
}

static ResolutionMgr g_ResolutionMgr;

// Vertical part of the window not covered by the system bars. Since Android 15
// the window is always drawn also behind them. The left and right insets are
// ignored because they are only the area of the back gesture.
static void getVisibleVerticalArea(SDL_Window* pWindow, int h, int* pTop,
                                   int* pHeight) {
    *pTop = 0;
    *pHeight = h;
#ifdef ANDROID
    SDL_Rect safeRect;
    if (SDL_GetWindowSafeArea(pWindow, &safeRect) && safeRect.y >= 0 &&
        safeRect.h > 0 && safeRect.y + safeRect.h <= h) {
        *pTop = safeRect.y;
        *pHeight = safeRect.h;
    }
#endif
}

AppGfx::AppGfx() {
    _p_Window = NULL;
    _p_ScreenTexture = NULL;
    _fnGameGfxCb.self = NULL;
    _fnGameGfxCb.tc = NULL;
    _p_SceneBackground = NULL;
    _p_GameSceneBackground = NULL;
    _p_OptionsSceneBackground = NULL;
    _p_Screen = NULL;
    _lastMainLoopticks = 0;
    _isPresentPending = false;
    _lastPresentTicks = 0;
    _Bpp = 0;
    _p_MusicManager = NULL;
    _p_CreditTitle = NULL;
    _fullScreen = false;
    _p_GameSettings = GameSettings::GetSettings();
    _p_MenuMgr = NULL;
    _p_Credits.tc = NULL;
    _p_Credits.self = NULL;
    _p_OptGfx.tc = NULL;
    _p_OptGfx.self = NULL;
    _p_HighScore.tc = NULL;
    _p_HighScore.self = NULL;
    _highScoreLoaded = false;
    _p_GameSelector = CreateGameSelector();
    _p_Credits = _p_GameSelector->PrepCreditsGfx();
    _p_OptGfx = _p_GameSelector->PrepOptionsGfx();
    _p_HighScore = _p_GameSelector->PrepHighScoreGfx();
    _p_GameHelp = NULL;
}

AppGfx::~AppGfx() { terminate(); }

LPErrInApp AppGfx::Init() {
    TRACE("Init App\n");
#ifdef WIN32
    LPCSTR exeDirPath = GAMESET::GetExeAppFolder();
    TRACE("Exe directory is %s\n", exeDirPath);
    if (chdir(exeDirPath) < 0) {
        return ERR_UTIL::ErrorCreate("Unable to change to the exe directory");
    } else {
        TRACE("Dir changed to %s\n", exeDirPath);
    }
#endif
#ifdef ANDROID
    _p_GameSettings->InputType = InputTypeEnum::TouchWithoutMouse;
    // start in portrait: SDL locks the orientation using the window size
    _p_GameSettings->SetPortraitNarrowMode(true);
#endif

    _p_GameSelector->InitializeGameSettings();

    LPErrInApp err = loadProfile();
    if (err != NULL) {
        return err;
    }

    if (!SDL_WasInit(SDL_INIT_VIDEO)) {
        if (!SDL_Init(0)) {
            return ERR_UTIL::ErrorCreate("Couldn't initialize SDL: %s\n",
                                         SDL_GetError());
        } else {
            TRACE_DEBUG("SDL_Init with 0\n");
        }
    } else {
        TRACE_DEBUG("SDL_INIT_VIDEO was already init \n");
    }

    err = createWindow();
    if (err != NULL) {
        return err;
    }

    _p_GameSettings->SetCurrentLang();
    Languages* pLanguages = _p_GameSettings->GetLanguageMan();

    if (!TTF_Init()) {
        return ERR_UTIL::ErrorCreate("Font init error");
    }

    TRACE_DEBUG("Font initialized OK\n");

    enum Languages::eStringID eTitle = _p_GameSelector->GetGameTitle();
    const char* title = pLanguages->GetCStringId(eTitle);
    SDL_SetWindowTitle(_p_Window, title);

    SDL_Surface* psIcon = SDL_LoadBMP(g_lpszIconProgFile);
    if (psIcon == 0) {
        return ERR_UTIL::ErrorCreate("Icon not found");
    }
    TRACE_DEBUG("Icon loaded OK\n");
    Uint8 r, g, b, a;
    SDL_ReadSurfacePixel(psIcon, 0, 0, &r, &g, &b, &a);
    SDL_SetSurfaceColorKey(
        psIcon, true,
        SDL_MapRGBA(SDL_GetPixelFormatDetails(psIcon->format), NULL, r, g, b,
                    a));
#if HASWINICON
    if (!SDL_SetWindowIcon(_p_Window, psIcon)) {
        return ERR_UTIL::ErrorCreate("Couldn't set icon on window: %s\n",
                                     SDL_GetError());
    }
#endif
    _p_CreditTitle = IMG_Load(_p_GameSelector->GetTitleImageFile());
    if (_p_CreditTitle == 0) {
        return ERR_UTIL::ErrorCreate("Title image not found");
    }
    TRACE_DEBUG("Credit loaded OK\n");

    err = loadSceneBackground(&_p_SceneBackground,
                              SceneBackgroundContext::MainScreen);
    if (err != NULL) {
        return err;
    }
    err = loadSceneBackground(&_p_GameSceneBackground,
                              SceneBackgroundContext::GameScreen);
    if (err != NULL) {
        return err;
    }
    err = loadSceneBackground(&_p_OptionsSceneBackground,
                              SceneBackgroundContext::OptionsScreen);
    if (err != NULL) {
        return err;
    }
    TRACE_DEBUG("SceneBackground OK\n");
    err = _p_GameSettings->LoadFonts();
    if (err != NULL) {
        TRACE_DEBUG("Error on Load fonts\n");
        return err;
    }
    TRACE_DEBUG("Fonts and background loaded OK\n");

    clearBackground();

    err = _p_GameSettings->InitMusicManager(
        _p_GameSelector->PrepareMusicManager());
    if (err != NULL) {
        return err;
    }
    _p_MusicManager = _p_GameSettings->GetMusicManager();
    err = _p_MusicManager->LoadMusicRes();
    if (err != NULL) {
        return err;
    }

    MenuDelegator menuDelegator = prepMenuDelegator();
    UpdateScreenCb screenUpdater = prepScreenUpdater();
    _p_MenuMgr = new MenuMgr();
    err = _p_MenuMgr->Initialize(_p_Screen, screenUpdater, menuDelegator,
                                 _p_GameSelector);
    if (err != NULL) {
        return err;
    }
    _histMenu.push(MenuItemEnum::QUIT);
    _histMenu.push(MenuItemEnum::MENU_ROOT);

    _p_MenuMgr->SetBackground(_p_SceneBackground);
    if (err != NULL) {
        return err;
    }

    _lastMainLoopticks = SDL_GetTicks();
    return NULL;
}

LPErrInApp AppGfx::ChangeSceneBackground(SDL_Surface** ppSceneBackground) {
    SDL_Surface* mainBackground = NULL;
    SDL_Surface* gameBackground = NULL;
    SDL_Surface* optionsBackground = NULL;
    LPErrInApp err = loadSceneBackground(&mainBackground,
                                         SceneBackgroundContext::MainScreen);
    if (err == NULL) {
        err = loadSceneBackground(&gameBackground,
                                  SceneBackgroundContext::GameScreen);
    }
    if (err == NULL) {
        err = loadSceneBackground(&optionsBackground,
                                  SceneBackgroundContext::OptionsScreen);
    }
    if (err != NULL) {
        SDL_DestroySurface(mainBackground);
        SDL_DestroySurface(gameBackground);
        SDL_DestroySurface(optionsBackground);
        return err;
    }

    SDL_DestroySurface(_p_SceneBackground);
    SDL_DestroySurface(_p_GameSceneBackground);
    SDL_DestroySurface(_p_OptionsSceneBackground);
    _p_SceneBackground = mainBackground;
    _p_GameSceneBackground = gameBackground;
    _p_OptionsSceneBackground = optionsBackground;
    _p_MenuMgr->SetBackground(_p_SceneBackground);
    *ppSceneBackground = _p_OptionsSceneBackground;
    return NULL;
}

LPErrInApp AppGfx::ChangeGameSceneBackground() {
    SDL_Surface* gameBackground = NULL;
    LPErrInApp err = loadSceneBackground(&gameBackground,
                                         SceneBackgroundContext::GameScreen);
    if (err != NULL) {
        return err;
    }

    const bool hasActiveGame =
        _fnGameGfxCb.tc != NULL && _fnGameGfxCb.self != NULL;
    if (hasActiveGame && _fnGameGfxCb.tc->SetSceneBackground == NULL) {
        SDL_DestroySurface(gameBackground);
        return ERR_UTIL::ErrorCreate(
            "Game graphics cannot update its scene background");
    }

    SDL_Surface* previousGameBackground = _p_GameSceneBackground;
    _p_GameSceneBackground = gameBackground;
    if (hasActiveGame) {
        _fnGameGfxCb.tc->SetSceneBackground(_fnGameGfxCb.self,
                                             gameBackground);
    }
    SDL_DestroySurface(previousGameBackground);
    return NULL;
}

LPErrInApp AppGfx::loadSceneBackground(SDL_Surface** ppSceneBackground,
                                       SceneBackgroundContext context) {
    if (*ppSceneBackground != NULL) {
        SDL_DestroySurface(*ppSceneBackground);
        *ppSceneBackground = NULL;
    }

    if (_p_GameSettings->BackgroundType == BackgroundTypeEnum::Black ||
        (_p_GameSettings->BackgroundType == BackgroundTypeEnum::Green &&
         context == SceneBackgroundContext::GameScreen)) {
        *ppSceneBackground = GFX_UTIL::SDL_CreateRGBSurface(
            _p_Screen->w, _p_Screen->h, 32, 0, 0, 0, 0);
        if (*ppSceneBackground == NULL) {
            return ERR_UTIL::ErrorCreate("Unable to create background: %s\n",
                                         SDL_GetError());
        }
        SDL_Rect clipRect;
        SDL_GetSurfaceClipRect(*ppSceneBackground, &clipRect);
        const Uint8 green =
            _p_GameSettings->BackgroundType == BackgroundTypeEnum::Green
                ? kGreenBackgroundValue
                : 0;
        SDL_FillSurfaceRect(
            *ppSceneBackground, &clipRect,
            SDL_MapRGB(SDL_GetPixelFormatDetails((*ppSceneBackground)->format),
                       NULL, 0, green, 0));
        return NULL;
    }

    const char* backgroundFile =
        _p_GameSelector->GetSceneBackgroundFile(context);
    if (backgroundFile == NULL) {
        return ERR_UTIL::ErrorCreate("No background for context %d\n", context);
    }
    SDL_IOStream* srcBack = SDL_IOFromFile(backgroundFile, "rb");
    if (srcBack == NULL) {
        return ERR_UTIL::ErrorCreate("Unable to load background image %s\n",
                                     backgroundFile);
    }

    *ppSceneBackground = IMG_LoadTyped_IO(srcBack, false, "JPG");
    SDL_CloseIO(srcBack);
    if (*ppSceneBackground == NULL) {
        return ERR_UTIL::ErrorCreate("Unable to create background from %s",
                                     backgroundFile);
    }
    return NULL;
}

LPErrInApp AppGfx::createWindow() {
    TRACE_DEBUG("[createWindow] - start \n");
    SDL_WindowFlags flagwin;
    if (_p_Window != NULL) {
        _p_Window = NULL;
        SDL_DestroyWindow(_p_Window);
    }
    if (_p_Screen != NULL) {
        SDL_DestroySurface(_p_Screen);
        _p_Screen = NULL;
    }
    flagwin = SDL_WINDOW_RESIZABLE;
    if (_fullScreen) {
        flagwin |= SDL_WINDOW_FULLSCREEN;
    }
#ifdef ANDROID
    // not fullscreen: keep the status and the navigation bar visible.
    // Not resizable: SDL locks the orientation
    flagwin = 0;
#endif
    // setting the initial size, usually from external program arguments
    if (_p_GameSettings->IsPortrait()) {
        if (_p_GameSettings->IsDEVPortrait()) {
            resolutionMgr_InitScaledPortraitDev(g_ResolutionMgr);
        } else if (_p_GameSettings->IsWidePortrait()) {
            resolutionMgr_InitWidePortrait(g_ResolutionMgr);
        } else {
            resolutionMgr_InitNarrowPortrait(g_ResolutionMgr);
        }
    } else {
        resolutionMgr_InitLandscape(g_ResolutionMgr);
    }

    TRACE(
        "[createWindow] create window initially with width %d, height %d "
        "\n ",
        g_ResolutionMgr.displayWidth, g_ResolutionMgr.displayHeight);
    _p_Window = SDL_CreateWindow(_p_GameSettings->GameName.c_str(),
                                 g_ResolutionMgr.displayWidth,
                                 g_ResolutionMgr.displayHeight, flagwin);

    if (_p_Window == NULL) {
        return ERR_UTIL::ErrorCreate("Error SDL_CreateWindow: %s\n",
                                     SDL_GetError());
    }
    _p_GameSettings->SetWindow(_p_Window);
    _p_sdlRenderer = SDL_CreateRenderer(_p_Window, NULL);
    if (_p_sdlRenderer == NULL) {
        return ERR_UTIL::ErrorCreate("Cannot create renderer: %s\n",
                                     SDL_GetError());
    }
    LPErrInApp err = NULL;
    int w, h;
    SDL_GetWindowSize(_p_Window, &w, &h);
    TRACE_DEBUG("[createWindow] the window size is now w: %d, h: %d \n", w, h);
    bool isSizeFromDisplay = (flagwin & SDL_WINDOW_FULLSCREEN) != 0;
#ifdef ANDROID
    isSizeFromDisplay = true;
#endif
    if (isSizeFromDisplay) {
        err = selectLayout(w, h);
        if (err != NULL) {
            return err;
        }
    } else {
        resolutionMgr_UpdateViewport(g_ResolutionMgr, w, h);
        _p_GameSettings->SetDisplaySize(
            g_ResolutionMgr.displayWidth, g_ResolutionMgr.displayHeight,
            g_ResolutionMgr.viewport, g_ResolutionMgr.scale);
        err = createScreenLayout();
        if (err != NULL) {
            return err;
        }
    }

    TRACE_DEBUG("createWindow - Success\n");
    return NULL;
}

LPErrInApp AppGfx::selectLayout(int w, int h) {
    TRACE_DEBUG("[selectLayout] with w: %d, h: %d \n", w, h);
    // this function has issues, resize is ugly and mouse is not precise

    int visibleTop, visibleH;
    getVisibleVerticalArea(_p_Window, h, &visibleTop, &visibleH);

    float aspect = (float)w / (float)visibleH;
    if (aspect < 0.75f) {
        resolutionMgr_SetNarrowPortrait(g_ResolutionMgr, w, visibleH);
        _p_GameSettings->SetPortraitNarrowMode(true);
    } else if (aspect < 1.1f) {
        resolutionMgr_SetWidePortrait(g_ResolutionMgr, w, visibleH);
        _p_GameSettings->SetPortraitWideMode(true);
    } else {
        resolutionMgr_SetLandscape(g_ResolutionMgr, w, visibleH);
        _p_GameSettings->SetPortraitWideMode(false);
        _p_GameSettings->SetPortraitNarrowMode(false);
    }
    // finger coordinates are relative to the whole window
    g_ResolutionMgr.displayHeight = h;
    g_ResolutionMgr.viewport.y += visibleTop;
    TRACE_DEBUG("[selectLayout] visible top: %d, visible h: %d \n", visibleTop,
                visibleH);

    _p_GameSettings->SetDisplaySize(
        g_ResolutionMgr.displayWidth, g_ResolutionMgr.displayHeight,
        g_ResolutionMgr.viewport, g_ResolutionMgr.scale);

    LPErrInApp err = createScreenLayout();
    if (err != NULL) {
        return err;
    }
    if (_fnGameGfxCb.tc != NULL && _fnGameGfxCb.tc->OnResize != NULL) {
        err = (_fnGameGfxCb.tc)->OnResize(_fnGameGfxCb.self, _p_Screen);
        if (err != NULL) {
            return err;
        }
    }
    return NULL;
}

LPErrInApp AppGfx::createScreenLayout() {
    TRACE_DEBUG(
        "[createScreenLayout] create the Screen target with: w %d, h %d. "
        "Display w: %d, h: %d \n",
        g_ResolutionMgr.targetWidth, g_ResolutionMgr.targetHeight,
        g_ResolutionMgr.displayWidth, g_ResolutionMgr.displayHeight);

    if (_p_Screen != NULL) {
        SDL_DestroySurface(_p_Screen);
        _p_Screen = NULL;
    }
    _p_Screen = GFX_UTIL::SDL_CreateRGBSurface(
        g_ResolutionMgr.targetWidth, g_ResolutionMgr.targetHeight, 32,
        0x00FF0000, 0x0000FF00, 0x000000FF, 0xFF000000);

    if (_p_Screen == NULL) {
        return ERR_UTIL::ErrorCreate("Error SDL_CreateRGBSurface: %s\n",
                                     SDL_GetError());
    }
    if (_p_ScreenTexture != NULL) {
        SDL_DestroyTexture(_p_ScreenTexture);
    }
    _p_ScreenTexture = SDL_CreateTexture(
        _p_sdlRenderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING,
        g_ResolutionMgr.targetWidth, g_ResolutionMgr.targetHeight);
    if (_p_ScreenTexture == NULL) {
        return ERR_UTIL::ErrorCreate("Error SDL_CreateTexture: %s\n",
                                     SDL_GetError());
    }
    // the new texture has no content yet: nothing to present again
    _isPresentPending = false;
    LPErrInApp err = updateComponentsScreen();
    if (err != NULL) {
        return err;
    }
    // TRACE_DEBUG("[createScreenLayout] - end \n");
    return NULL;
}

void AppGfx::terminate() {
    delete _p_GameSelector;
    delete _p_GameHelp;

    SDL_ShowCursor();

    if (_p_Screen != NULL) {
        SDL_DestroySurface(_p_Screen);
        _p_Screen = NULL;
    }
    if (_p_SceneBackground) {
        SDL_DestroySurface(_p_SceneBackground);
        _p_SceneBackground = NULL;
    }
    if (_p_GameSceneBackground) {
        SDL_DestroySurface(_p_GameSceneBackground);
        _p_GameSceneBackground = NULL;
    }
    if (_p_OptionsSceneBackground) {
        SDL_DestroySurface(_p_OptionsSceneBackground);
        _p_OptionsSceneBackground = NULL;
    }
    if (_p_CreditTitle) {
        SDL_DestroySurface(_p_CreditTitle);
        _p_CreditTitle = NULL;
    }
    if (_p_ScreenTexture != NULL) {
        SDL_DestroyTexture(_p_ScreenTexture);
        _p_ScreenTexture = NULL;
    }
    _isPresentPending = false;
    _lastPresentTicks = 0;
    if (_p_MenuMgr != NULL) {
        delete _p_MenuMgr;
        _p_MenuMgr = NULL;
    }

    _p_GameSettings->TerminateMusicManager();

    SDL_DestroyWindow(_p_Window);
    SDL_Quit();
}

LPErrInApp AppGfx::loadProfile() {
    bool dirCreated = false;
    char dirpath[PATH_MAX];
    snprintf(dirpath, sizeof(dirpath), "%s", GAMESET::GetHomeSettingFolder());
    LPErrInApp err = GAMESET::CreateHomeSettingFolderIfNotExists(dirCreated);
    if (err != NULL) {
        return err;
    }
    if (dirCreated) {
        TRACE_DEBUG("Created dir %s\n", dirpath);
    }
    _p_GameSettings->SettingsDir = dirpath;

    TRACE("Load profile\n");
    err = _p_GameSettings->LoadSettings();
    if (err != NULL) {
        TRACE("Ignore settings because error: %s\n", err->ErrorText.c_str());
    }
    _p_GameSelector->ApplyLoadedSettings();
    return NULL;
}

void AppGfx::loadHighScore() {
    if (_highScoreLoaded || _p_HighScore.tc == NULL ||
        _p_HighScore.self == NULL) {
        return;
    }

    LPErrInApp err = _p_HighScore.tc->Load(_p_HighScore.self);
    if (err != NULL) {
        TRACE("Unable to load high scores: %s\n", err->ErrorText.c_str());
        return;
    }
    _highScoreLoaded = true;
}

LPErrInApp fncBind_LeaveMenu(void* self) {
    AppGfx* pApp = (AppGfx*)self;
    return pApp->LeaveMenu();
}

LPErrInApp fncBind_EnterMenu(void* self, MenuItemEnum menuItem) {
    AppGfx* pApp = (AppGfx*)self;
    return pApp->EnterMenu(menuItem);
}

LPErrInApp fncBind_SettingsChanged(void* self, bool backGroundChanged,
                                   bool languageChanged) {
    AppGfx* pApp = (AppGfx*)self;
    return pApp->SettingsChanged(backGroundChanged, languageChanged);
}

LPErrInApp fncBind_ChangeSceneBackground(void* self,
                                         SDL_Surface** ppSceneBackground) {
    AppGfx* pApp = (AppGfx*)self;
    return pApp->ChangeSceneBackground(ppSceneBackground);
}

LPErrInApp fncBind_ChangeGameSceneBackground(void* self) {
    AppGfx* pApp = (AppGfx*)self;
    return pApp->ChangeGameSceneBackground();
}

static void fncBind_UpdateScreen(void* self, SDL_Surface* pScreen) {
    AppGfx* pApp = (AppGfx*)self;
    return pApp->UpdateScreen(pScreen);
}

static void fncBind_RenderTexture(void* self, SDL_Texture* pScreenTexture) {
    AppGfx* pApp = (AppGfx*)self;
    return pApp->RenderTexture(pScreenTexture);
}

MenuDelegator AppGfx::prepMenuDelegator() {
    // Use only static otherwise you loose it
    static VMenuDelegator const tc = {.LeaveMenu = (&fncBind_LeaveMenu),
                                      .EnterMenu = (&fncBind_EnterMenu)};

    return (MenuDelegator){.tc = &tc, .self = this};
}

UpdateScreenCb AppGfx::prepScreenUpdater() {
    static VUpdateScreenCb const tc = {
        .UpdateScreen = (&fncBind_UpdateScreen),
        .RenderTexture = (&fncBind_RenderTexture)};
    return (UpdateScreenCb){.tc = &tc, .self = this};
}

OptionDelegator AppGfx::prepOptionDelegator() {
    // Use only static otherwise you loose it
    static VOptionDelegator const tc = {
        .SettingsChanged = (&fncBind_SettingsChanged),
        .ChangeSceneBackground = (&fncBind_ChangeSceneBackground),
        .ChangeGameSceneBackground = (&fncBind_ChangeGameSceneBackground)};

    return (OptionDelegator){.tc = &tc, .self = this};
}

LPErrInApp AppGfx::LeaveMenu() {
    _fnGameGfxCb.self = NULL;
    _fnGameGfxCb.tc = NULL;
    clearBackground();
    _histMenu.pop();
    return NULL;
}

LPErrInApp AppGfx::EnterMenu(MenuItemEnum menuItem) {
    _histMenu.push(menuItem);
    LPErrInApp err;
    switch (menuItem) {
        case MenuItemEnum::MENU_GAME:
            err = startGameLoop();
            if (err != NULL)
                return err;
            break;
            break;
        case MenuItemEnum::MENU_HELP:
            err = showHelp();
            if (err != NULL)
                return err;
            break;
        case MenuItemEnum::MENU_CREDITS:
            err = showCredits();
            if (err != NULL)
                return err;
            break;
        case MenuItemEnum::MENU_HIGHSCORE:
            err = showHighScore();
            if (err != NULL)
                return err;
            break;
        case MenuItemEnum::MENU_OPTIONS:
            err = showGeneralOptions();
            if (err != NULL)
                return err;
            break;
        default:
            // Nothing to do
            break;
    }
    return NULL;
}

void AppGfx::transformMouseToTarget(int mouseX, int mouseY,
                                    SDL_Point* pTargetPos) {
    pTargetPos->x = -1;
    pTargetPos->y = -1;

    // Check if mouse is within the game viewport
    if (mouseX < g_ResolutionMgr.viewport.x ||
        mouseY < g_ResolutionMgr.viewport.y ||
        mouseX > g_ResolutionMgr.viewport.x + g_ResolutionMgr.viewport.w ||
        mouseY > g_ResolutionMgr.viewport.y + g_ResolutionMgr.viewport.h) {
        return;  // Mouse outside game area
    }

    // Convert to target coordinates
    pTargetPos->x =
        (int)((mouseX - g_ResolutionMgr.viewport.x) / g_ResolutionMgr.scale);
    pTargetPos->y =
        (int)((mouseY - g_ResolutionMgr.viewport.y) / g_ResolutionMgr.scale);

    // Clamp to valid range
    pTargetPos->x =
        SDL_clamp(pTargetPos->x, 0, g_ResolutionMgr.targetWidth - 1);
    pTargetPos->y =
        SDL_clamp(pTargetPos->y, 0, g_ResolutionMgr.targetHeight - 1);
}

LPErrInApp AppGfx::MainLoopEvent(SDL_Event* pEvent, SDL_AppResult& res) {
    LPErrInApp err;
    res = SDL_APP_CONTINUE;
    SDL_Point targetPos = {-1, -1};
    int w, h;

    switch (pEvent->type) {
        case SDL_EVENT_MOUSE_MOTION: {
            transformMouseToTarget(pEvent->motion.x, pEvent->motion.y,
                                   &targetPos);
            break;
        }

        case SDL_EVENT_MOUSE_BUTTON_DOWN:
        case SDL_EVENT_MOUSE_BUTTON_UP: {
            transformMouseToTarget(pEvent->button.x, pEvent->button.y,
                                   &targetPos);
            break;
        }

        case SDL_EVENT_WINDOW_RESIZED:
            TRACE_DEBUG(
                "[MainLoopEvent] Event: SDL_EVENT_WINDOW_RESIZED, w%d, h%d "
                "\n",
                pEvent->window.data1, pEvent->window.data2);
            err = selectLayout(pEvent->window.data1, pEvent->window.data2);
            if (err != NULL) {
                return err;
            }
            break;
#ifdef ANDROID
        case SDL_EVENT_WINDOW_SAFE_AREA_CHANGED:
            // system bars shown, hidden or resized
            SDL_GetWindowSize(_p_Window, &w, &h);
            TRACE_DEBUG(
                "[MainLoopEvent] Event SDL_EVENT_WINDOW_SAFE_AREA_CHANGED: "
                "w=%d, h=%d\n",
                w, h);
            err = selectLayout(w, h);
            if (err != NULL) {
                return err;
            }
            break;
        case SDL_EVENT_WINDOW_RESTORED:
            // back from the background: the window is empty, and a game that
            // waits for the player draws nothing
            _isPresentPending = true;
            _lastPresentTicks = SDL_GetTicks();
            break;
#endif
        case SDL_EVENT_WINDOW_LEAVE_FULLSCREEN:
            SDL_GetWindowSize(_p_Window, &w, &h);
            TRACE_DEBUG(
                "[MainLoopEvent] Event SDL_EVENT_WINDOW_LEAVE_FULLSCREEN: "
                "w=%d, "
                "h=%d\n",
                w, h);
            break;
        default:
            break;
    }

    switch (_histMenu.top()) {
        case MenuItemEnum::MENU_ROOT:
            err = _p_MenuMgr->HandleRootMenuEvent(pEvent, targetPos);
            if (err != NULL)
                return err;
            break;

        case MenuItemEnum::MENU_GAME:
            if (_fnGameGfxCb.tc == NULL) {
                return ERR_UTIL::ErrorCreate(
                    "Gamegfx for HandleEvent not initialized");
            }
            err = (_fnGameGfxCb.tc)
                      ->HandleEvent(_fnGameGfxCb.self, pEvent, targetPos);
            if (err != NULL)
                return err;
            break;

        case MenuItemEnum::MENU_HELP:
            err = _p_GameHelp->HandleEvent(pEvent, targetPos);
            if (err != NULL)
                return err;
            break;

        case MenuItemEnum::MENU_CREDITS:
            if (_p_Credits.tc == NULL || _p_Credits.self == NULL) {
                return ERR_UTIL::ErrorCreate(
                    "Credits graphics for HandleEvent not initialized");
            }
            err = _p_Credits.tc->HandleEvent(_p_Credits.self, pEvent);
            if (err != NULL)
                return err;
            break;

        case MenuItemEnum::MENU_HIGHSCORE:
            err = _p_HighScore.tc->HandleEvent(_p_HighScore.self, pEvent);
            if (err != NULL)
                return err;
            break;

        case MenuItemEnum::MENU_OPTIONS:
            err = _p_OptGfx.tc->HandleEvent(_p_OptGfx.self, pEvent, targetPos);
            if (err != NULL)
                return err;
            break;

        case MenuItemEnum::QUIT:
            TRACE("Quit Menu \n");
            res = SDL_APP_SUCCESS;
            break;
        default:
            TRACE("Exit application because outside of menu\n");
            res = SDL_APP_SUCCESS;
            break;
    }
    return NULL;
}

LPErrInApp AppGfx::MainLoopIterate() {
    // Do frame pacing, here is important to avoid freezing
    // a storm of iterate events (iteration too fast or too slow)
    Uint64 now = SDL_GetTicks();
    Uint64 elapsed = now - _lastMainLoopticks;

    Uint64 frames = 16;  // 16 is ~60 FPS
    if (elapsed < frames) {
        SDL_Delay(frames - elapsed);
        return NULL;
    }
    _lastMainLoopticks = now;
    if (elapsed > 100) {
        TRACE_DEBUG("WARN elapsed over %d\n", elapsed);
    }
    presentPendingScreen();

    LPErrInApp err;
    bool done = false;

    switch (_histMenu.top()) {
        case MenuItemEnum::MENU_ROOT:
            if (!_p_MusicManager->IsPlayingMusic()) {
                _p_MusicManager->PlayMusic(MusicManager::MUSIC_INIT_SND,
                                           MusicManager::LOOP_ON);
            }
            err = _p_MenuMgr->HandleRootMenuIterate();
            if (err != NULL)
                return err;
            break;

        case MenuItemEnum::MENU_GAME:
            if (_fnGameGfxCb.tc == NULL) {
                return ERR_UTIL::ErrorCreate(
                    "Gamegfx for HandleIterate not initialized");
            }
            err = (_fnGameGfxCb.tc)->HandleIterate(_fnGameGfxCb.self, done);
            if (err != NULL)
                return err;
            if (done) {
                backToMenuRootWithMusic();
            }
            break;

        case MenuItemEnum::MENU_HELP:
            err = _p_GameHelp->HandleIterate(done);
            if (err != NULL)
                return err;
            if (done) {
                backToMenuRootWithMusic();
            }
            break;

        case MenuItemEnum::MENU_CREDITS:
            if (_p_Credits.tc == NULL || _p_Credits.self == NULL) {
                return ERR_UTIL::ErrorCreate(
                    "Credits graphics for HandleIterate not initialized");
            }
            err = _p_Credits.tc->HandleIterate(_p_Credits.self, done);
            if (err != NULL)
                return err;
            if (done) {
                backToMenuRootWithMusic();
            }
            break;

        case MenuItemEnum::MENU_HIGHSCORE:
            err = _p_HighScore.tc->HandleIterate(_p_HighScore.self, done);
            if (err != NULL)
                return err;
            if (done) {
                backToMenuRootWithMusic();
            }
            break;

        case MenuItemEnum::MENU_OPTIONS:
            err = _p_OptGfx.tc->HandleIterate(_p_OptGfx.self, done);
            if (err != NULL)
                return err;
            if (done) {
                backToMenuRootSameMusic();
            }
            break;
        case MenuItemEnum::NOTHING:
            // Nothing to render
            break;
        case MenuItemEnum::QUIT:
            // Nothing to render
            break;
        default:
            break;
    }
    return NULL;
}

LPErrInApp AppGfx::startGameLoop() {
    TRACE("Start Game Loop\n");
    if (_p_MusicManager->IsPlayingMusic()) {
        _p_MusicManager->StopMusic(600);
    }

    LPErrInApp err;
    _fnGameGfxCb = _p_GameSelector->PrepGameGfx();
    if (_fnGameGfxCb.tc == NULL || _fnGameGfxCb.self == NULL) {
        return ERR_UTIL::ErrorCreate("[startGameLoop] unable to get game Gfx");
    }
    if (_p_HighScore.tc == NULL || _p_HighScore.self == NULL) {
        return ERR_UTIL::ErrorCreate(
            "[startGameLoop] unable to get high score Gfx");
    }
    loadHighScore();

    UpdateScreenCb screenUpdater = prepScreenUpdater();

    err = (_fnGameGfxCb.tc)
              ->Initialize(_fnGameGfxCb.self, _p_Screen, screenUpdater,
                           _p_Window, _p_GameSceneBackground);
    if (err != NULL)
        return err;
    err = (_fnGameGfxCb.tc)->Show(_fnGameGfxCb.self);
    return err;
}

LPErrInApp AppGfx::showHelp() {
    TRACE("Show Help\n");
    if (_p_GameHelp == NULL) {
        _p_GameHelp = new GameHelp();
    }
    if (_p_GameHelp->IsOngoing()) {
        return ERR_UTIL::ErrorCreate("Help already started");
    }
    if (_p_MusicManager->IsPlayingMusic()) {
        _p_MusicManager->StopMusic(600);
    }

    // Pass the screen updater so GameHelp can refresh screen
    UpdateScreenCb screenUpdater = prepScreenUpdater();
    GameHelpPagesCb helpPagesCb = _p_GameSelector->PrepareGameHelpPages();
    LPErrInApp err = _p_GameHelp->Show(_p_Screen, screenUpdater,
                                       _p_SceneBackground, helpPagesCb);
    if (err != NULL) {
        return err;
    }

    return NULL;
}

LPErrInApp AppGfx::showHighScore() {
    TRACE("Show HighScore\n");
    if (!_p_HighScore.tc || !_p_HighScore.self) {
        return ERR_UTIL::ErrorCreate("High score graphics not initialized");
    }
    if (_p_HighScore.tc->IsOngoing(_p_HighScore.self)) {
        return ERR_UTIL::ErrorCreate("Credit already started");
    }

    loadHighScore();
    _p_HighScore.tc->Reset(_p_HighScore.self);

    if (_p_MusicManager->IsPlayingMusic()) {
        _p_MusicManager->StopMusic(600);
    }
    UpdateScreenCb screenUpdater = prepScreenUpdater();
    return _p_HighScore.tc->Show(_p_HighScore.self, _p_Screen, _p_CreditTitle,
                                 screenUpdater);
}

LPErrInApp AppGfx::showCredits() {
    TRACE("Show Credits\n");
    if (_p_Credits.tc == NULL || _p_Credits.self == NULL) {
        return ERR_UTIL::ErrorCreate("Credits graphics not initialized");
    }
    if (_p_Credits.tc->IsOngoing(_p_Credits.self)) {
        return ERR_UTIL::ErrorCreate("Credit already started");
    }
    _p_Credits.tc->Reset(_p_Credits.self);
    if (_p_MusicManager->IsPlayingMusic()) {
        _p_MusicManager->StopMusic(600);
    }
    UpdateScreenCb screenUpdater = prepScreenUpdater();
    _p_Credits.tc->Show(_p_Credits.self, _p_Screen, _p_CreditTitle,
                         screenUpdater);

    return NULL;
}

LPErrInApp AppGfx::showGeneralOptions() {
    TRACE("Show general Options\n");
    if (!_p_OptGfx.tc || !_p_OptGfx.self) {
        return ERR_UTIL::ErrorCreate("Options graphics not initialized");
    }
    if (_p_OptGfx.tc->IsOngoing(_p_OptGfx.self)) {
        return ERR_UTIL::ErrorCreate("General Options already started");
    }

    UpdateScreenCb screenUpdater = prepScreenUpdater();
    OptionDelegator optionDelegator = prepOptionDelegator();
    LPErrInApp err = _p_OptGfx.tc->Initialize(
        _p_OptGfx.self, _p_Screen, screenUpdater, optionDelegator, _p_Window);
    if (err != NULL) {
        return err;
    }

    LPLanguages pLanguages = _p_GameSettings->GetLanguageMan();
    STRING caption = pLanguages->GetStringId(Languages::ID_MEN_OPTIONS);
    return _p_OptGfx.tc->Show(_p_OptGfx.self, _p_OptionsSceneBackground,
                              caption);
}

void AppGfx::backToMenuRootWithMusic() {
    TRACE("Back to root menu\n");
    LeaveMenu();
    _p_MusicManager->PlayMusic(MusicManager::MUSIC_INIT_SND,
                               MusicManager::LOOP_ON);
}

void AppGfx::backToMenuRootSameMusic() {
    TRACE("Back to root menu same music\n");
    LeaveMenu();
    _p_OptGfx.tc->Reset(_p_OptGfx.self);
}

LPErrInApp AppGfx::SettingsChanged(bool backGroundChanged,
                                   bool languageChanged) {
    TRACE_DEBUG("Settings changed, background: %s, language: %s\n",
                backGroundChanged ? "true" : "false",
                languageChanged ? "true" : "false");
    return NULL;
}

void AppGfx::clearBackground() {
    TRACE_DEBUG("Clear background\n");
    SDL_Rect clipRect;
    SDL_GetSurfaceClipRect(_p_Screen, &clipRect);
    SDL_FillSurfaceRect(_p_Screen, &clipRect,
                        SDL_MapRGB(SDL_GetPixelFormatDetails(_p_Screen->format),
                                   NULL, 0, 0, 0));
    updateScreenTexture();
}

void AppGfx::UpdateScreen(SDL_Surface* pScreen) {
    _p_Screen = pScreen;
    updateScreenTexture();
}

void AppGfx::RenderTexture(SDL_Texture* pScreenTexture) {
    SDL_RenderTexture(_p_sdlRenderer, pScreenTexture, NULL,
                      &g_ResolutionMgr.viewport);
}

void AppGfx::updateScreenTexture() {
    if (g_ResolutionMgr.isDev) {
        char buffer[256];
        snprintf(buffer, sizeof(buffer),
                 "View: %dx%d (Full: %dx%d) | Scale: %.1f%%",
                 g_ResolutionMgr.displayWidth, g_ResolutionMgr.displayHeight,
                 g_ResolutionMgr.targetWidth, g_ResolutionMgr.targetHeight,
                 g_ResolutionMgr.scale * 100.0f);
        GFX_UTIL::DrawString(_p_Screen, buffer, 10, 10, GFX_UTIL_COLOR::Red,
                             _p_GameSettings->GetFontDjvBig());
    }
    SDL_UpdateTexture(_p_ScreenTexture, NULL, _p_Screen->pixels,
                      _p_Screen->pitch);
    SDL_RenderClear(_p_sdlRenderer);
    RenderTexture(_p_ScreenTexture);
    SDL_RenderPresent(_p_sdlRenderer);
    _isPresentPending = true;
    _lastPresentTicks = SDL_GetTicks();
}

void AppGfx::presentPendingScreen() {
    // Present the last screen texture once more, without updating it, when
    // the screen has been idle for a short time. When several frames are
    // presented in a fast burst (e.g. Invido draws the scene a few times
    // during one game action) and nothing is drawn afterwards, the window
    // (direct3d11 on Windows) may keep showing an older frame of the burst.
    // A present on the next iteration is still too early.
    if (!_isPresentPending || _p_ScreenTexture == NULL) {
        return;
    }
    if (SDL_GetTicks() - _lastPresentTicks < 100) {
        return;
    }
    _isPresentPending = false;
    SDL_RenderClear(_p_sdlRenderer);
    RenderTexture(_p_ScreenTexture);
    SDL_RenderPresent(_p_sdlRenderer);
}

LPErrInApp AppGfx::updateComponentsScreen() {
    TRACE("AppGfx::updateComponentsScreen\n");
    LPErrInApp err = NULL;
    if (_p_MenuMgr != NULL)
        _p_MenuMgr->UpdateScreen(_p_Screen);
    if (_p_HighScore.tc != NULL && _p_HighScore.self != NULL)
        _p_HighScore.tc->UpdateScreen(_p_HighScore.self, _p_Screen);
    if (_p_OptGfx.tc != NULL && _p_OptGfx.self != NULL) {
        err = _p_OptGfx.tc->UpdateScreen(_p_OptGfx.self, _p_Screen,
                                         _p_OptionsSceneBackground);
        if (err != NULL) {
            return err;
        }
    }
    if (_p_GameHelp != NULL)
        _p_GameHelp->UpdateScreen(_p_Screen);
    if (_p_Credits.tc != NULL && _p_Credits.self != NULL)
        _p_Credits.tc->UpdateScreen(_p_Credits.self, _p_Screen);
    return NULL;
}

void AppGfx::ParseCmdLine(int argc, char* argv[], SDL_AppResult& res) {
    res = SDL_APP_CONTINUE;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--version") == 0 || strcmp(argv[i], "-v") == 0) {
            printf("version %s (c) 2004-2026 Invido.it\n", VERSION);
            res = SDL_APP_SUCCESS;
        } else if (std::string(argv[i]) == "--language" && i + 1 < argc) {
            std::string language = argv[i + 1];
            TRACE_DEBUG("[ParseCmdLine] Startup language recognized %s \n",
                        language.c_str());
            i++;  // Skip the value in the next loop iteration
            LPGameSettings pGameSettings = GameSettings::GetSettings();
            if (language == "italian") {
                TRACE_DEBUG("[ParseCmdLine] change the language to italian");
                pGameSettings->CurrentLanguage = Languages::eLangId::LANG_ITA;
                pGameSettings->SetCurrentLang();
            }
        } else if (strcmp(argv[i], "--portraitdev") == 0) {
            TRACE("[ParseCmdLine] portrait dev mode recognized \n");
            LPGameSettings pGameSettings = GameSettings::GetSettings();
            pGameSettings->SetPortraitDevMode(true);
        } else if (strcmp(argv[i], "--narrowportrait") == 0) {
            TRACE("[ParseCmdLine] narrow portrait mode recognized \n");
            LPGameSettings pGameSettings = GameSettings::GetSettings();
            pGameSettings->SetPortraitNarrowMode(true);
        } else if (strcmp(argv[i], "--wideportrait") == 0) {
            TRACE("[ParseCmdLine] wide portrait recognized \n");
            LPGameSettings pGameSettings = GameSettings::GetSettings();
            pGameSettings->SetPortraitWideMode(true);
        } else if (strcmp(argv[i], "--fullscreen") == 0) {
            TRACE("[ParseCmdLine] fullscreen recognized \n");
            _fullScreen = true;
        } else {
            TRACE("[ParseCmdLine] ignore unknown option: %s\n", argv[i]);
        }
    }
}
