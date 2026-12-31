#include "InvidoGfx.h"

#include <SDL3/SDL_endian.h>
#include <SDL3_image/SDL_image.h>
#include <stdio.h>
#include <time.h>

#include <algorithm>

#include "../Core/InvidoCore.h"
#include "../Core/InvidoCoreDef.h"
#include "../Core/Mazzo.h"
#include "BalloonGfx.h"
#include "ButtonGfx.h"
#include "DeckLoader.h"
#include "DeckType.h"
#include "Fading.h"
#include "GameSettings.h"
#include "GfxUtil.h"
#include "HighScoreInvidoGfx.h"
#include "Languages.h"
#include "MesgBoxGfx.h"
#include "MusicManager.h"

using namespace invido;

static const char* lpszaImage_filenames[] = {
    DATA_PREFIX "invido/images/tocca.png",
    DATA_PREFIX "invido/images/LedOff.bmp",
    DATA_PREFIX "invido/images/LedOn.bmp",
    DATA_PREFIX "invido/images/canela.bmp",
    DATA_PREFIX "invido/images/uovo.bmp",
    DATA_PREFIX "invido/images/vertical.png",
    DATA_PREFIX "invido/images/cornerdl.png",
    DATA_PREFIX "invido/images/cornerdr.png",
    DATA_PREFIX "invido/images/cornerul.png",
    DATA_PREFIX "invido/images/cornerur.png",
    DATA_PREFIX "invido/images/horizontal.png",
    DATA_PREFIX "invido/images/LedOnBlue.bmp",
    DATA_PREFIX "invido/images/LedOnRed.bmp",
    DATA_PREFIX "invido/images/canela_obl.bmp",
    DATA_PREFIX "invido/images/balloon_body.pcx",
    DATA_PREFIX "invido/images/balloon_up.pcx"};

static const char* lpszCST_INFO = "[INFO]";
static const char* lpszCST_SCORE = "[SCORE]";
static const char* lpszCST_SU = "[SU]";

// card drag: pixels the pointer must move before a press becomes a drag
static const int DRAG_START_THRESHOLD = 6;
// touch: max time between two taps on the same card to play it
static const Uint64 DOUBLE_TAP_MS = 300;

// Delay between game actions (state DELAY_ACTION).
// See .claude/features/invido-cpp-sdl3/delay-status.md
typedef struct delayInfo {
    Uint64 startTicks = 0;
    Uint64 minMs = 0;       // fixed wait (card on table, etc.)
    Uint64 maxMs = 0;       // safety cap while waiting for a sound
    int soundChannel = -1;  // -1 = no sound to wait for
    std::function<LPErrInApp()> continueCb;
}* LPdelayInfo;

static const Uint64 DELAY_SOUND_CAP_MS = 4000;

static delayInfo g_delayInfo;

static void delayInfo_Reset(LPdelayInfo self) {
    self->startTicks = 0;
    self->minMs = 0;
    self->maxMs = 0;
    self->soundChannel = -1;
    self->continueCb = NULL;
}

// true while the delay must keep blocking NextAction()
static bool delayInfo_IsWaiting(LPdelayInfo self, MusicManager* pMusicMgr) {
    Uint64 elapsed = SDL_GetTicks() - self->startTicks;
    if (elapsed < self->minMs) {
        return true;
    }
    bool soundBusy = self->soundChannel >= 0 && pMusicMgr != NULL &&
                     pMusicMgr->IsChannelPlaying(self->soundChannel);
    return soundBusy && elapsed < self->maxMs;
}

// Deal animation at the start of a giocata (state ANIMATE_BEGIN_GIOCATA).
// The cards fly one after the other from the top-left corner to their slot in
// the player region. The positions are kept here across HandleIterate calls.
typedef struct animBeginGiocataInfo {
    CardGfx cards[NUM_CARDS_HAND];
    int currCard = 0;      // card currently moving
    int frameCount = 0;    // frames spent on currCard (safety cap)
    Uint64 lastStepTicks = 0;
}* LPanimBeginGiocataInfo;

static const Uint64 ANIM_BEGIN_GIOCATA_FRAME_MS = 16;
static const int ANIM_BEGIN_GIOCATA_MAX_FRAMES = 120;

static animBeginGiocataInfo g_animBeginGiocataInfo;

static void animBeginGiocataInfo_Reset(LPanimBeginGiocataInfo self) {
    self->currCard = 0;
    self->frameCount = 0;
    self->lastStepTicks = 0;
}

// Animation at the end of a mano (state ANIMATE_END_MANO).
// Phase 1: the cards played move on x towards each other.
// Phase 2: the joined cards fly to the trick winner (down for player 0, up
// for player 1, left for a patada) until they leave the screen.
// The table cards are copied here because the table region is cleaned as soon
// as the animation is prepared.
typedef struct animEndManoInfo {
    CardGfx cards[NUM_CARDS_PLAYED];
    Uint8 playerIx = 0;
    bool phase1Done = false;
    bool sceneSaved = false;  // static scene without table cards stored
    int frameCount = 0;       // safety cap
    Uint64 lastStepTicks = 0;
}* LPanimEndManoInfo;

static const Uint64 ANIM_END_MANO_FRAME_MS = 16;
static const int ANIM_END_MANO_MAX_FRAMES = 300;
static const int ANIM_END_MANO_PHASE1_SPEED = 2;
static const int ANIM_END_MANO_PHASE2_ACC = 1;

static animEndManoInfo g_animEndManoInfo;

static void animEndManoInfo_Reset(LPanimEndManoInfo self) {
    for (int i = 0; i < NUM_CARDS_PLAYED; i++) {
        self->cards[i].State = CardGfx::CSW_ST_INVISIBLE;
    }
    self->playerIx = 0;
    self->phase1Done = false;
    self->sceneSaved = false;
    self->frameCount = 0;
    self->lastStepTicks = 0;
}

// Animation at the end of a giocata (state ANIMATE_END_GIOCATA).
// The leds of the winner flash (green, or blue for a patada) for a while, then
// the end giocata message box is shown.
// ALG_GiocataEnd can arrive in the same NextAction() call as ALG_ManoEnd,
// while the mano end delay/animation is still running: the animation is then
// pending and starts as soon as the state is back to IN_GAME.
typedef struct animEndGiocataInfo {
    bool pending = false;
    Uint8 playerIx = 0;
    bool isPata = false;
    bool flash = true;
    Uint64 startTicks = 0;
    Uint64 lastFlashTicks = 0;
    STRING strMsg;  // message box text shown when the animation is over
}* LPanimEndGiocataInfo;

static const Uint64 ANIM_END_GIOCATA_DURATION_MS = 1000;
static const Uint64 ANIM_END_GIOCATA_FLASH_MS = 90;

static animEndGiocataInfo g_animEndGiocataInfo;

static void animEndGiocataInfo_Reset(LPanimEndGiocataInfo self) {
    self->pending = false;
    self->playerIx = 0;
    self->isPata = false;
    self->flash = true;
    self->startTicks = 0;
    self->lastFlashTicks = 0;
    self->strMsg = "";
}

// Victory animation (states START_VICTORY, NEW_CARD_VICTORY, IN_CARD_VICTORY),
// same as in SolitarioGfx: random cards fall and bounce across the screen
// until the user presses a key or clicks.
typedef struct victoryInfo {
    int rotation = 0;
    int id = 0;
    int x = 0;
    int y = 0;
    int xspeed = 0;
    int yspeed = 0;
    int gravity = 1;
    float bounce = 0.8f;
    int max_y = 0;
}* LPvictoryInfo;

static victoryInfo g_victoryInfo;

static void victoryInfo_Reset(LPvictoryInfo self) { *self = victoryInfo(); }

static void fncBind_ButtonClicked(void* self, int iVal) {
    InvidoGfx* pInvidoGfx = (InvidoGfx*)self;
    pInvidoGfx->ButCmdClicked(iVal);
}

static void fncBind_ButtonQuitClick(void* self, int iVal) {
    InvidoGfx* pInvidoGfx = (InvidoGfx*)self;
    pInvidoGfx->BtQuitClick();
}

static void fncBind_ButtonNewGameClick(void* self, int iVal) {
    InvidoGfx* pInvidoGfx = (InvidoGfx*)self;
    pInvidoGfx->BtNewGameClick();
}

static void fncBind_ButtonToggleFullscreenClick(void* self, int iVal) {
    InvidoGfx* pInvidoGfx = (InvidoGfx*)self;
    pInvidoGfx->BtToggleFullscreenClick();
}

InvidoGfx::InvidoGfx()
    : _regionPlayerCardsGfx(RT_TABLEAU, CRD_VISIBLE, CRD_DONOTHING, CRD_DRAGTOP,
                            0, 0, 0, 0, 0, _deckType, 0, 0),
      _regionOpponentCardsGfx(RT_TABLEAU, CRD_VISIBLE, CRD_DONOTHING,
                              CRD_DRAGTOP, 0, 0, 0, 0, 0, _deckType, 0, 0),
      _regionTableCardsGfx(RT_TABLEAU, CRD_VISIBLE, CRD_DONOTHING, CRD_DRAGTOP,
                           0, 0, 0, 0, 0, _deckType, 0, 0),
      _regionDeckRemainCardsGfx(RT_DECKSTOCK, CRD_VISIBLE | CRD_3D | CRD_DODROP,
                                CRD_DOALL, CRD_DRAGTOP, 0, 0, 0, 0, 0,
                                _deckType, 0, 0) {
    _p_Scene_background = NULL;
    _p_MsgBox = NULL;
    _p_FontText = NULL;
    _p_Surf_Bar = NULL;

    _p_FontStatus = NULL;

    for (int i = 0; i < InvidoGfx::NUM_ANIMAGES; i++) {
        _p_AnImages[i] = NULL;
    }
    _p_MatchStateWithScore = NULL;
    _p_InvidoCore = NULL;
    _p_CoreGame = NULL;
    _isPlayerCanPlay = false;
    _playerThatHaveMarkup = 0;
    for (int j = 0; j < InvidoGfx::NUMOFBUTTON; j++) {
        _p_btArrayCmd[j] = NULL;
    }
    _p_BtQuit = NULL;
    _p_BtNewGame = NULL;
    _p_BtToggleFullscreen = NULL;
    _p_MusicMgr = NULL;
    _p_balGfx = NULL;
    _p_balGfxPlayer = NULL;
    _playerNameBarY = 0;
    _sceneTopY = 0;
    _isMatchTerminated = false;
    _p_AlphaDisplay = NULL;
    _scaleFactor = 0.0f;
    _p_HighScoreGfx = NULL;
    _p_DeckLoader = NULL;
    _p_FadeAction = new FadeAction();
    _state = eState::READY_TO_START;
    _stateAfter = eState::IN_GAME;
    _stateAfterYes = eState::IN_GAME;
    _stateAfterNo = eState::IN_GAME;
    _stateAfterVictory = eState::IN_GAME;
    _fnUpdateScreen.tc = NULL;
    _fnUpdateScreen.self = NULL;
    _cardVadoDentroIndex = -1;
    _dragCardIx = -1;
    _isDragging = false;
    _dragStartPt = {0, 0};
    _dragGrabOffset = {0, 0};
    _p_ScreenBackbufferDrag = NULL;
    _lastTapTimestamp = 0;
    _lastTapCardIx = -1;
}

InvidoGfx::~InvidoGfx() {
    cleanup();
    delete _p_BtQuit;
    delete _p_BtNewGame;
    delete _p_BtToggleFullscreen;
    delete _p_balGfx;
    delete _p_balGfxPlayer;
    delete _p_FadeAction;
    delete _p_MsgBox;
}

LPErrInApp InvidoGfx::Initialize(SDL_Surface* pScreen,
                                 UpdateScreenCb& fnUpdateScreen,
                                 SDL_Window* pWindow,
                                 SDL_Surface* pSceneBackground) {
    TRACE("Initialize Invido\n");
    LPErrInApp err = NULL;
    _fnUpdateScreen = fnUpdateScreen;
    _p_Screen = pScreen;
    _p_Window = pWindow;

    cleanup();
    _p_DeckLoader = new DeckLoader();

    GameSettings* pGameSettings = GameSettings::GetSettings();
    setDeckType(pGameSettings->DeckTypeVal);

    if (_deckType.IsPacType()) {
        TRACE("Deck Pac stuff\n");
        err = _p_DeckLoader->LoadCardPac(_deckType);
        if (err != NULL) {
            return err;
        }
        err = _p_DeckLoader->LoadSymbolsForPac(_deckType);
        if (err != NULL) {
            return err;
        }
    } else {
        return ERR_UTIL::ErrorCreate("Only pac file supported");
    }

    _p_Scene_background = pSceneBackground;

    _p_FontStatus = GameSettings::GetSettings()->GetFontDjvBoldBig();
    _p_FontText = pGameSettings->GetFontDjvSmall();
    setMapValues();

    // load images for animation stuff
    for (int i = 0; i < NUM_ANIMAGES; i++) {
        _p_AnImages[i] = IMG_Load(lpszaImage_filenames[i]);
        if (_p_AnImages[i] == NULL) {
            return ERR_UTIL::ErrorCreate("Cannot load image %s: %s",
                                         lpszaImage_filenames[i],
                                         SDL_GetError());
        }

        Uint8 r, g, b, a;
        if (i == 3 || i == 4 || i == 13) {
            r = 0;
            g = 0;
            b = 0;
        } else if (!SDL_ReadSurfacePixel(_p_AnImages[i], 0, 0, &r, &g, &b,
                                         &a)) {
            return ERR_UTIL::ErrorCreate(
                "Cannot read first pixel of image %s: %s",
                lpszaImage_filenames[i], SDL_GetError());
        }
        if (!SDL_SetSurfaceColorKey(
                _p_AnImages[i], true,
                SDL_MapRGB(SDL_GetPixelFormatDetails(_p_AnImages[i]->format),
                           SDL_GetSurfacePalette(_p_AnImages[i]), r, g, b))) {
            return ERR_UTIL::ErrorCreate(
                "Cannot set color key for image %s: %s",
                lpszaImage_filenames[i], SDL_GetError());
        }
    }

    _p_MusicMgr = pGameSettings->GetMusicManager();

    initButtons();

    // balloons of the opponent and of the gui player, placed by
    // repositionRegions()
    if (_p_balGfx == NULL) {
        _p_balGfx = new BalloonGfx();
    }
    if (_p_balGfxPlayer == NULL) {
        _p_balGfxPlayer = new BalloonGfx();
    }

    // messagebox background surface
    _p_AlphaDisplay =
        SDL_CreateSurface(_p_Screen->w, _p_Screen->h, SDL_PIXELFORMAT_XRGB8888);

    _p_Surf_Bar = GFX_UTIL::SDL_CreateRGBSurface(_p_Screen->w, _p_Screen->h, 32,
                                                 0, 0, 0, 0);

    SDL_FillSurfaceRect(
        _p_Surf_Bar, NULL,
        SDL_MapRGB(SDL_GetPixelFormatDetails(pScreen->format), NULL, 0, 0, 0));

    SDL_SetSurfaceBlendMode(_p_Surf_Bar, SDL_BLENDMODE_BLEND);
    SDL_SetSurfaceAlphaMod(_p_Surf_Bar, 127);

    return NULL;
}

void InvidoGfx::setMapValues() {
    GameSettings* pGameSettings = GameSettings::GetSettings();
    Languages* pLangMgr = pGameSettings->GetLanguageMan();
    // points name
    _MapPunti[SC_PATTA] = pLangMgr->GetStringId(Languages::ID_S_PATA);
    _MapPunti[SC_CANELA] = pLangMgr->GetStringId(Languages::ID_S_CANELA);
    _MapPunti[SC_INVIDO] = pLangMgr->GetStringId(Languages::ID_S_INVIDO);
    _MapPunti[SC_TRASMAS] = pLangMgr->GetStringId(Languages::ID_S_TRASMAS);
    _MapPunti[SC_TRASMASNOEF] =
        pLangMgr->GetStringId(Languages::ID_S_TRASMASNOEF);
    _MapPunti[SC_FUERAJEUQ] = pLangMgr->GetStringId(Languages::ID_S_FUERAJEUQ);
    _MapPunti[SC_PARTIDA] = pLangMgr->GetStringId(Languages::ID_S_PARTIDA);

    // buttons  strings
    _Map_bt_Say[eSayPlayer::SP_AMONTE] =
        pLangMgr->GetStringId(Languages::ID_S_BT_AMONTE);
    _Map_bt_Say[eSayPlayer::SP_INVIDO] =
        pLangMgr->GetStringId(Languages::ID_S_BT_INVIDO);
    _Map_bt_Say[eSayPlayer::SP_TRASMAS] =
        pLangMgr->GetStringId(Languages::ID_S_BT_TRASMAS);
    _Map_bt_Say[eSayPlayer::SP_TRASMASNOEF] =
        pLangMgr->GetStringId(Languages::ID_S_BT_TRASMASNOEF);
    _Map_bt_Say[eSayPlayer::SP_FUERAJEUQ] =
        pLangMgr->GetStringId(Languages::ID_S_BT_FUERAJEUQ);
    _Map_bt_Say[eSayPlayer::SP_PARTIDA] =
        pLangMgr->GetStringId(Languages::ID_S_BT_PARTIDA);
    _Map_bt_Say[eSayPlayer::SP_VABENE] =
        pLangMgr->GetStringId(Languages::ID_S_BT_VABENE);
    _Map_bt_Say[eSayPlayer::SP_VADOVIA] =
        pLangMgr->GetStringId(Languages::ID_S_BT_VADOVIA);
    _Map_bt_Say[eSayPlayer::SP_CHIAMADIPIU] =
        pLangMgr->GetStringId(Languages::ID_S_BT_CHIAMADIPIU);
    _Map_bt_Say[eSayPlayer::SP_NO] =
        pLangMgr->GetStringId(Languages::ID_S_BT_NO);
    _Map_bt_Say[eSayPlayer::SP_GIOCA] =
        pLangMgr->GetStringId(Languages::ID_S_BT_GIOCA);
    _Map_bt_Say[eSayPlayer::SP_VADODENTRO] =
        pLangMgr->GetStringId(Languages::ID_S_BT_VADODENTRO);
    _Map_bt_Say[eSayPlayer::SP_CHIAMA_BORTOLO] =
        pLangMgr->GetStringId(Languages::ID_S_BT_CHIAMA_BORTOLO);
    _Map_bt_Say[eSayPlayer::SP_NOTHING] = "";

    // say strings
    _Map_fb_Say[eSayPlayer::SP_AMONTE] =
        pLangMgr->GetStringId(Languages::ID_S_AMONTE);
    _Map_fb_Say[eSayPlayer::SP_INVIDO] =
        pLangMgr->GetStringId(Languages::ID_S_INVIDO);
    _Map_fb_Say[eSayPlayer::SP_TRASMAS] =
        pLangMgr->GetStringId(Languages::ID_S_TRASMAS);
    _Map_fb_Say[eSayPlayer::SP_TRASMASNOEF] =
        pLangMgr->GetStringId(Languages::ID_S_TRASMASNOEF);
    _Map_fb_Say[eSayPlayer::SP_FUERAJEUQ] =
        pLangMgr->GetStringId(Languages::ID_S_FUERAJEUQ);
    _Map_fb_Say[eSayPlayer::SP_PARTIDA] =
        pLangMgr->GetStringId(Languages::ID_S_PARTIDA);
    _Map_fb_Say[eSayPlayer::SP_VABENE] =
        pLangMgr->GetStringId(Languages::ID_S_VABENE);
    _Map_fb_Say[eSayPlayer::SP_VADOVIA] =
        pLangMgr->GetStringId(Languages::ID_S_VADOVIA);
    _Map_fb_Say[eSayPlayer::SP_CHIAMADIPIU] =
        pLangMgr->GetStringId(Languages::ID_S_CHIAMADIPIU);
    _Map_fb_Say[eSayPlayer::SP_NO] = pLangMgr->GetStringId(Languages::ID_S_NO);
    _Map_fb_Say[eSayPlayer::SP_GIOCA] =
        pLangMgr->GetStringId(Languages::ID_S_GIOCA);
    _Map_fb_Say[eSayPlayer::SP_VADODENTRO] =
        pLangMgr->GetStringId(Languages::ID_S_VADODENTRO);

    // sound call echo player
    _Map_id_EchoSay[eSayPlayer::SP_AMONTE] = MusicManager::SND_IG_MONTE_NORM;
    _Map_id_EchoSay[eSayPlayer::SP_INVIDO] = MusicManager::SND_IG_INV_NORM;
    _Map_id_EchoSay[eSayPlayer::SP_TRASMAS] = MusicManager::SND_IG_TRASMAS;
    _Map_id_EchoSay[eSayPlayer::SP_TRASMASNOEF] = MusicManager::SND_IG_TRASNOEF;
    _Map_id_EchoSay[eSayPlayer::SP_FUERAJEUQ] = MusicManager::SND_IG_FUORIGIOCO;
    _Map_id_EchoSay[eSayPlayer::SP_PARTIDA] = MusicManager::SND_IG_PARTIDA;
    _Map_id_EchoSay[eSayPlayer::SP_VABENE] = MusicManager::SND_IG_VABENE;
    _Map_id_EchoSay[eSayPlayer::SP_VADOVIA] = MusicManager::SND_IG_VUVIA;
    _Map_id_EchoSay[eSayPlayer::SP_CHIAMADIPIU] =
        MusicManager::SND_IG_CHIAMAPIU;
    _Map_id_EchoSay[eSayPlayer::SP_NO] = MusicManager::SND_IG_NO;
    _Map_id_EchoSay[eSayPlayer::SP_GIOCA] = MusicManager::SND_IG_GIOCA;
    _Map_id_EchoSay[eSayPlayer::SP_CHIAMA_BORTOLO] =
        MusicManager::SND_IG_BORTOLO;
    // sound synth opponent
    _Map_idSynth_Say[eSayPlayer::SP_AMONTE] = MusicManager::SND_WAV_SYF_MONTE;
    _Map_idSynth_Say[eSayPlayer::SP_INVIDO] = MusicManager::SND_WAV_SYF_INVIDO;
    _Map_idSynth_Say[eSayPlayer::SP_TRASMAS] =
        MusicManager::SND_WAV_SYF_TRASMAS;
    _Map_idSynth_Say[eSayPlayer::SP_TRASMASNOEF] =
        MusicManager::SND_WAV_SYF_NOEF;
    _Map_idSynth_Say[eSayPlayer::SP_FUERAJEUQ] =
        MusicManager::SND_WAV_SYF_FUORIGI;
    _Map_idSynth_Say[eSayPlayer::SP_PARTIDA] =
        MusicManager::SND_WAV_SYF_PARTIDA;
    _Map_idSynth_Say[eSayPlayer::SP_VABENE] = MusicManager::SND_WAV_SYF_VABENE;
    _Map_idSynth_Say[eSayPlayer::SP_VADOVIA] = MusicManager::SND_WAV_SYF_VUVIA;
    _Map_idSynth_Say[eSayPlayer::SP_CHIAMADIPIU] =
        MusicManager::SND_WAV_SYF_CHIADIPIU;

    _Map_idSynth_Say[eSayPlayer::SP_NO] = MusicManager::SND_WAV_SYF_NO;
    _Map_idSynth_Say[eSayPlayer::SP_GIOCA] = MusicManager::SND_WAV_SYF_GIOCA;
}

ClickCb InvidoGfx::prepClickCb() {
    static VClickCb const tc = {.Click = (&fncBind_ButtonClicked)};
    return (ClickCb){.tc = &tc, .self = this};
}

ClickCb InvidoGfx::prepClickQuitCb() {
    static VClickCb const tc = {.Click = (&fncBind_ButtonQuitClick)};
    return (ClickCb){.tc = &tc, .self = this};
}

ClickCb InvidoGfx::prepClickNewGameCb() {
    static VClickCb const tc = {.Click = (&fncBind_ButtonNewGameClick)};
    return (ClickCb){.tc = &tc, .self = this};
}

ClickCb InvidoGfx::prepClickToggleFullscreenCb() {
    static VClickCb const tc = {.Click =
                                    (&fncBind_ButtonToggleFullscreenClick)};
    return (ClickCb){.tc = &tc, .self = this};
}

LPErrInApp InvidoGfx::OnResize(SDL_Surface* pScreen) {
    if (pScreen == NULL) {
        return ERR_UTIL::ErrorCreate("Invalid screen in InvidoGfx::OnResize");
    }
    _p_Screen = pScreen;
    // card coordinates change with the layout: drop any pending drag
    cancelDrag();
    if (_p_ScreenBackbufferDrag != NULL) {
        SDL_DestroySurface(_p_ScreenBackbufferDrag);
        _p_ScreenBackbufferDrag = NULL;
    }

    if (_p_AlphaDisplay != NULL) {
        SDL_DestroySurface(_p_AlphaDisplay);
    }
    _p_AlphaDisplay =
        SDL_CreateSurface(_p_Screen->w, _p_Screen->h, SDL_PIXELFORMAT_XRGB8888);
    if (_p_AlphaDisplay == NULL) {
        return ERR_UTIL::ErrorCreate("Cannot recreate alpha display: %s\n",
                                     SDL_GetError());
    }
    // the mano end animation keeps its background in the alpha display:
    // take it again from the redrawn scene
    g_animEndManoInfo.sceneSaved = false;

    initButtons();
    repositionRegions();
    if (_p_InvidoCore != NULL) {
        drawStaticScene();
    }

    return NULL;
}

LPErrInApp InvidoGfx::HandleEvent(SDL_Event* pEvent,
                                  const SDL_Point& targetPos) {
    if (pEvent == NULL) {
        return ERR_UTIL::ErrorCreate("Invalid Invido event");
    }
    if (_p_InvidoCore == NULL) {
        return ERR_UTIL::ErrorCreate("Invido core is not initialized");
    }

    if (isInVictoryState()) {
        switch (pEvent->type) {
            case SDL_EVENT_QUIT:
                endVictoryAnimation();
                _state = eState::FADING_OUT;
                return NULL;
            case SDL_EVENT_KEY_DOWN:
                if (pEvent->key.key == SDLK_ESCAPE ||
                    pEvent->key.key == SDLK_SPACE ||
                    pEvent->key.key == SDLK_RETURN) {
                    endVictoryAnimation();
                    return NULL;
                }
                break;
            case SDL_EVENT_MOUSE_BUTTON_DOWN:
            case SDL_EVENT_FINGER_DOWN:
                endVictoryAnimation();
                return NULL;
            default:
                break;
        }
        return NULL;
    }

    if (_state == eState::IN_MSGBOX) {
        return _p_MsgBox->HandleEvent(pEvent, targetPos);
    }
    if (_state == eState::FADING_OUT || _state == eState::WAIT_FOR_FADING) {
        if (pEvent->type == SDL_EVENT_KEY_DOWN &&
            pEvent->key.key == SDLK_ESCAPE) {
            TRACE_DEBUG("[InvidoGfx - event] escape\n");
            _state = eState::TERMINATED;
            return NULL;
        }
        return NULL;
    }

    switch (pEvent->type) {
        case SDL_EVENT_QUIT:
            TRACE_DEBUG("[InvidoGfx - event] quit\n");
            _state = eState::FADING_OUT;
            return NULL;

        case SDL_EVENT_KEY_DOWN:
            if (pEvent->key.key == SDLK_ESCAPE) {
                TRACE_DEBUG("[InvidoGfx - event] escape\n");
                Uint32 flags = SDL_GetWindowFlags(_p_Window);
                if (flags & SDL_WINDOW_FULLSCREEN) {
                    BtToggleFullscreenClick();
                } else {
                    BtQuitClick();
                }
                return NULL;
            }
            if (pEvent->key.key == SDLK_A) {
                TRACE_DEBUG("[InvidoGfx - event] animation victory\n");
                if (_state == eState::IN_GAME ||
                    _state == eState::DELAY_ACTION) {
                    startVictoryAnimation(_state);
                }
                return NULL;
            }
            if (pEvent->key.key == SDLK_N) {
                TRACE_DEBUG("[InvidoGfx - event] ask for a new game\n");
                _state = eState::ASK_FOR_NEW_GAME;
            }
            if (pEvent->key.key == SDLK_F) {
                TRACE_DEBUG("[InvidoGfx - event] toggle fullscreen\n");
                BtToggleFullscreenClick();
            }
            break;
#if HASTOUCH
        case SDL_EVENT_FINGER_DOWN:
            for (int i = 0; i < NUMOFBUTTON; i++) {
                _p_btArrayCmd[i]->FingerDown(pEvent);
            }
            _p_BtQuit->FingerDown(pEvent);
            _p_BtNewGame->FingerDown(pEvent);
            _p_BtToggleFullscreen->FingerDown(pEvent);
            handleGameLoopFingerDownEvent(pEvent);
            break;
        case SDL_EVENT_FINGER_MOTION:
            handleGameLoopFingerMotionEvent(pEvent);
            break;
        case SDL_EVENT_FINGER_UP:
            handleGameLoopFingerUpEvent(pEvent);
            break;
#endif
#if HASMOUSE
        case SDL_EVENT_MOUSE_BUTTON_DOWN: {
            LPErrInApp error = handleGameLoopMouseDownEvent(pEvent, targetPos);
            if (error != NULL) {
                return error;
            }
            break;
        }
        case SDL_EVENT_MOUSE_MOTION:
            handleGameLoopMouseMoveEvent(pEvent, targetPos);
            break;
        case SDL_EVENT_MOUSE_BUTTON_UP: {
            LPErrInApp error = handleGameLoopMouseUpEvent(pEvent, targetPos);
            if (error != NULL) {
                return error;
            }
            break;
        }
#endif
        default:
            break;
    }

    return NULL;
}
LPErrInApp InvidoGfx::HandleIterate(bool& done) {
    if (_dragCardIx >= 0 && _state != eState::IN_GAME &&
        _state != eState::DELAY_ACTION) {
        // message box, new game, fading...: the pending drag is no longer
        // valid
        cancelDrag();
    }
    if (_state == eState::WAIT_FOR_FADING) {
        if (_p_FadeAction->IsInProgress()) {
            _p_FadeAction->Iterate();
            return NULL;
        }
        _state = _stateAfter;
    }

    if (_state == eState::READY_TO_START) {
        _state = eState::FIRST_SCENE;
        return NULL;
    }

    if (_state == eState::FIRST_SCENE) {
        drawStaticScene();
        _state = eState::IN_GAME;
        return NULL;
    }

    if (_state == eState::ASK_FOR_NEW_GAME) {
        LPGameSettings pGameSettings = GameSettings::GetSettings();
        Languages* pLanguages = pGameSettings->GetLanguageMan();
        _stateAfterYes = eState::DO_NEWGAME;
        _stateAfterNo = eState::IN_GAME;
        _state = eState::IN_MSGBOX;
        showYesNoMsgBox(pLanguages->GetCStringId(Languages::ASK_NEWGAME));
        return NULL;
    }

    if (_state == eState::DO_NEWGAME) {
        delayInfo_Reset(&g_delayInfo);
        animBeginGiocataInfo_Reset(&g_animBeginGiocataInfo);
        animEndManoInfo_Reset(&g_animEndManoInfo);
        victoryInfo_Reset(&g_victoryInfo);
        InitInvidoVsCPU();
        _p_InvidoCore->NewMatch();
        _state = eState::FIRST_SCENE;
        return NULL;
    }

    if (_state == eState::FADING_OUT) {
        delayInfo_Reset(&g_delayInfo);
        animBeginGiocataInfo_Reset(&g_animBeginGiocataInfo);
        animEndManoInfo_Reset(&g_animEndManoInfo);
        LPErrInApp error = _p_FadeAction->Fade(_p_Screen, _p_Screen, 1, true,
                                               _fnUpdateScreen, NULL);
        if (error != NULL) {
            return error;
        }
        if (_p_MusicMgr->IsPlayingMusic()) {
            _p_MusicMgr->StopMusic(300);
        }
        _state = eState::WAIT_FOR_FADING;
        _stateAfter = eState::TERMINATED;
        return NULL;
    }

    if (_state == eState::TERMINATED) {
        delayInfo_Reset(&g_delayInfo);
        animBeginGiocataInfo_Reset(&g_animBeginGiocataInfo);
        animEndManoInfo_Reset(&g_animEndManoInfo);
        if (_p_MusicMgr->IsPlayingMusic()) {
            _p_MusicMgr->StopMusic(0);
        }
        done = true;
        return NULL;
    }

    if (_state == eState::IN_MSGBOX) {
        bool msgBoxDone = false;
        LPErrInApp error = _p_MsgBox->HandleIterate(msgBoxDone);
        if (error != NULL) {
            return error;
        }
        if (msgBoxDone) {
            if (_p_MsgBox->GetType() ==
                MesgBoxGfx::eMSGBOX_TYPE::TY_MB_YES_NO) {
                if (_p_MsgBox->GetResult() ==
                    MesgBoxGfx::eMSGBOX_RES::RES_YES) {
                    _state = _stateAfterYes;
                } else {
                    _state = _stateAfterNo;
                    drawStaticScene();
                }
            } else {
                // the message box left its own frame on screen: restore the
                // scene before continuing
                drawStaticScene();
                _state = _stateAfter;
            }
        }
        return NULL;
    }

    if (isInVictoryState()) {
        return VictoryAnimationIterate();
    }

    if (_state == eState::ANIMATE_BEGIN_GIOCATA) {
        if (!animateBeginGiocataStep()) {
            return NULL;  // keep animating, no NextAction
        }
        TRACE_DEBUG("animateBeginGiocata - end\n");
        animBeginGiocataInfo_Reset(&g_animBeginGiocataInfo);
        _state = eState::IN_GAME;
        // restore the scene
        drawStaticScene();
        return NULL;  // NextAction resumes on the next tick
    }

    if (_state == eState::ANIMATE_END_MANO) {
        if (!animateManoEndStep()) {
            return NULL;  // keep animating, no NextAction
        }
        TRACE_DEBUG("animateManoEnd - end\n");
        animEndManoInfo_Reset(&g_animEndManoInfo);
        _state = eState::IN_GAME;
        // restore the scene
        drawStaticScene();
        return NULL;  // NextAction resumes on the next tick
    }

    if (_state == eState::ANIMATE_END_GIOCATA) {
        if (!animGiocataEndStep()) {
            return NULL;  // keep animating, no NextAction
        }
        TRACE_DEBUG("animGiocataEnd - end\n");
        // copy: the reset clears the message
        STRING strMsg = g_animEndGiocataInfo.strMsg;
        animEndGiocataInfo_Reset(&g_animEndGiocataInfo);
        // the message box is shown over the leds of the last frame
        _stateAfter = eState::IN_GAME;
        _state = eState::IN_MSGBOX;
        showOkMsgBox(strMsg.c_str());
        return NULL;  // NextAction resumes after the message box
    }

    if (_state == eState::IN_GAME || _state == eState::DELAY_ACTION) {
        // balloon just started or its show time is elapsed: refresh the scene
        // bitwise or: both balloons have to iterate
        if (_p_balGfx->Iterate() | _p_balGfxPlayer->Iterate()) {
            drawStaticScene();
        }
    }

    if (_state == eState::DELAY_ACTION) {
        if (delayInfo_IsWaiting(&g_delayInfo, _p_MusicMgr)) {
            return NULL;  // keep waiting, no NextAction
        }
        // copy: the continuation may start a new delay
        std::function<LPErrInApp()> cb = g_delayInfo.continueCb;
        delayInfo_Reset(&g_delayInfo);
        _state = eState::IN_GAME;
        if (cb) {
            LPErrInApp err = cb();
            if (err != NULL) {
                return err;
            }
        }
        return NULL;  // NextAction resumes on the next tick
    }

    if (_state == eState::IN_GAME && g_animEndGiocataInfo.pending) {
        // the mano end is over: now the giocata end, before any NextAction
        startAnimGiocataEnd();
        return NULL;
    }

    if (_state == eState::IN_GAME) {
        bool hasAction = false;
        return _p_InvidoCore->NextAction(hasAction);
    }
    return NULL;
}

void InvidoGfx::startDelay(Uint64 minMs, int soundChannel,
                           std::function<LPErrInApp()> continueCb) {
    if (_state != eState::IN_GAME && _state != eState::DELAY_ACTION) {
        // never override IN_MSGBOX / FADING_OUT / ASK_FOR_NEW_GAME ...
        return;
    }
    Uint64 now = SDL_GetTicks();
    if (_state == eState::DELAY_ACTION) {
        // a second delay requested before the first ended: keep the longest
        Uint64 deadline = g_delayInfo.startTicks + g_delayInfo.minMs;
        if (deadline > now && deadline - now > minMs) {
            minMs = deadline - now;
        }
    } else {
        delayInfo_Reset(&g_delayInfo);
    }
    g_delayInfo.startTicks = now;
    g_delayInfo.minMs = minMs;
    g_delayInfo.maxMs = minMs + DELAY_SOUND_CAP_MS;
    if (soundChannel >= 0) {
        g_delayInfo.soundChannel = soundChannel;
    }
    if (continueCb) {
        if (g_delayInfo.continueCb) {
            // chain both continuations, in request order
            std::function<LPErrInApp()> prevCb = g_delayInfo.continueCb;
            g_delayInfo.continueCb = [prevCb, continueCb]() -> LPErrInApp {
                LPErrInApp err = prevCb();
                if (err != NULL) {
                    return err;
                }
                return continueCb();
            };
        } else {
            g_delayInfo.continueCb = continueCb;
        }
    }
    TRACE_DEBUG("[InvidoGfx] start delay %llu ms, sound channel %d\n",
                (unsigned long long)minMs, g_delayInfo.soundChannel);
    _state = eState::DELAY_ACTION;
}

void InvidoGfx::cleanup() {
    // AppGfx owns the shared game scene background surface.
    _p_Scene_background = NULL;
    delayInfo_Reset(&g_delayInfo);
    animBeginGiocataInfo_Reset(&g_animBeginGiocataInfo);
    animEndManoInfo_Reset(&g_animEndManoInfo);
    victoryInfo_Reset(&g_victoryInfo);

    _dragCardIx = -1;
    _isDragging = false;
    _lastTapCardIx = -1;
    if (_p_ScreenBackbufferDrag != NULL) {
        SDL_DestroySurface(_p_ScreenBackbufferDrag);
        _p_ScreenBackbufferDrag = NULL;
    }

    _regionPlayerCardsGfx.CleanUp();
    _regionOpponentCardsGfx.CleanUp();
    _regionTableCardsGfx.CleanUp();
    _regionDeckRemainCardsGfx.CleanUp();

    if (_p_Surf_Bar) {
        SDL_DestroySurface(_p_Surf_Bar);
        _p_Surf_Bar = NULL;
    }
    if (_p_DeckLoader) {
        delete _p_DeckLoader;
        _p_DeckLoader = NULL;
    }
    if (_p_AlphaDisplay) {
        SDL_DestroySurface(_p_AlphaDisplay);
        _p_AlphaDisplay = NULL;
    }
    for (int i = 0; i < InvidoGfx::NUM_ANIMAGES; i++) {
        if (_p_AnImages[i] != NULL) {
            SDL_DestroySurface(_p_AnImages[i]);
            _p_AnImages[i] = NULL;
        }
    }
    if (_p_InvidoCore) {
        delete _p_InvidoCore;
        _p_InvidoCore = NULL;
        _p_CoreGame = NULL;
    }
}

// Clears the whole screen and draws the background centered. The image can be
// smaller than the screen (e.g. 1024x768 on the 720x1280 narrow portrait).
void InvidoGfx::drawSceneBackground() {
    SDL_FillSurfaceRect(_p_Screen, NULL,
                        SDL_MapRGB(SDL_GetPixelFormatDetails(_p_Screen->format),
                                   NULL, 0, 0, 0));
    if (_p_Scene_background == NULL) {
        return;
    }
    SDL_Rect rctTarget;
    rctTarget.x = (_p_Screen->w - _p_Scene_background->w) / 2;
    rctTarget.y = (_p_Screen->h - _p_Scene_background->h) / 2;
    rctTarget.w = _p_Scene_background->w;
    rctTarget.h = _p_Scene_background->h;
    SDL_BlitSurface(_p_Scene_background, NULL, _p_Screen, &rctTarget);
}

void InvidoGfx::drawStaticScene() {
    drawSceneBackground();

    drawCardStack(_regionOpponentCardsGfx);
    drawCardStack(_regionPlayerCardsGfx);
    drawCardStack(_regionTableCardsGfx);
    drawCardStack(_regionDeckRemainCardsGfx);

    showPlayerMarkup(_playerThatHaveMarkup);

    renderPlayerName(PLAYER1);
    renderPlayerName(PLAYER2);

    showCurrentScore();

    for (int j = 0; j < NUMOFBUTTON; j++) {
        _p_btArrayCmd[j]->DrawButton(_p_Screen);
    }
    _p_BtQuit->DrawButton(_p_Screen);
    _p_BtNewGame->DrawButton(_p_Screen);
    _p_BtToggleFullscreen->DrawButton(_p_Screen);

    _p_balGfx->Draw(_p_Screen);
    _p_balGfxPlayer->Draw(_p_Screen);

    if (_isDragging) {
        // keep the scene without the dragged card, then draw it on top
        if (_p_ScreenBackbufferDrag != NULL) {
            SDL_BlitSurface(_p_Screen, NULL, _p_ScreenBackbufferDrag, NULL);
        }
        _dragCardGfx.DrawCardPac(_p_Screen);
    }

    updateTextureAsFlipScreen();
}

void InvidoGfx::updateTextureAsFlipScreen() {
    (_fnUpdateScreen.tc)->UpdateScreen(_fnUpdateScreen.self, _p_Screen);
}

void InvidoGfx::initButtons() {
    const int buttonSpacing = 10;
    const int cmdButtonsPerRow = 5;
    SDL_Rect rctBt = {0, 0, 120, 38};
    // command buttons: from right to left, the second row is below the first
    const int cmdFirstRowY = _p_Screen->h - 203;
    int iXButInit = _p_Screen->w - rctBt.w - 20;

    ClickCb cbBtClicked = prepClickCb();
    for (int i = 0; i < InvidoGfx::NUMOFBUTTON; i++) {
        rctBt.x =
            iXButInit - (i % cmdButtonsPerRow) * (rctBt.w + buttonSpacing);
        rctBt.y =
            cmdFirstRowY + (i / cmdButtonsPerRow) * (rctBt.h + buttonSpacing);
        if (_p_btArrayCmd[i] == NULL) {
            _p_btArrayCmd[i] = new ButtonGfx;
        }
        _p_btArrayCmd[i]->Initialize(&rctBt, _p_Screen, _p_FontStatus, i,
                                     cbBtClicked);
        _p_btArrayCmd[i]->SetNormalTextColor(GFX_UTIL_COLOR::White);
    }

    const int fullscreenSpacing = 30;
    const int fullscreenButtonWidth = 60;
    const int buttonRightMargin = 20;
    const int buttonRowWidth =
        2 * rctBt.w + buttonSpacing + fullscreenSpacing + fullscreenButtonWidth;
    int buttonRowX = _p_Screen->w - buttonRowWidth - buttonRightMargin;
    if (buttonRowX > 400) {
        buttonRowX = 400;
    }
    rctBt.x = buttonRowX;
    rctBt.y = _p_Screen->h - 75;
    if (_p_BtQuit == NULL) {
        _p_BtQuit = new ButtonGfx;
    }
    ClickCb cbBtQuit = prepClickQuitCb();
    _p_BtQuit->Initialize(&rctBt, _p_Screen, _p_FontStatus, 0, cbBtQuit);
    Languages* pLanguages = GameSettings::GetSettings()->GetLanguageMan();
    STRING strQuit = pLanguages->GetStringId(Languages::ID_EXIT);
    _p_BtQuit->SetButtonText(strQuit.c_str());
    _p_BtQuit->SetVisibleState(ButtonGfx::VISIBLE);

    rctBt.x = buttonRowX + rctBt.w + buttonSpacing;
    if (_p_BtNewGame == NULL) {
        _p_BtNewGame = new ButtonGfx;
    }
    ClickCb cbBtNewGame = prepClickNewGameCb();
    _p_BtNewGame->Initialize(&rctBt, _p_Screen, _p_FontStatus, 0, cbBtNewGame);
    STRING strNewGame = pLanguages->GetStringId(Languages::ID_NEWGAME);
    _p_BtNewGame->SetButtonText(strNewGame.c_str());
    _p_BtNewGame->SetVisibleState(ButtonGfx::VISIBLE);

    rctBt.x = buttonRowX + 2 * rctBt.w + buttonSpacing + fullscreenSpacing;
    rctBt.y = _p_Screen->h - 73;
    rctBt.w = fullscreenButtonWidth;
    rctBt.h = 34;
    if (_p_BtToggleFullscreen == NULL) {
        _p_BtToggleFullscreen = new ButtonGfx;
    }
    ClickCb cbBtToggleFullscreen = prepClickToggleFullscreenCb();
    LPGameSettings pGameSettings = GameSettings::GetSettings();
    _p_BtToggleFullscreen->InitializeAsSymbol(&rctBt, _p_Screen,
                                              pGameSettings->GetFontSymb(), 0,
                                              cbBtToggleFullscreen);
    Uint32 flags = SDL_GetWindowFlags(_p_Window);
    STRING strToggleFullscreen = (flags & SDL_WINDOW_FULLSCREEN) ? "✕" : "🗖";
    _p_BtToggleFullscreen->SetButtonText(strToggleFullscreen.c_str());
#if HASFULLSCREENBUTTON
    _p_BtToggleFullscreen->SetVisibleState(ButtonGfx::VISIBLE);
#endif
}

LPErrInApp InvidoGfx::drawCardStack(CardRegionGfx& cardRegion) {
    if (!cardRegion.IsVisible()) {
        return NULL;
    }

    for (int i = 0; i < cardRegion.Size(); i++) {
        CardGfx* pCard = cardRegion.Item(i);
        if (pCard->State == CardGfx::CSW_ST_SYMBOL ||
            pCard->State == CardGfx::CSW_ST_BACK) {
            // symbol surface has 4 images of equal width: index 0 is the card
            // back, index 1 the symbol of a played card
            int symbolIx = (pCard->State == CardGfx::CSW_ST_SYMBOL) ? 1 : 0;
            SDL_Rect srcBack = {symbolIx * _p_DeckLoader->GetSymbolWidth(), 0,
                                _p_DeckLoader->GetSymbolWidth(),
                                _p_DeckLoader->GetSymbolHeight()};
            SDL_Rect dest = {pCard->X(), pCard->Y(), 0, 0};
            SDL_Surface* pSymbSurf = _p_DeckLoader->GetSymbolSurface();
            // the played card symbol is drawn half transparent
            SDL_BlendMode oldBlend = SDL_BLENDMODE_NONE;
            Uint8 oldAlpha = 255;
            if (symbolIx == 1) {
                SDL_GetSurfaceBlendMode(pSymbSurf, &oldBlend);
                SDL_GetSurfaceAlphaMod(pSymbSurf, &oldAlpha);
                SDL_SetSurfaceBlendMode(pSymbSurf, SDL_BLENDMODE_BLEND);
                SDL_SetSurfaceAlphaMod(pSymbSurf, 128);
            }
            bool blitOk;
            if (_scaleFactor > 0.0f) {
                dest.w = (int)(srcBack.w * _scaleFactor);
                dest.h = (int)(srcBack.h * _scaleFactor);
                blitOk = SDL_BlitSurfaceScaled(pSymbSurf, &srcBack, _p_Screen,
                                               &dest, SDL_SCALEMODE_NEAREST);
            } else {
                blitOk = SDL_BlitSurface(pSymbSurf, &srcBack, _p_Screen, &dest);
            }
            if (symbolIx == 1) {
                SDL_SetSurfaceAlphaMod(pSymbSurf, oldAlpha);
                SDL_SetSurfaceBlendMode(pSymbSurf, oldBlend);
            }
            if (!blitOk) {
                return ERR_UTIL::ErrorCreate(
                    "SDL_BlitSurface in InvidoGfx::drawCardStack error: %s\n",
                    SDL_GetError());
            }
        } else if (pCard->State == CardGfx::CSW_ST_VISIBLE) {
            LPErrInApp err = pCard->DrawCardPac(_p_Screen);
            if (err != NULL) {
                return err;
            }
        } else if (pCard->State != CardGfx::CSW_ST_INVISIBLE) {
            SDL_assert(0);
        }
    }
    return NULL;
}

void InvidoGfx::renderPlayerName(Uint8 playerIx) {
    Player* pPlayer = _p_InvidoCore->GetPlayer(playerIx);

    if (playerIx == PLAYER2) {
        GFX_UTIL::DrawStaticSpriteEx(_p_Screen, 0, 0, 150, 25, 310,
                                     _sceneTopY + 17, _p_Surf_Bar);
        GFX_UTIL::DrawString(_p_Screen, pPlayer->GetName().c_str(), 315,
                             _sceneTopY + 21, GFX_UTIL_COLOR::White,
                             _p_FontText);
    } else if (playerIx == PLAYER1) {
        GFX_UTIL::DrawStaticSpriteEx(_p_Screen, 0, 0, 150, 25, 310,
                                     _playerNameBarY, _p_Surf_Bar);
        GFX_UTIL::DrawString(_p_Screen, pPlayer->GetName().c_str(), 315,
                             _playerNameBarY + 4, GFX_UTIL_COLOR::White,
                             _p_FontText);
    } else {
        SDL_assert(0);
    }
}

// Places the opponent balloon below its name bar.
// Called from repositionRegions() because it depends on the layout.
void InvidoGfx::initOpponentBalloon() {
    if (_p_balGfx == NULL || _p_AnImages[IMG_BALLOON] == NULL ||
        _p_AnImages[IMG_BALL_ARROW_UP] == NULL) {
        return;
    }
    SDL_Rect rctBall;
    rctBall.x = 320;
    rctBall.y = _sceneTopY + 100;
    rctBall.w = _p_AnImages[IMG_BALLOON]->w;
    rctBall.h = _p_AnImages[IMG_BALLOON]->h;
    _p_balGfx->Initialize(&rctBall, _p_AnImages[IMG_BALLOON], _p_FontStatus,
                          200);
    _p_balGfx->SetStyle(BalloonGfx::ARROW_UP, _p_AnImages[IMG_BALL_ARROW_UP]);
}

// Places the gui player balloon below the player name bar (see
// renderPlayerName), with the arrow pointing up to it, as the opponent one.
// Called from repositionRegions() because it depends on the layout.
void InvidoGfx::initPlayerBalloon() {
    if (_p_balGfxPlayer == NULL || _p_AnImages[IMG_BALLOON] == NULL ||
        _p_AnImages[IMG_BALL_ARROW_UP] == NULL) {
        return;
    }
    const int nameBarX = 310;
    const int nameBarW = 150;
    const int nameBarH = 25;
    SDL_Rect rctBall;
    rctBall.w = _p_AnImages[IMG_BALLOON]->w;
    rctBall.h = _p_AnImages[IMG_BALLOON]->h;
    rctBall.x = nameBarX + nameBarW / 2 - rctBall.w / 2;
    rctBall.y = _playerNameBarY + nameBarH + 5 +
                _p_AnImages[IMG_BALL_ARROW_UP]->h;
    if (rctBall.y + rctBall.h > _p_Screen->h) {
        // not enough room below the name: keep the balloon on screen
        rctBall.y = _p_Screen->h - rctBall.h;
    }
    _p_balGfxPlayer->Initialize(&rctBall, _p_AnImages[IMG_BALLOON],
                                _p_FontStatus, 200);
    _p_balGfxPlayer->SetStyle(BalloonGfx::ARROW_UP,
                              _p_AnImages[IMG_BALL_ARROW_UP]);
}

void InvidoGfx::createRegionsInit() { repositionRegions(); }

void InvidoGfx::repositionRegions() {
    int cardSpacing = 17;
    _scaleFactor = 0.0f;
    _sceneTopY = 0;
    if (GameSettings::GetSettings()->IsNarrowPortrait()) {
        // same card size and spacing as Solitario, see
        // SolitarioGfx::repositionRegions(). The spacing of the wide decks
        // keeps the hand on the left of the name bars
        cardSpacing = 14;
        switch (_deckType.GetType()) {
            case eDeckType::TAROCK_PIEMONT:
                _scaleFactor = 0.75f;
                cardSpacing = 6;
                break;
            case eDeckType::TOSCANA:
            case eDeckType::SICILIA:
            case eDeckType::SARDEGNA:
            case eDeckType::NAPOLI:
            case eDeckType::GENOVA:
                cardSpacing = 10;
                break;
            default:
                break;
        }
        // Same height as the background image (1024x768), centered as in
        // drawSceneBackground(). Do not use _p_Scene_background->h: the green
        // background fills the screen and would move the layout to the top.
        const int sceneHeight = 768;
        if (sceneHeight < _p_Screen->h) {
            _sceneTopY = (_p_Screen->h - sceneHeight) / 2;
        }
    }

    int cardWidth = _p_DeckLoader->GetCardWidth();
    int cardHeight = _p_DeckLoader->GetCardHeight();
    if (_scaleFactor > 0.0f) {
        cardWidth = (int)(cardWidth * _scaleFactor);
        cardHeight = (int)(cardHeight * _scaleFactor);
    }

    _regionOpponentCardsGfx.SetX(cardSpacing);
    _regionOpponentCardsGfx.SetY(_sceneTopY + 10);
    _regionOpponentCardsGfx.SetxOffset(cardWidth + cardSpacing);
    _regionOpponentCardsGfx.SetyOffset(0);

    _regionPlayerCardsGfx.SetX(cardSpacing);
    _regionPlayerCardsGfx.SetY(_sceneTopY + cardHeight * 3 + 10);
    _regionPlayerCardsGfx.SetxOffset(cardWidth + cardSpacing);
    _regionPlayerCardsGfx.SetyOffset(0);

    _regionTableCardsGfx.SetX(cardWidth + 2 * cardSpacing);
    _regionTableCardsGfx.SetY(_sceneTopY + cardHeight * 2 - cardHeight / 2 +
                              10);
    _regionTableCardsGfx.SetxOffset(3 * cardSpacing);
    _regionTableCardsGfx.SetyOffset(0);

    _regionDeckRemainCardsGfx.SetX(_regionTableCardsGfx.X() + cardWidth +
                                   _regionTableCardsGfx.GetxOffset() +
                                   cardSpacing);
    _regionDeckRemainCardsGfx.SetY(_regionTableCardsGfx.Y());

    _regionOpponentCardsGfx.SetScaleFactor(_scaleFactor);
    _regionPlayerCardsGfx.SetScaleFactor(_scaleFactor);
    _regionTableCardsGfx.SetScaleFactor(_scaleFactor);
    _regionDeckRemainCardsGfx.SetScaleFactor(_scaleFactor);

    _regionOpponentCardsGfx.InitCardCoords();
    _regionPlayerCardsGfx.InitCardCoords();
    _regionTableCardsGfx.InitCardCoords();
    _regionDeckRemainCardsGfx.InitCardCoords();

    // gui player name bar just below its cards, then its balloon
    _playerNameBarY = _regionPlayerCardsGfx.Y() + cardHeight + 10;
    initOpponentBalloon();
    initPlayerBalloon();
}

// Prepares the deal animation and switches to ANIMATE_BEGIN_GIOCATA.
// The frames are drawn by animateBeginGiocataStep() from HandleIterate.
void InvidoGfx::animateBeginGiocata() {
    TRACE_DEBUG("animateBeginGiocata - begin\n");
    if (_state != eState::IN_GAME) {
        // never override IN_MSGBOX / FADING_OUT / DELAY_ACTION ...
        drawStaticScene();
        return;
    }
    animBeginGiocataInfo_Reset(&g_animBeginGiocataInfo);
    for (int i = 0; i < NUM_CARDS_HAND; i++) {
        CardGfx* pCard = _regionPlayerCardsGfx.Item(i);
        CardGfx& cardTmp = g_animBeginGiocataInfo.cards[i];
        cardTmp.Copy(pCard);
        LPErrInApp err = cardTmp.SetIdx(pCard->Index(), _deckType);
        if (err != NULL) {
            SDL_assert(0);
            drawStaticScene();
            return;
        }
        cardTmp._x = 10;
        cardTmp._y = _sceneTopY + 40;
        cardTmp._vx = 0;
        cardTmp._vy = 0;
    }
    _state = eState::ANIMATE_BEGIN_GIOCATA;
}

// One frame of the deal animation. Returns true when the animation is over.
bool InvidoGfx::animateBeginGiocataStep() {
    LPanimBeginGiocataInfo pInfo = &g_animBeginGiocataInfo;
    if (pInfo->currCard >= NUM_CARDS_HAND) {
        return true;
    }
    Uint64 now = SDL_GetTicks();
    if (now - pInfo->lastStepTicks < ANIM_BEGIN_GIOCATA_FRAME_MS) {
        return false;
    }
    pInfo->lastStepTicks = now;

    const int GRAVITY = 1;
    CardGfx* pLastSlot = _regionPlayerCardsGfx.Item(NUM_CARDS_HAND - 1);
    CardGfx* pTarget = _regionPlayerCardsGfx.Item(pInfo->currCard);
    CardGfx& card = pInfo->cards[pInfo->currCard];

    if (card._x > pLastSlot->X() + pLastSlot->Width()) {
        // go back on x
        card._vx = -6;
    }
    card._vy += GRAVITY;
    card._vx += GRAVITY;
    card._x += card._vx;
    card._y += card._vy;
    pInfo->frameCount++;

    if (card._y >= pTarget->Y() ||
        pInfo->frameCount >= ANIM_BEGIN_GIOCATA_MAX_FRAMES) {
        // ok the card reach the position
        card._x = pTarget->X();
        card._y = pTarget->Y();
        pInfo->currCard++;
        pInfo->frameCount = 0;
    }

    // clear screen and draw the cards dealt so far
    drawSceneBackground();
    int lastToDraw = pInfo->currCard < NUM_CARDS_HAND ? pInfo->currCard
                                                      : NUM_CARDS_HAND - 1;
    for (int i = 0; i <= lastToDraw; i++) {
        pInfo->cards[i].DrawCard(_p_Screen);
    }
    updateTextureAsFlipScreen();

    return pInfo->currCard >= NUM_CARDS_HAND;
}

// Prepares the mano end animation and switches to ANIMATE_END_MANO.
// The frames are drawn by animateManoEndStep() from HandleIterate.
// playerIx is the trick winner, any index outside the table means patada.
void InvidoGfx::animateManoEnd(Uint8 playerIx) {
    TRACE_DEBUG("animateManoEnd - begin\n");
    if (_state != eState::IN_GAME) {
        // never override IN_MSGBOX / FADING_OUT / DELAY_ACTION ...
        return;
    }
    animEndManoInfo_Reset(&g_animEndManoInfo);
    bool hasCards = false;
    for (int i = 0; i < NUM_CARDS_PLAYED; i++) {
        CardGfx& cardTmp = g_animEndManoInfo.cards[i];
        if (i < _regionTableCardsGfx.Size()) {
            CardGfx* pCard = _regionTableCardsGfx.Item(i);
            cardTmp.Copy(pCard);
            LPErrInApp err = cardTmp.SetIdx(pCard->Index(), _deckType);
            if (err != NULL) {
                SDL_assert(0);
                animEndManoInfo_Reset(&g_animEndManoInfo);
                return;
            }
            if (cardTmp.State == CardGfx::CSW_ST_VISIBLE) {
                hasCards = true;
            }
        }
    }
    if (!hasCards) {
        return;
    }

    // phase 1: move on x towards each other
    g_animEndManoInfo.cards[0]._vy = 0;
    g_animEndManoInfo.cards[0]._vx = +ANIM_END_MANO_PHASE1_SPEED;
    g_animEndManoInfo.cards[1]._vy = 0;
    g_animEndManoInfo.cards[1]._vx = -ANIM_END_MANO_PHASE1_SPEED;
    g_animEndManoInfo.playerIx = playerIx;
    _state = eState::ANIMATE_END_MANO;
}

// One frame of the mano end animation. Returns true when the animation is
// over.
bool InvidoGfx::animateManoEndStep() {
    LPanimEndManoInfo pInfo = &g_animEndManoInfo;
    if (!pInfo->sceneSaved) {
        // the screen holds the static scene without the table cards (drawn
        // by ALG_ManoEnd after the table cleanup): keep it as background
        SDL_BlitSurface(_p_Screen, NULL, _p_AlphaDisplay, NULL);
        pInfo->sceneSaved = true;
    }
    Uint64 now = SDL_GetTicks();
    if (now - pInfo->lastStepTicks < ANIM_END_MANO_FRAME_MS) {
        return false;
    }
    pInfo->lastStepTicks = now;

    CardGfx& card0 = pInfo->cards[0];
    CardGfx& card1 = pInfo->cards[1];
    for (int i = 0; i < NUM_CARDS_PLAYED; i++) {
        pInfo->cards[i]._x += pInfo->cards[i]._vx;
        pInfo->cards[i]._y += pInfo->cards[i]._vy;
    }
    pInfo->frameCount++;

    bool isEnd = false;
    if (!pInfo->phase1Done) {
        if (card1.State != CardGfx::CSW_ST_VISIBLE || card1._x <= card0._x) {
            // ok the cards reach the central position
            card0._vx = 0;
            card1._vx = 0;
            pInfo->phase1Done = true;
        }
    } else {
        // phase 2: move the cards to the trick winner
        const int acc = ANIM_END_MANO_PHASE2_ACC;
        if (pInfo->playerIx == 0) {
            card0._vy += acc;
            card1._vy += acc;
            isEnd = card0._y >= _p_Screen->h && card1._y >= _p_Screen->h;
        } else if (pInfo->playerIx == 1) {
            card0._vy -= acc;
            card1._vy -= acc;
            isEnd = card0._y + card0.Height() <= 0 &&
                    card1._y + card1.Height() <= 0;
        } else {
            // patada
            card0._vx -= acc;
            card1._vx -= acc;
            isEnd = card0._x + card0.Width() <= 0 &&
                    card1._x + card1.Width() <= 0;
        }
    }
    if (pInfo->frameCount >= ANIM_END_MANO_MAX_FRAMES) {
        isEnd = true;
    }

    // restore the scene and draw the moving cards
    SDL_BlitSurface(_p_AlphaDisplay, NULL, _p_Screen, NULL);
    if (!isEnd) {
        for (int i = 0; i < NUM_CARDS_PLAYED; i++) {
            if (pInfo->cards[i].State == CardGfx::CSW_ST_VISIBLE) {
                pInfo->cards[i].DrawCard(_p_Screen);
            }
        }
    }
    updateTextureAsFlipScreen();

    return isEnd;
}

// Prepares the giocata end animation. The frames are drawn by
// animGiocataEndStep() from HandleIterate, which shows the message box strMsg
// when the animation is over.
// If the mano end delay/animation is still running (the core sends ManoEnd
// and GiocataEnd in the same NextAction call), the animation is kept pending
// and HandleIterate starts it when the state is back to IN_GAME.
void InvidoGfx::animGiocataEnd(Uint8 playerIx, bool bIsPata,
                               const STRING& strMsg) {
    TRACE_DEBUG("animGiocataEnd - begin\n");
    animEndGiocataInfo_Reset(&g_animEndGiocataInfo);
    g_animEndGiocataInfo.playerIx = playerIx;
    g_animEndGiocataInfo.isPata = bIsPata;
    g_animEndGiocataInfo.strMsg = strMsg;

    if (_state == eState::IN_GAME) {
        startAnimGiocataEnd();
        return;
    }
    if (_state == eState::DELAY_ACTION || _state == eState::ANIMATE_END_MANO ||
        _state == eState::ANIMATE_BEGIN_GIOCATA) {
        TRACE_DEBUG("animGiocataEnd - pending, state %d\n", _state);
        g_animEndGiocataInfo.pending = true;
        return;
    }
    // never override IN_MSGBOX / FADING_OUT ...: no animation, only the
    // message box
    animEndGiocataInfo_Reset(&g_animEndGiocataInfo);
    _stateAfter = eState::IN_GAME;
    _state = eState::IN_MSGBOX;
    showOkMsgBox(strMsg.c_str());
}

// Switches to ANIMATE_END_GIOCATA with the data set by animGiocataEnd().
void InvidoGfx::startAnimGiocataEnd() {
    g_animEndGiocataInfo.pending = false;
    // the scene after the mano end (table cleaned) is the background
    drawStaticScene();
    g_animEndGiocataInfo.flash = true;
    g_animEndGiocataInfo.startTicks = SDL_GetTicks();
    g_animEndGiocataInfo.lastFlashTicks = g_animEndGiocataInfo.startTicks;
    _state = eState::ANIMATE_END_GIOCATA;
}

// One frame of the giocata end animation. Returns true when the animation is
// over.
bool InvidoGfx::animGiocataEndStep() {
    LPanimEndGiocataInfo pInfo = &g_animEndGiocataInfo;
    Uint8 playerIx = pInfo->playerIx;
    bool bIsPata = pInfo->isPata;
    bool bFlash = pInfo->flash;
    SDL_Rect destWIN;
    SDL_Rect destLOS;
    int iCooYA = _playerNameBarY + 5;
    int iCooYB = _sceneTopY + 20;

    if (playerIx == PLAYER1) {
        destWIN.y = iCooYA;
        destLOS.y = iCooYB;
    } else {
        destWIN.y = iCooYB;
        destLOS.y = iCooYA;
    }

    for (int iManoNum = 0; iManoNum < NUM_CARDS_HAND; iManoNum++) {
        // this is the only value to be changed if leds are moved
        destWIN.x = 400 + 16 * iManoNum;
        destLOS.x = destWIN.x;

        if (bFlash) {
            // winner is  ON
            destWIN.w = _p_AnImages[IMG_LEDGREEN_ON]->w;
            destWIN.h = _p_AnImages[IMG_LEDGREEN_ON]->h;
            SDL_BlitSurface(_p_AnImages[IMG_LEDGREEN_ON], NULL, _p_Screen,
                            &destWIN);

        } else {
            // winner  off for flashing
            destWIN.w = _p_AnImages[IMG_LEDGREEN_OFF]->w;
            destWIN.h = _p_AnImages[IMG_LEDGREEN_OFF]->h;
            SDL_BlitSurface(_p_AnImages[IMG_LEDGREEN_OFF], NULL, _p_Screen,
                            &destWIN);
        }

        if (!bIsPata) {
            // loser is red, not flash
            destLOS.w = _p_AnImages[IMG_LED_REDON]->w;
            destLOS.h = _p_AnImages[IMG_LED_REDON]->h;
            SDL_BlitSurface(_p_AnImages[IMG_LED_REDON], NULL, _p_Screen,
                            &destLOS);
        } else {
            // giocata patada
            if (bFlash) {
                // players are  ON
                destLOS.w = _p_AnImages[IMG_LED_BLUEON]->w;
                destLOS.h = _p_AnImages[IMG_LED_BLUEON]->h;
                SDL_BlitSurface(_p_AnImages[IMG_LED_BLUEON], NULL, _p_Screen,
                                &destLOS);

                destWIN.w = _p_AnImages[IMG_LED_BLUEON]->w;
                destWIN.h = _p_AnImages[IMG_LED_BLUEON]->h;
                SDL_BlitSurface(_p_AnImages[IMG_LED_BLUEON], NULL, _p_Screen,
                                &destWIN);

            } else {
                // players also off
                destLOS.w = _p_AnImages[IMG_LEDGREEN_OFF]->w;
                destLOS.h = _p_AnImages[IMG_LEDGREEN_OFF]->h;
                SDL_BlitSurface(_p_AnImages[IMG_LEDGREEN_OFF], NULL, _p_Screen,
                                &destLOS);
            }
        }
    }
    updateTextureAsFlipScreen();

    Uint64 now = SDL_GetTicks();
    if (now - pInfo->lastFlashTicks > ANIM_END_GIOCATA_FLASH_MS) {
        pInfo->flash = !pInfo->flash;
        pInfo->lastFlashTicks = now;
    }
    return now - pInfo->startTicks >= ANIM_END_GIOCATA_DURATION_MS;
}

bool InvidoGfx::isInVictoryState() {
    return (_state == eState::IN_CARD_VICTORY ||
            _state == eState::START_VICTORY ||
            _state == eState::NEW_CARD_VICTORY);
}

void InvidoGfx::startVictoryAnimation(eState stateAfterVictory) {
    _stateAfterVictory = stateAfterVictory;
    _state = eState::START_VICTORY;
}

void InvidoGfx::endVictoryAnimation() {
    victoryInfo_Reset(&g_victoryInfo);
    _state = _stateAfterVictory;
    _stateAfterVictory = eState::IN_GAME;
    // restore the scene covered by the falling cards
    drawStaticScene();
}

LPErrInApp InvidoGfx::VictoryAnimationIterate() {
    if (!isInVictoryState()) {
        return ERR_UTIL::ErrorCreate(
            "[VictoryAnimation] called in wrong state");
    }
    LPvictoryInfo pVict = &g_victoryInfo;

    if (_state == eState::START_VICTORY) {
        TRACE("Victory animation - Start \n");
        victoryInfo_Reset(pVict);
        pVict->max_y = _p_Screen->h;
        drawStaticScene();
        _state = eState::NEW_CARD_VICTORY;
        return NULL;
    }

    if (_state == eState::NEW_CARD_VICTORY) {
        pVict->rotation = (int)SDL_rand(2);
        pVict->id = (int)SDL_rand(_deckType.GetNumCards());
        pVict->x = (int)SDL_rand(_p_Screen->w);
        pVict->y = (int)SDL_rand(_p_Screen->h / 2);

        if (pVict->rotation) {
            pVict->xspeed = -4;
        } else {
            pVict->xspeed = 4;
        }
        pVict->yspeed = 0;
        _state = eState::IN_CARD_VICTORY;
    }

    if (_state == eState::IN_CARD_VICTORY) {
        pVict->yspeed = pVict->yspeed + pVict->gravity;
        pVict->x += pVict->xspeed;
        pVict->y += pVict->yspeed;

        if (pVict->y + _p_DeckLoader->GetCardHeight() > pVict->max_y) {
            pVict->y = pVict->max_y - _p_DeckLoader->GetCardHeight();
            pVict->yspeed = int(-pVict->yspeed * pVict->bounce);
        }

        CardGfx cardGfx;
        LPErrInApp err = cardGfx.SetIdx(pVict->id, _deckType);
        if (err != NULL) {
            return err;
        }
        cardGfx.SetWidth(_p_DeckLoader->GetCardWidth());
        cardGfx.SetHeight(_p_DeckLoader->GetCardHeight());
        cardGfx.SetScaleFactor(_scaleFactor);
        cardGfx.SetDeckSurface(_p_DeckLoader->GetDeckSurface());
        cardGfx._x = pVict->x;
        cardGfx._y = pVict->y;
        err = cardGfx.DrawCardPac(_p_Screen);
        if (err != NULL) {
            return err;
        }
        updateTextureAsFlipScreen();

        if ((pVict->x + _p_DeckLoader->GetCardWidth() <= 0) ||
            (pVict->x >= _p_Screen->w)) {
            _state = eState::NEW_CARD_VICTORY;
        }
    }
    return NULL;
}

void InvidoGfx::showOkMsgBox(LPCSTR strText) {
    LPGameSettings pGameSettings = GameSettings::GetSettings();
    LPLanguages pLanguages = pGameSettings->GetLanguageMan();
    if (_p_MsgBox != NULL) {
        delete _p_MsgBox;
    }
    _p_MsgBox = new MesgBoxGfx();

    int offsetW = 100;
    int offsetH = 130;
    SDL_Rect rctBox;
    rctBox.w = _p_Screen->w - offsetW;
    rctBox.h = offsetH;
    rctBox.y = (_p_Screen->h - rctBox.h) / 2;
    rctBox.x = (_p_Screen->w - rctBox.w) / 2;

    _p_MsgBox->ChangeAlpha(150);
    _p_MsgBox->Initialize(&rctBox, _p_Screen, pGameSettings->GetFontDjvMedium(),
                          MesgBoxGfx::TY_MBOK, _fnUpdateScreen);

    SDL_Rect clipRect;
    SDL_GetSurfaceClipRect(_p_AlphaDisplay, &clipRect);
    SDL_FillSurfaceRect(
        _p_AlphaDisplay, &clipRect,
        SDL_MapRGB(SDL_GetPixelFormatDetails(_p_AlphaDisplay->format), NULL, 0,
                   0, 0));

    SDL_BlitSurface(_p_Screen, NULL, _p_AlphaDisplay, NULL);

    STRING strTextOk = pLanguages->GetStringId(Languages::ID_OK);
    _p_MsgBox->Show(_p_AlphaDisplay, strTextOk.c_str(), "", strText);
}

void InvidoGfx::showYesNoMsgBox(LPCSTR strText) {
    LPGameSettings pGameSettings = GameSettings::GetSettings();
    LPLanguages pLanguages = pGameSettings->GetLanguageMan();
    if (_p_MsgBox != NULL) {
        delete _p_MsgBox;
    }
    _p_MsgBox = new MesgBoxGfx();
    int offsetW = 100;
    int offsetH = 130;
    SDL_Rect rctBox;
    rctBox.w = _p_Screen->w - offsetW;
    rctBox.h = offsetH;
    rctBox.y = (_p_Screen->h - rctBox.h) / 2;
    rctBox.x = (_p_Screen->w - rctBox.w) / 2;

    _p_MsgBox->ChangeAlpha(150);
    _p_MsgBox->Initialize(&rctBox, _p_Screen, pGameSettings->GetFontDjvMedium(),
                          MesgBoxGfx::TY_MB_YES_NO, _fnUpdateScreen);
    SDL_Rect clipRect;
    SDL_GetSurfaceClipRect(_p_AlphaDisplay, &clipRect);
    SDL_FillSurfaceRect(
        _p_AlphaDisplay, &clipRect,
        SDL_MapRGB(SDL_GetPixelFormatDetails(_p_AlphaDisplay->format), NULL, 0,
                   0, 0));

    SDL_BlitSurface(_p_Screen, NULL, _p_AlphaDisplay, NULL);

    STRING strTextYes = pLanguages->GetStringId(Languages::ID_YES);
    STRING strTextNo = pLanguages->GetStringId(Languages::ID_NO);
    _p_MsgBox->Show(_p_AlphaDisplay, strTextYes.c_str(), strTextNo.c_str(),
                    strText);
}

void InvidoGfx::InitInvidoVsCPU() {
    enableOnlyCmdButtons(0);

    GameSettings* pGameSettings = GameSettings::GetSettings();

    Player player1;
    Player player2;
    player1.Init(this, PT_LOCAL, pGameSettings->PlayerName.c_str(), 0);
    player2.Init(NULL, PT_MACHINE, "Regina Invidu", 1);
    _playersOnTable.CleanUp();
    _playersOnTable = PlayersOnTable();
    _playersOnTable.AddPlayer(player1);
    _playersOnTable.AddPlayer(player2);
    _mazzo = Mazzo();
    _mazzo.Init();

    if (_p_InvidoCore) {
        delete _p_InvidoCore;
    }
    _p_InvidoCore = new InvidoCore();
    _p_InvidoCore->SetRecordingLocation(pGameSettings->SettingsDir,
                                        pGameSettings->GameName);
    _p_InvidoCore->Init(&_playersOnTable, &_mazzo);

    _p_MatchStateWithScore = _p_InvidoCore->GetMatchStateWithScoreInstance();

    TRACE_DEBUG("Partita tra %s e %s", player1.GetName().c_str(),
                player2.GetName().c_str());

    _isMatchTerminated = false;
}

LPErrInApp InvidoGfx::Show() {
    // Mix_ChannelFinished(fnEffectTer);
    createRegionsInit();
    InitInvidoVsCPU();
    _p_InvidoCore->NewMatch();
    _state = eState::READY_TO_START;

    std::string strTextTmp;
    TRACE_DEBUG("Inizio partita loop \n");

    return NULL;
}

LPErrInApp InvidoGfx::handleGameLoopMouseDownEvent(SDL_Event* pEvent,
                                                   const SDL_Point& targetPos) {
    if (pEvent->button.button == SDL_BUTTON_LEFT) {
        // a single click only arms the drag, a double click plays the card
        pointerDownOnCards(targetPos, pEvent->button.clicks >= 2);
    } else if (pEvent->button.button == SDL_BUTTON_RIGHT) {
        // right click plays the card like a double click
        pointerDownOnCards(targetPos, true);
    }
    return NULL;
}

#if HASTOUCH
void InvidoGfx::handleGameLoopFingerDownEvent(SDL_Event* pEvent) {
    SDL_Point pt;
    GameSettings::GetSettings()->GetTouchPoint(pEvent->tfinger, &pt);
    Uint64 now = SDL_GetTicks();
    int cardIx = playerCardIxOnPoint(pt);
    bool isDoubleTap = (cardIx >= 0 && cardIx == _lastTapCardIx &&
                        now < _lastTapTimestamp + DOUBLE_TAP_MS);
    if (isDoubleTap) {
        // a third tap starts a new sequence
        _lastTapTimestamp = 0;
        _lastTapCardIx = -1;
    } else {
        _lastTapTimestamp = now;
        _lastTapCardIx = cardIx;
    }
    pointerDownOnCards(pt, isDoubleTap);
}

void InvidoGfx::handleGameLoopFingerMotionEvent(SDL_Event* pEvent) {
    SDL_Point pt;
    GameSettings::GetSettings()->GetTouchPoint(pEvent->tfinger, &pt);
    pointerMoveOnCards(pt);
}

void InvidoGfx::handleGameLoopFingerUpEvent(SDL_Event* pEvent) {
    pointerUpOnCards();
}
#endif

int InvidoGfx::playerCardIxOnPoint(const SDL_Point& pt) {
    for (int i = 0; i < _regionPlayerCardsGfx.Size(); i++) {
        CardGfx* pCard = _regionPlayerCardsGfx.Item(i);
        if (pCard->MouseInCard(pt.x, pt.y)) {
            return i;
        }
    }
    return -1;
}

bool InvidoGfx::canDragPlayerCard(int cardIx) {
    if (_state != eState::IN_GAME || !_isPlayerCanPlay) {
        return false;
    }
    if (cardIx < 0 || cardIx >= _regionPlayerCardsGfx.Size()) {
        return false;
    }
    CardGfx* pCard = _regionPlayerCardsGfx.Item(cardIx);
    return pCard != NULL && pCard->State == CardGfx::CSW_ST_VISIBLE;
}

void InvidoGfx::pointerDownOnCards(const SDL_Point& pt, bool isDoubleClick) {
    if (_isDragging) {
        return;  // wait for the drop
    }
    _dragCardIx = -1;
    int cardIx = playerCardIxOnPoint(pt);
    if (cardIx < 0) {
        return;
    }
    if (isDoubleClick) {
        clickOnPlayerCard(cardIx);
        return;
    }
    if (!canDragPlayerCard(cardIx)) {
        return;
    }
    CardGfx* pCard = _regionPlayerCardsGfx.Item(cardIx);
    _dragCardIx = cardIx;
    _dragStartPt = pt;
    _dragGrabOffset.x = pt.x - pCard->X();
    _dragGrabOffset.y = pt.y - pCard->Y();
}

void InvidoGfx::pointerMoveOnCards(const SDL_Point& pt) {
    if (_dragCardIx < 0) {
        return;
    }
    if (!_isDragging) {
        if (SDL_abs(pt.x - _dragStartPt.x) < DRAG_START_THRESHOLD &&
            SDL_abs(pt.y - _dragStartPt.y) < DRAG_START_THRESHOLD) {
            return;  // still a click
        }
        if (!canDragPlayerCard(_dragCardIx)) {
            _dragCardIx = -1;
            return;
        }
        startDrag();
        if (!_isDragging) {
            return;
        }
    }
    _dragCardGfx.SetCardLoc(pt.x - _dragGrabOffset.x,
                            pt.y - _dragGrabOffset.y);
    drawDragCard();
}

void InvidoGfx::startDrag() {
    CardGfx* pCard = _regionPlayerCardsGfx.Item(_dragCardIx);
    _dragCardGfx.Copy(pCard);
    LPErrInApp err = _dragCardGfx.SetIdx(pCard->Index(), _deckType);
    if (err != NULL) {
        TRACE_DEBUG("startDrag: %s\n", err->ErrorText.c_str());
        _dragCardIx = -1;
        return;
    }
    _dragCardGfx.State = CardGfx::CSW_ST_VISIBLE;

    if (_p_ScreenBackbufferDrag != NULL &&
        (_p_ScreenBackbufferDrag->w != _p_Screen->w ||
         _p_ScreenBackbufferDrag->h != _p_Screen->h ||
         _p_ScreenBackbufferDrag->format != _p_Screen->format)) {
        SDL_DestroySurface(_p_ScreenBackbufferDrag);
        _p_ScreenBackbufferDrag = NULL;
    }
    if (_p_ScreenBackbufferDrag == NULL) {
        _p_ScreenBackbufferDrag =
            SDL_CreateSurface(_p_Screen->w, _p_Screen->h, _p_Screen->format);
        if (_p_ScreenBackbufferDrag == NULL) {
            TRACE_DEBUG("startDrag: cannot create back buffer: %s\n",
                        SDL_GetError());
            _dragCardIx = -1;
            return;
        }
    }

    TRACE_DEBUG("start drag card %s\n", pCard->Name());
    // the card leaves the hand while it is dragged
    pCard->State = CardGfx::CSW_ST_INVISIBLE;
    _isDragging = true;
#if HASMOUSE
    // keep receiving the button up also outside the window
    SDL_CaptureMouse(true);
#endif
    // draws the scene into the back buffer and the dragged card on top
    drawStaticScene();
}

void InvidoGfx::drawDragCard() {
    if (_p_ScreenBackbufferDrag != NULL) {
        SDL_BlitSurface(_p_ScreenBackbufferDrag, NULL, _p_Screen, NULL);
    }
    _dragCardGfx.DrawCardPac(_p_Screen);
    updateTextureAsFlipScreen();
}

// Ends the drag without any action and puts the card back in the hand.
void InvidoGfx::cancelDrag() {
    bool wasDragging = _isDragging;
    if (_isDragging) {
        if (_dragCardIx >= 0 && _dragCardIx < _regionPlayerCardsGfx.Size()) {
            CardGfx* pCard = _regionPlayerCardsGfx.Item(_dragCardIx);
            if (pCard->State == CardGfx::CSW_ST_INVISIBLE) {
                pCard->State = CardGfx::CSW_ST_VISIBLE;
            }
        }
#if HASMOUSE
        SDL_CaptureMouse(false);
#endif
    }
    _isDragging = false;
    _dragCardIx = -1;
    if (wasDragging) {
        drawStaticScene();
    }
}

static int rectOverlapArea(const SDL_Rect& r1, const SDL_Rect& r2) {
    SDL_Rect rcRes;
    if (!SDL_GetRectIntersection(&r1, &r2, &rcRes)) {
        return 0;
    }
    return rcRes.w * rcRes.h;
}

InvidoGfx::eDropTarget InvidoGfx::findDropTarget() {
    int w = _dragCardGfx.Width();
    int h = _dragCardGfx.Height();
    SDL_Rect rcDrag = {_dragCardGfx.X(), _dragCardGfx.Y(), w, h};
    // the table holds the played cards side by side, also when it is empty
    SDL_Rect rcTable = {
        _regionTableCardsGfx.X(), _regionTableCardsGfx.Y(),
        w + (NUM_CARDS_PLAYED - 1) * _regionTableCardsGfx.GetxOffset(), h};
    SDL_Rect rcDeck = {_regionDeckRemainCardsGfx.X(),
                       _regionDeckRemainCardsGfx.Y(), w, h};
    for (int i = 0; i < _regionDeckRemainCardsGfx.Size(); i++) {
        CardGfx* pCard = _regionDeckRemainCardsGfx.Item(i);
        SDL_Rect rcCard = {pCard->X(), pCard->Y(), w, h};
        SDL_GetRectUnion(&rcDeck, &rcCard, &rcDeck);
    }

    int areaTable = rectOverlapArea(rcDrag, rcTable);
    int areaDeck = rectOverlapArea(rcDrag, rcDeck);
    // at least a quarter of the card must cover the target
    int minArea = (w * h) / 4;
    if (areaTable >= areaDeck && areaTable >= minArea) {
        return DROP_TABLE;
    }
    if (areaDeck > areaTable && areaDeck >= minArea) {
        return DROP_DECK;
    }
    return DROP_NONE;
}

void InvidoGfx::pointerUpOnCards() {
    if (_dragCardIx < 0) {
        return;
    }
    int cardIx = _dragCardIx;
    if (!_isDragging) {
        // a simple click does nothing
        _dragCardIx = -1;
        return;
    }
    eDropTarget dropTarget = findDropTarget();
    TRACE_DEBUG("drop card %d on target %d\n", cardIx, dropTarget);

    // put the card back in the hand without redrawing: when the core accepts
    // it, the played card callbacks redraw the scene
    CardGfx* pCard = _regionPlayerCardsGfx.Item(cardIx);
    if (pCard->State == CardGfx::CSW_ST_INVISIBLE) {
        pCard->State = CardGfx::CSW_ST_VISIBLE;
    }
    _isDragging = false;
    _dragCardIx = -1;
#if HASMOUSE
    SDL_CaptureMouse(false);
#endif

    if (dropTarget == DROP_TABLE) {
        clickOnPlayerCard(cardIx);
    } else if (dropTarget == DROP_DECK) {
        vadoDentro(cardIx);
    }
    if (cardIx < _regionPlayerCardsGfx.Size() &&
        _regionPlayerCardsGfx.Item(cardIx)->State ==
            CardGfx::CSW_ST_VISIBLE) {
        // no drop target or move refused: the card is back in the hand
        drawStaticScene();
    }
}

void InvidoGfx::clickOnPlayerCard(int iIndex) {
    TRACE_DEBUG("card clicked %d\n", iIndex);
    if (_state == eState::DELAY_ACTION ||
        _state == eState::ANIMATE_BEGIN_GIOCATA ||
        _state == eState::ANIMATE_END_MANO ||
        _state == eState::ANIMATE_END_GIOCATA) {
        TRACE_DEBUG("card click ignored during delay\n");
        return;
    }
    CardGfx* pCard = _regionPlayerCardsGfx.Item(iIndex);
    if (_isPlayerCanPlay && pCard &&
        (pCard->State == CardGfx::CSW_ST_VISIBLE)) {
        CardSpec card;
        card.SetCardIndex(pCard->Index());
        if (_p_CoreGame && _p_CoreGame->PlayCard(_playerGuiIndex, card)) {
            _isPlayerCanPlay = false;
        }
    }
}

void InvidoGfx::vadoDentro(int cardIx) {
    TRACE_DEBUG("Card vado dentro %d\n", cardIx);
    if (_state == eState::DELAY_ACTION ||
        _state == eState::ANIMATE_BEGIN_GIOCATA ||
        _state == eState::ANIMATE_END_MANO ||
        _state == eState::ANIMATE_END_GIOCATA) {
        TRACE_DEBUG("vado dentro ignored during delay\n");
        return;
    }
    CardGfx* pCard = _regionPlayerCardsGfx.Item(cardIx);
    if (_isPlayerCanPlay && pCard &&
        (pCard->State == CardGfx::CSW_ST_VISIBLE)) {
        // set before the call: the core notifies ALG_PlayerHasVadoDentro
        // synchronously
        _cardVadoDentroIndex = cardIx;
        CardSpec card;
        card.SetCardIndex(pCard->Index());
        if (_p_CoreGame && _p_CoreGame->VaDentro(_playerGuiIndex, card)) {
            _isPlayerCanPlay = false;
        } else {
            _cardVadoDentroIndex = -1;
        }
    }
}

void InvidoGfx::drawVadoDentroCard(CardGfx* pCard) {
    pCard->State = CardGfx::CSW_ST_SYMBOL;
    drawStaticScene();
}

bool InvidoGfx::moveCardToTable(CardRegionGfx& cardRegion, int cardIndex) {
    if (_regionTableCardsGfx.Size() >= NUM_CARDS_PLAYED) {
        SDL_assert(0);
        return false;
    }

    if (cardIndex < 0 || cardIndex >= cardRegion.Size()) {
        SDL_assert(0);
        return false;
    }

    CardGfx* pPlayedCard = cardRegion.Item(cardIndex);
    if (pPlayedCard == NULL) {
        SDL_assert(0);
        return false;
    }

    // The card stays in the hand as a symbol placeholder; the table gets its
    // own copy (each region owns and deletes its cards).
    CardGfx* pTableCard = new CardGfx();
    pTableCard->Copy(pPlayedCard);
    LPErrInApp err = pTableCard->SetIdx(pPlayedCard->Index(), _deckType);
    if (err != NULL) {
        delete pTableCard;
        SDL_assert(0);
        return false;
    }
    pTableCard->State = CardGfx::CSW_ST_VISIBLE;
    pPlayedCard->State = CardGfx::CSW_ST_SYMBOL;

    _regionTableCardsGfx.PushCard(pTableCard);
    _regionTableCardsGfx.InitCardCoords();
    drawStaticScene();
    return true;
}

void InvidoGfx::handleGameLoopMouseMoveEvent(SDL_Event* pEvent,
                                             const SDL_Point& targetPos) {
    pointerMoveOnCards(targetPos);
    if (_isDragging) {
        return;  // the dragged card owns the screen updates
    }
    bool statusChanged = false;
    for (int i = 0; i < NUMOFBUTTON; i++) {
        statusChanged =
            _p_btArrayCmd[i]->MouseMove(pEvent, targetPos) || statusChanged;
    }
    statusChanged = _p_BtQuit->MouseMove(pEvent, targetPos) || statusChanged;
    statusChanged = _p_BtNewGame->MouseMove(pEvent, targetPos) || statusChanged;
    statusChanged =
        _p_BtToggleFullscreen->MouseMove(pEvent, targetPos) || statusChanged;
    if (statusChanged) {
        drawStaticScene();
    }
}

LPErrInApp InvidoGfx::handleGameLoopMouseUpEvent(SDL_Event* pEvent,
                                                 const SDL_Point& targetPos) {
    for (int i = 0; i < NUMOFBUTTON; i++) {
        _p_btArrayCmd[i]->MouseUp(pEvent, targetPos);
    }
    _p_BtQuit->MouseUp(pEvent, targetPos);
    _p_BtNewGame->MouseUp(pEvent, targetPos);
    _p_BtToggleFullscreen->MouseUp(pEvent, targetPos);
    if (pEvent->button.button == SDL_BUTTON_LEFT) {
        pointerUpOnCards();
    }
    return NULL;
}

void InvidoGfx::showPlayerMarkup(Uint8 playerIx) {
    SDL_Rect dest;
    CardRegionGfx* pCardRegion;
    if (playerIx == PLAYER1) {
        pCardRegion = &_regionPlayerCardsGfx;
    } else if (playerIx == PLAYER2) {
        pCardRegion = &_regionOpponentCardsGfx;
    } else {
        SDL_assert(0);
        return;
    }
    dest.w = _p_AnImages[IMG_TOCCA_PLAYER]->w;
    dest.h = _p_AnImages[IMG_TOCCA_PLAYER]->h;

    int stackHeight = pCardRegion->GetStackHeight();
    int lastCardRight;
    if (pCardRegion->Size() > 0) {
        CardGfx* pLastCard = pCardRegion->Item(pCardRegion->Size() - 1);
        lastCardRight = pLastCard->X() + pLastCard->Width();
    } else {
        const float scaleFactor = pCardRegion->GetScaleFactor();
        int cardWidth = _p_DeckLoader->GetCardWidth();
        stackHeight = _p_DeckLoader->GetCardHeight();
        if (scaleFactor > 0.0f) {
            cardWidth = static_cast<int>(cardWidth * scaleFactor);
            stackHeight = static_cast<int>(stackHeight * scaleFactor);
        }
        lastCardRight = pCardRegion->X() +
                        (NUM_CARDS_HAND - 1) * pCardRegion->GetxOffset() +
                        cardWidth;
    }

    dest.x = lastCardRight + 30;
    dest.y = pCardRegion->Y() + (stackHeight - dest.h) / 2;
    SDL_BlitSurface(_p_AnImages[IMG_TOCCA_PLAYER], NULL, _p_Screen, &dest);
}

void InvidoGfx::showPointsPlayer(Uint8 playerIx, VCT_INT& vct_Points,
                                 int iX_grid, int iY_start) {
    int iCurr_Y;
    SDL_Rect dest;
    int iInitial_X1 = iX_grid + 10;
    int iInitial_X2 = iInitial_X1 + 120;
    if (playerIx == PLAYER1) {
        dest.x = iInitial_X1;
    } else {
        dest.x = iInitial_X2;
    }
    int iInitial_X = dest.x;
    iCurr_Y = iY_start;

    int iNumPoints = (int)vct_Points.size();
    int iCaneliOnLine = 0;
    int iEggOnLine = 0;
    int iY_NextCanela = iCurr_Y;
    int iY_NextEgg = iCurr_Y;
    int iCanelaInterl = 12;
    int iX_NextEgg = iInitial_X;
    for (int i = 0; i < iNumPoints; i++) {
        int iCurrPoint = vct_Points[i];
        if (iCurrPoint == 1) {
            dest.x = iInitial_X;
            iCaneliOnLine++;
            // draw canela
            if (iCaneliOnLine == 1) {
                if (iY_NextCanela <= iY_NextEgg) {
                    if (iEggOnLine == 0) {
                        iY_NextCanela = iY_NextEgg;
                    } else {
                        iY_NextCanela =
                            iY_NextEgg + _p_AnImages[IMG_UOVO]->h + 3;
                    }
                }

                dest.y = iY_NextCanela;
                dest.w = _p_AnImages[IMG_CANELA]->w;
                dest.h = _p_AnImages[IMG_CANELA]->h;
                SDL_BlitSurface(_p_AnImages[IMG_CANELA], NULL, _p_Screen,
                                &dest);

                iY_NextCanela += iCanelaInterl;
            } else if (iCaneliOnLine == 2) {
                dest.y = iY_NextCanela;
                dest.w = _p_AnImages[IMG_CANELA]->w;
                dest.h = _p_AnImages[IMG_CANELA]->h;
                SDL_BlitSurface(_p_AnImages[IMG_CANELA], NULL, _p_Screen,
                                &dest);

                iY_NextCanela -= iCanelaInterl;
            } else if (iCaneliOnLine == 3) {
                dest.y = iY_NextCanela;
                dest.w = _p_AnImages[IMG_CANELA_OBL]->w;
                dest.h = _p_AnImages[IMG_CANELA_OBL]->h;
                SDL_BlitSurface(_p_AnImages[IMG_CANELA_OBL], NULL, _p_Screen,
                                &dest);
                // always move below the completed bundle; with a half-filled
                // egg line, also stay below that line (never overlap)
                int iBelowBundle = iY_NextCanela + dest.h + 3;
                if (iEggOnLine == 1) {
                    int iBelowEgg =
                        iY_NextEgg + _p_AnImages[IMG_UOVO]->h + 3;
                    iY_NextCanela = std::max(iBelowBundle, iBelowEgg);
                } else {
                    iY_NextCanela = iBelowBundle;
                }
                iCaneliOnLine = 0;
            } else {
                SDL_assert(0);
            }
        } else if (iCurrPoint == 3) {
            // draw egg
            iEggOnLine++;
            if (iEggOnLine <= 1) {
                // first egg on the line
                if (iCaneliOnLine == 0) {
                    if (iY_NextEgg < iY_NextCanela) {
                        iY_NextEgg = iY_NextCanela;
                    }
                } else if (iCaneliOnLine == 1) {
                    int iPossY =
                        iY_NextCanela + _p_AnImages[IMG_CANELA_OBL]->h + 3;
                    if (iY_NextEgg < iPossY) {
                        iY_NextEgg = iPossY;
                    }
                } else {
                    // 2 caneli drawn
                    int iPossY =
                        iY_NextCanela + _p_AnImages[IMG_CANELA_OBL]->h + 3;
                    if (iY_NextEgg < iPossY) {
                        iY_NextEgg = iPossY;
                    }
                }
                dest.y = iY_NextEgg;
                dest.x = iInitial_X;
                iX_NextEgg += 40;

            } else if (iEggOnLine <= 2) {
                // second egg
                iEggOnLine = 0;
                dest.y = iY_NextEgg;
                dest.x = iX_NextEgg;
                iY_NextEgg += _p_AnImages[IMG_UOVO]->h + 3;
                iX_NextEgg = iInitial_X;
            }
            dest.w = _p_AnImages[IMG_UOVO]->w;
            dest.h = _p_AnImages[IMG_UOVO]->h;
            SDL_BlitSurface(_p_AnImages[IMG_UOVO], NULL, _p_Screen, &dest);
        } else {
            SDL_assert(0);
        }
    }
}

void InvidoGfx::showManoScore(bool bIsPlayed, Uint8 playerIx, bool bIsPata,
                              int iManoNum) {
    SDL_Rect dest;
    SDL_Rect destOff;
    dest.x = 400 + 16 * iManoNum;
    destOff.x = dest.x;
    int iCooYA = _playerNameBarY + 5;
    int iCooYB = _sceneTopY + 20;

    if (playerIx == PLAYER1 || !bIsPlayed || bIsPata) {
        dest.y = iCooYA;
        destOff.y = iCooYB;
    } else if (playerIx == PLAYER2) {
        dest.y = iCooYB;
        destOff.y = iCooYA;
    } else {
        SDL_assert(0);
    }
    if (bIsPlayed) {
        // winner is ON
        dest.w = _p_AnImages[IMG_LEDGREEN_ON]->w;
        dest.h = _p_AnImages[IMG_LEDGREEN_ON]->h;
        SDL_BlitSurface(_p_AnImages[IMG_LEDGREEN_ON], NULL, _p_Screen, &dest);
        if (bIsPata) {
            // patada, both blue
            destOff.w = _p_AnImages[IMG_LED_BLUEON]->w;
            destOff.h = _p_AnImages[IMG_LED_BLUEON]->h;
            SDL_BlitSurface(_p_AnImages[IMG_LED_BLUEON], NULL, _p_Screen,
                            &destOff);

            dest.w = _p_AnImages[IMG_LED_BLUEON]->w;
            dest.h = _p_AnImages[IMG_LED_BLUEON]->h;
            SDL_BlitSurface(_p_AnImages[IMG_LED_BLUEON], NULL, _p_Screen,
                            &dest);
        } else {
            // loser is red
            destOff.w = _p_AnImages[IMG_LED_REDON]->w;
            destOff.h = _p_AnImages[IMG_LED_REDON]->h;
            SDL_BlitSurface(_p_AnImages[IMG_LED_REDON], NULL, _p_Screen,
                            &destOff);
        }
    } else {
        // mano was not played (both off)
        dest.w = _p_AnImages[IMG_LEDGREEN_OFF]->w;
        dest.h = _p_AnImages[IMG_LEDGREEN_OFF]->h;
        SDL_BlitSurface(_p_AnImages[IMG_LEDGREEN_OFF], NULL, _p_Screen, &dest);
        destOff.w = _p_AnImages[IMG_LEDGREEN_OFF]->w;
        destOff.h = _p_AnImages[IMG_LEDGREEN_OFF]->h;
        SDL_BlitSurface(_p_AnImages[IMG_LEDGREEN_OFF], NULL, _p_Screen,
                        &destOff);
    }
}

void InvidoGfx::guiPlayerTurn(int iPlayer) {
    SDL_assert(_p_MatchStateWithScore);
    _isPlayerCanPlay = true;

    _playerThatHaveMarkup = iPlayer;

    // update the screen
    drawStaticScene();

    Player* pPlayer = _p_InvidoCore->GetPlayer(iPlayer);

    if (GameSettings::GetSettings()
            ->MusicEnabled) {  // Verify if this is the right field for
                               // verbosity/logging
        TRACE_DEBUG("Player che deve giocare %d: %s\n", iPlayer,
                    pPlayer->GetName().c_str());
    }
}

void InvidoGfx::showCurrentScore() {
    LPGameSettings pGameSettings = GameSettings::GetSettings();
    Languages* pLangMgr = pGameSettings->GetLanguageMan();
    // mano score
    for (int iManoNum = 0; iManoNum < NUM_CARDS_HAND; iManoNum++) {
        bool bIsPata;
        bool bIsPlayed;
        Uint8 playerIx;
        _p_MatchStateWithScore->GetManoInfo(iManoNum, &playerIx, &bIsPlayed,
                                            &bIsPata);
        showManoScore(bIsPlayed, playerIx, bIsPata, iManoNum);
    }

    // grid, anchored to the right border of the screen
    int iBackOff = 10;
    int iRightMargin = 50;
    int iGridWidth = 240;
    int iX_end = _p_Screen->w - iRightMargin - iBackOff / 2;
    int iX1 = iX_end - iGridWidth;
    int iX_vertical = iX1 + (iX_end - iX1) / 2;
    int iLineHeight = TTF_GetFontHeight(_p_FontText);

    // the whole panel (grid and bottom rows) is centered vertically between
    // the two player name bars, see renderPlayerName()
    const int iGridHeight = 300;
    int iPanelHeight =
        iGridHeight + 10 + 2 * (iLineHeight + 4) + iBackOff;
    int iY_opponentBarEnd = _sceneTopY + 17 + 25;
    int iY_panel = iY_opponentBarEnd +
                   (_playerNameBarY - iY_opponentBarEnd - iPanelHeight) / 2;
    int iY1 = iY_panel + iBackOff / 2;
    int iY_oriz = iY1 + 30;
    int iY_end = iY1 + iGridHeight;

    // bottom rows: player points, then the current giocata score (posta)
    int iY_posPlayerPoints = iY_end + 10;
    int iY_posCurrScore = iY_posPlayerPoints + iLineHeight + 4;
    int iY_backEnd = iY_posCurrScore + iLineHeight + 4;

    // score background
    GFX_UTIL::DrawStaticSpriteEx(_p_Screen, 0, 0, iX_end - iX1 + iBackOff,
                                 iY_backEnd - iY1 + iBackOff / 2,
                                 iX1 - iBackOff / 2, iY1 - iBackOff / 2,
                                 _p_Surf_Bar);

    SDL_Rect dest;

    // vertical line
    int i;
    for (i = iY1; i < iY_end; i += _p_AnImages[IMG_VERTICAL]->h) {
        dest.x = iX_vertical - 2;
        dest.y = i;
        dest.w = _p_AnImages[IMG_VERTICAL]->w;
        dest.h = _p_AnImages[IMG_VERTICAL]->h;

        SDL_BlitSurface(_p_AnImages[IMG_VERTICAL], NULL, _p_Screen, &dest);
    }
    // horizontal
    dest.w = _p_AnImages[IMG_HORIZONTAL]->w;
    dest.h = _p_AnImages[IMG_HORIZONTAL]->h;
    for (i = iX1; i < iX_end; i += _p_AnImages[IMG_HORIZONTAL]->w) {
        dest.x = i;
        dest.y = iY_oriz;

        SDL_BlitSurface(_p_AnImages[IMG_HORIZONTAL], NULL, _p_Screen, &dest);
    }

    // name on grid - player 1
    Player* pPlayer = _p_InvidoCore->GetPlayer(PLAYER1);
    STRING strTmp = pPlayer->GetName();
    int iLenName = (int)strTmp.length();
    GFX_UTIL::DrawString(_p_Screen, pPlayer->GetName().c_str(),
                         iX_vertical - (9 * iLenName), iY1,
                         GFX_UTIL_COLOR::White, _p_FontText);
    // player 2
    pPlayer = _p_InvidoCore->GetPlayer(PLAYER2);
    GFX_UTIL::DrawString(_p_Screen, pPlayer->GetName().c_str(),
                         iX_vertical + 10, iY1, GFX_UTIL_COLOR::White,
                         _p_FontText);

    char buffTmp[256];
    int tx, ty;

    // player points as integer: player 1 in the left column, player 2 in the
    // right column
    int iColWidth = iX_vertical - iX1;
    for (Uint8 j = 0; j < NUM_PLAY_INVIDO_2; j++) {
        snprintf(buffTmp, sizeof(buffTmp), "%d",
                 _p_MatchStateWithScore->GetPointsPlayer(j));
        TTF_GetStringSize(_p_FontText, buffTmp, 0, &tx, &ty);
        int iX_colStart = (j == PLAYER1) ? iX1 : iX_vertical;
        GFX_UTIL::DrawString(_p_Screen, buffTmp,
                             iX_colStart + (iColWidth - tx) / 2,
                             iY_posPlayerPoints, GFX_UTIL_COLOR::White,
                             _p_FontText);
    }

    // current giocata score, e.g. "Posta: Canela (1 punto)"
    eGiocataScoreState eCurrScore = _p_MatchStateWithScore->GetCurrScore();
    STRING lpsNamePoints = _MapPunti[eCurrScore];
    if (eCurrScore == SC_TRASMASNOEF) {
        // short name, same as the button caption
        lpsNamePoints = pLangMgr->GetStringId(Languages::ID_S_BT_TRASMASNOEF);
    }
    int iScoreValue = (int)eCurrScore;
    if (_p_MatchStateWithScore->IsGiocataMonte()) {
        lpsNamePoints = pLangMgr->GetStringId(Languages::ID_S_AMONTE).c_str();
        iScoreValue = 0;
    }
    if (iScoreValue > 0) {
        Languages::eStringID idUnit = (iScoreValue == 1)
                                          ? Languages::ID_INV_PUNTO
                                          : Languages::ID_INV_PUNTI;
        snprintf(buffTmp, sizeof(buffTmp), "%s: %s (%d %s)",
                 pLangMgr->GetStringId(Languages::ID_INV_POSTA).c_str(),
                 lpsNamePoints.c_str(), iScoreValue,
                 pLangMgr->GetStringId(idUnit).c_str());
    } else {
        snprintf(buffTmp, sizeof(buffTmp), "%s: %s",
                 pLangMgr->GetStringId(Languages::ID_INV_POSTA).c_str(),
                 lpsNamePoints.c_str());
    }
    TTF_GetStringSize(_p_FontText, buffTmp, 0, &tx, &ty);
    int iX_posCurrScore = iX_vertical - tx / 2;
    GFX_UTIL::DrawString(_p_Screen, buffTmp, iX_posCurrScore, iY_posCurrScore,
                         GFX_UTIL_COLOR::White, _p_FontText);

    // player score
    int iNumGiocate = _p_MatchStateWithScore->GetNumGiocateInCurrMatch();
    VCT_INT vct_Point_pl1;
    for (int j = 0; j < NUM_PLAY_INVIDO_2; j++) {
        vct_Point_pl1.clear();
        for (int iNumGio = 0; iNumGio < iNumGiocate; iNumGio++) {
            GiocataInfo GioInfo;
            _p_MatchStateWithScore->GetGiocataInfo(iNumGio, &GioInfo);

            if (GioInfo._score > 0) {
                if (GioInfo._playerIndex == j) {
                    if (GioInfo._score == SC_TRASMAS) {
                        vct_Point_pl1.push_back(3);
                        vct_Point_pl1.push_back(3);
                    } else if (GioInfo._score == SC_TRASMASNOEF) {
                        vct_Point_pl1.push_back(3);
                        vct_Point_pl1.push_back(3);
                        vct_Point_pl1.push_back(3);
                    } else if (GioInfo._score == SC_FUERAJEUQ) {
                        vct_Point_pl1.push_back(3);
                        vct_Point_pl1.push_back(3);
                        vct_Point_pl1.push_back(3);
                        vct_Point_pl1.push_back(3);
                    } else if (GioInfo._score == SC_PARTIDA) {
                        vct_Point_pl1.push_back(3);
                        vct_Point_pl1.push_back(3);
                        vct_Point_pl1.push_back(3);
                        vct_Point_pl1.push_back(3);
                        vct_Point_pl1.push_back(3);
                        vct_Point_pl1.push_back(3);
                        vct_Point_pl1.push_back(3);
                        vct_Point_pl1.push_back(3);
                    } else {
                        vct_Point_pl1.push_back(GioInfo._score);
                    }
                }
            }
        }
        showPointsPlayer(j, vct_Point_pl1, iX1, iY_oriz + 5);
    }
}

void InvidoGfx::enableCmds() {
    VCT_COMMANDS vct_cmd;
    SDL_assert(_p_InvidoCore);
    _p_InvidoCore->GetAdmittedCommands(vct_cmd, _playerGuiIndex);

    // reset button to default strings
    size_t iNumCmd = vct_cmd.size();
    enableOnlyCmdButtons(iNumCmd);

    for (size_t i = 0; i < iNumCmd; i++) {
        // set the command with the new command
        eSayPlayer eSay = vct_cmd[i];
        STRING strTmp = _Map_bt_Say[eSay];
        setCmdButton(i, eSay, strTmp.c_str());
    }

    drawStaticScene();
}

void InvidoGfx::enableOnlyCmdButtons(size_t iNumButt) {
    int i, j;
    for (i = 0; i < (int)iNumButt; i++) {
        // enable buttons with commands
        _p_btArrayCmd[i]->Enable(true);
        _p_btArrayCmd[i]->SetVisibleState(ButtonGfx::VISIBLE);
    }
    for (j = i; j < NUMOFBUTTON; j++) {
        // the rest of buttons are disabled
        _p_btArrayCmd[j]->Enable(false);
        _p_btArrayCmd[j]->SetVisibleState(ButtonGfx::INVISIBLE);
        _p_btArrayCmd[j]->SetButtonText("-");
        _p_btArrayCmd[j]->DrawButton(_p_Screen);
    }
}

void InvidoGfx::setCmdButton(size_t iButtonIndex, eSayPlayer eSay,
                             LPCSTR strCaption) {
    if (iButtonIndex >= 0 && iButtonIndex < NUMOFBUTTON) {
        _p_btArrayCmd[iButtonIndex]->SetButtonText(strCaption);
        _CmdDet[iButtonIndex] = eSay;
        _p_btArrayCmd[iButtonIndex]->DrawButton(_p_Screen);
    } else {
        SDL_assert(0);
    }
}

void InvidoGfx::ButCmdClicked(int iButID) {
    if (_state == eState::DELAY_ACTION ||
        _state == eState::ANIMATE_BEGIN_GIOCATA ||
        _state == eState::ANIMATE_END_MANO ||
        _state == eState::ANIMATE_END_GIOCATA) {
        TRACE_DEBUG("command button ignored during delay\n");
        return;
    }
    if (iButID >= 0 && iButID < NUMOFBUTTON) {
        // first 6 ids are say commands buttons
        eSayPlayer eSay = _CmdDet[iButID];
        if (_p_InvidoCore->Say(_playerGuiIndex, eSay)) {
            // said something admitted: the buttons are already hidden by
            // ALG_PlayerHasSaid()
            // play what i say (echo mode) and wait until it is over
            int soundChannel = -1;
            if (GameSettings::GetSettings()->MusicEnabled) {
                int iMusId = _Map_id_EchoSay[eSay];
                soundChannel = _p_MusicMgr->PlayEffectOnChannel(iMusId);
            }
            if (eSay == eSayPlayer::SP_CHIAMADIPIU) {
                // not a pending question: no response is coming, so restore
                // the commands when the echo is over
                startDelay(200, soundChannel, [this]() -> LPErrInApp {
                    enableCmds();
                    return NULL;
                });
            } else {
                startDelay(200, soundChannel);
            }
        }
    }
}

// ***************************************************
//********  interface invido core  callback **********
// ***************************************************

void InvidoGfx::ALG_Play() {
    guiPlayerTurn(_playerGuiIndex);
    enableCmds();
}

LPErrInApp InvidoGfx::ALG_HaveToRespond() {
    TRACE_DEBUG("ALG_HaveToResponda\n");
    enableCmds();
    return NULL;
}

void InvidoGfx::ALG_PlayerHasSaid(Uint8 playerIx, eSayPlayer SaySomeThing) {
    _p_balGfx->Disable();
    _p_balGfxPlayer->Disable();

    if (playerIx == _opponentIndex) {
        // viene solo ripetuta la voce dell'avversario. Quella del giocatore è
        // in echo
        Player* pPlayer = _p_InvidoCore->GetPlayer(playerIx);
        STRING lpsNameSay = _Map_fb_Say[SaySomeThing];
        TRACE_DEBUG("Player: %s, Said: %s\n", pPlayer->GetName().c_str(),
                    lpsNameSay.c_str());

        _p_balGfx->StartShow(lpsNameSay.c_str());
        int soundChannel = -1;
        if (GameSettings::GetSettings()->MusicEnabled) {
            // say also with music
            int iMusId = _Map_idSynth_Say[SaySomeThing];
            soundChannel = _p_MusicMgr->PlayEffectOnChannel(iMusId);
        }
        // wait for the opponent voice before the next action
        startDelay(300, soundChannel);
    } else {
        // nothing to say until the core asks again with ALG_HaveToPlay() or
        // ALG_HaveToRespond(), which enable the commands
        enableOnlyCmdButtons(0);
        drawStaticScene();
    }
}

void InvidoGfx::ALG_PlayerHasVadoDentro(Uint8 playerIx) {
    if (playerIx == _playerGuiIndex && _cardVadoDentroIndex >= 0 &&
        _cardVadoDentroIndex < _regionPlayerCardsGfx.Size()) {
        // turn is over: no commands during the opponent turn
        enableOnlyCmdButtons(0);
        CardGfx* pCard = _regionPlayerCardsGfx.Item(_cardVadoDentroIndex);
        if (pCard->State == CardGfx::CSW_ST_VISIBLE) {
            TRACE_DEBUG("card played %s\n", pCard->Name());

            drawVadoDentroCard(pCard);
        }
        std::string lpsNameSay = _Map_fb_Say[SP_VADODENTRO];
        _p_balGfxPlayer->StartShow(lpsNameSay.c_str());
        startDelay(600);
    } else if (playerIx == _opponentIndex) {
        std::string lpsNameSay = _Map_fb_Say[SP_VADODENTRO];
        _p_balGfx->StartShow(lpsNameSay.c_str());
        CardSpec Card;
        Card.SetCardIndex(3);
        opponentHasPlayedCard(Card, true);
    } else {
        SDL_assert(0);
    }
}

void InvidoGfx::opponentHasPlayedCard(const CardSpec& card, bool vadoDentro) {
    bool bFound = false;
    for (int iIndex = 0; !bFound && iIndex < _regionOpponentCardsGfx.Size();
         iIndex++) {
        CardGfx* pCard = _regionOpponentCardsGfx.Item(iIndex);
        if (pCard->State == CardGfx::CSW_ST_BACK) {
            if (vadoDentro) {
                TRACE_DEBUG("Opponent va dentro, draw it\n");
                drawVadoDentroCard(pCard);
                bFound = true;
            } else {
                TRACE_DEBUG("card played %s\n", card.GetName().c_str());
                pCard->State = CardGfx::CSW_ST_VISIBLE;
                LPErrInApp err = pCard->SetIdx(card.GetCardIndex(), _deckType);
                SDL_assert(err == NULL);
                if (err != NULL) {
                    return;
                }
                bFound = moveCardToTable(_regionOpponentCardsGfx, iIndex);
            }
        }
    }
    SDL_assert(bFound);
    Player* pPlayer = _p_InvidoCore->GetPlayer(_opponentIndex);
    TRACE_DEBUG("%s %s has played %s\n", lpszCST_INFO,
                pPlayer->GetName().c_str(), card.GetName().c_str());
    int iNumCardPlayed = _p_MatchStateWithScore->GetCurrNumCardPlayed();
    if (iNumCardPlayed == 1) {
        // first card played from opponent, only a short delay
        startDelay(50);
    } else if (!vadoDentro && _regionTableCardsGfx.Size() == 1) {
        // player went "vado dentro" first (its card is not on the table):
        // only the opponent card is visible, show it longer
        startDelay(1600);
    } else {
        // opponent was not the first, delay action to show a little the current
        // table
        startDelay(600);
    }
}

void InvidoGfx::ALG_PlayerHasPlayed(Uint8 playerIx, const CardSpec& cardSpec) {
    // disable ballon
    _p_balGfx->Disable();
    _p_balGfxPlayer->Disable();

    // markup player that have to play
    Player* pPlayer = _p_InvidoCore->GetPlayerInPlaying();
    SDL_assert(pPlayer);

    if (pPlayer) {
        _playerThatHaveMarkup = pPlayer->GetIndex();
    }

    bool bFound = false;
    if (playerIx == _opponentIndex) {
        opponentHasPlayedCard(cardSpec, false);

    } else if (playerIx == _playerGuiIndex) {
        // HMI has played correctly
        // turn is over: no commands during the opponent turn
        enableOnlyCmdButtons(0);
        for (int iIndex = 0; !bFound && iIndex < _regionPlayerCardsGfx.Size();
             iIndex++) {
            CardGfx* pCard = _regionPlayerCardsGfx.Item(iIndex);
            if (pCard->Index() == cardSpec.GetCardIndex()) {
                TRACE_DEBUG("card played %s\n", cardSpec.GetName().c_str());

                bFound = moveCardToTable(_regionPlayerCardsGfx, iIndex);
            }
        }
        // min delay before cpu play
        startDelay(600);

        SDL_assert(bFound);
    } else {
        SDL_assert(0);
    }
    if (bFound) {
        // card was played correctly
        // make a feedback
        _p_MusicMgr->PlayEffect(MusicManager::SND_EFC_CLICK);
    }
}

void InvidoGfx::ALG_NewGiocata(const VCT_CARDSPEC& vctCards, Uint8 playerIx) {
    TRACE_DEBUG("ALG_NewGiocata\n");
    _isPlayerCanPlay = false;
    // no giocata end animation must survive the new giocata
    animEndGiocataInfo_Reset(&g_animEndGiocataInfo);

    SDL_assert(vctCards.size() == NUM_CARDS_HAND);

    cancelDrag();
    _lastTapCardIx = -1;
    _regionPlayerCardsGfx.CleanUp();
    _regionOpponentCardsGfx.CleanUp();
    _regionTableCardsGfx.CleanUp();
    _regionDeckRemainCardsGfx.CleanUp();

    auto prepareCard = [this](CardGfx* pCard) {
        pCard->SetWidth(_p_DeckLoader->GetCardWidth());
        pCard->SetHeight(_p_DeckLoader->GetCardHeight());
        pCard->SetScaleFactor(_scaleFactor);
        pCard->SetDeckSurface(_p_DeckLoader->GetDeckSurface());
        pCard->SetSymbSurf(_p_DeckLoader->GetSymbolSurface(),
                           _p_DeckLoader->GetSymbolWidth(),
                           _p_DeckLoader->GetSymbolHeight());
    };

    for (int i = 0; i < NUM_CARDS_HAND; i++) {
        CardSpec card = vctCards[i];
        CardGfx* pCard = new CardGfx();
        prepareCard(pCard);
        LPErrInApp err = pCard->SetIdx(card.GetCardIndex(), _deckType);
        if (err != NULL) {
            delete pCard;
            SDL_assert(0);
            return;
        }
        pCard->SetName(card.GetName());
        pCard->SetSuit(card.GetSuit());
        pCard->State = CardGfx::CSW_ST_VISIBLE;
        _regionPlayerCardsGfx.PushCard(pCard);
    }
    _regionPlayerCardsGfx.InitCardCoords();

    // opponent
    for (int j = 0; j < NUM_CARDS_HAND; j++) {
        CardGfx* pCard = new CardGfx();
        prepareCard(pCard);
        pCard->State = CardGfx::CSW_ST_BACK;
        _regionOpponentCardsGfx.PushCard(pCard);
    }
    _regionOpponentCardsGfx.InitCardCoords();

    animateBeginGiocata();
}

void InvidoGfx::ALG_ManoEnd(I_MatchScore* pScore) {
    SDL_assert(pScore);
    LPGameSettings pGameSettings = GameSettings::GetSettings();
    Languages* pLangMgr = pGameSettings->GetLanguageMan();

    _isPlayerCanPlay = false;

    int playerIx = pScore->GetManoWinner();
    Uint8 markupIx = 0;
    Uint8 animPlayerIx = 0;
    if (pScore->IsManoPatada()) {
        PlayersOnTable* pTable = _p_InvidoCore->GetTable();

        markupIx = pTable->GetFirstOnTrick();
        Player* pPlayer = pTable->GetPlayerOnIndex(markupIx);

        // Mano patada, tocca a
        TRACE_DEBUG("%s %s %s\n", lpszCST_INFO,
                    pLangMgr->GetStringId(Languages::ID_SCORE).c_str(),
                    pPlayer->GetName().c_str());

        // animation of pata, use an index outside the player table
        animPlayerIx = 21;
    } else {
        Player* pPlayer = _p_InvidoCore->GetPlayer(playerIx);
        // Mano vinta da
        TRACE_DEBUG("%s %s %s\n", lpszCST_INFO,
                    pLangMgr->GetStringId(Languages::ID_SCORE).c_str(),
                    pPlayer->GetName().c_str());

        markupIx = playerIx;
        animPlayerIx = playerIx;
    }

    // update the screen
    drawStaticScene();

    // after the cards played are shown on the table: animation, then cleanup
    std::function<LPErrInApp()> endManoCb = [this, markupIx,
                                             animPlayerIx]() -> LPErrInApp {
        animateManoEnd(animPlayerIx);
        _playerThatHaveMarkup = markupIx;
        _regionTableCardsGfx.CleanUp();
        drawStaticScene();
        return NULL;
    };

    if (_state == eState::IN_GAME || _state == eState::DELAY_ACTION) {
        // necessary to show the cards played on the table
        startDelay(500, -1, endManoCb);
    } else {
        // startDelay refuses other states: do not lose the cleanup
        endManoCb();
    }
}

void InvidoGfx::ALG_GiocataEnd(I_MatchScore* pScore) {
    GameSettings* pGameSettings = GameSettings::GetSettings();
    Languages* pLang = pGameSettings->GetLanguageMan();
    int playerWinnerIx = pScore->GetGiocataWinner();

    bool bIsPata = pScore->IsGiocataPatada();
    STRING strMsgFinGiocata;
    if (bIsPata) {
        // giocata patada
        TRACE_DEBUG("%s %s\n", lpszCST_INFO,
                    pLang->GetStringId(Languages::ID_S_GIOCATA_PATTA).c_str());
        strMsgFinGiocata = pLang->GetStringId(Languages::ID_S_GIOCATA_PATTA);
    } else if (pScore->IsGiocataMonte()) {
        // giocata a monte
        TRACE_DEBUG("%s %s\n", lpszCST_INFO,
                    pLang->GetStringId(Languages::ID_S_GIOCATA_AMONTE).c_str());
        strMsgFinGiocata = pLang->GetStringId(Languages::ID_S_GIOCATA_AMONTE);
        bIsPata = true;
    } else {
        // giocata with a winner
        char buffText[512];

        int playerLoserIx;
        if (playerWinnerIx == _playerGuiIndex) {
            playerLoserIx = _opponentIndex;
        } else {
            playerLoserIx = _playerGuiIndex;
        }
        Player* pPlayerWinner = _p_InvidoCore->GetPlayer(playerWinnerIx);
        Player* pPlayerLoser = _p_InvidoCore->GetPlayer(playerLoserIx);

        // Giocata vinta da
        snprintf(buffText, sizeof(buffText), "%s \"%s\" (%s %d)",
                 pLang->GetStringId(Languages::ID_INV_GIOCWIN).c_str(),
                 pPlayerWinner->GetName().c_str(),
                 pLang->GetStringId(Languages::ID_SCORE).c_str(),
                 pScore->GetCurrScore());
        TRACE_DEBUG("%s %s\n", lpszCST_INFO, buffText);
        // punti
        TRACE_DEBUG("%s %s %s %d, %s %s %d\n", lpszCST_SCORE,
                    pPlayerWinner->GetName().c_str(),
                    pLang->GetStringId(Languages::ID_SCORE).c_str(),
                    pScore->GetPointsPlayer(playerWinnerIx),
                    pPlayerLoser->GetName().c_str(),
                    pLang->GetStringId(Languages::ID_SCORE).c_str(),
                    pScore->GetPointsPlayer(playerLoserIx));

        strMsgFinGiocata = buffText;
    }
    _isPlayerCanPlay = false;
    drawStaticScene();
    // the message box is shown at the end of the animation
    animGiocataEnd(playerWinnerIx, bIsPata, strMsgFinGiocata);
}

LPErrInApp InvidoGfx::saveMatchHighScore(I_MatchScore* pScore) {
    if (_p_HighScoreGfx == NULL || pScore == NULL) {
        return ERR_UTIL::ErrorCreate(
            "High score or match score not initialized");
    }

    const int winnerIx = pScore->GetMatchWinner();
    const int loserIx =
        (winnerIx == _playerGuiIndex) ? _opponentIndex : _playerGuiIndex;
    Player* pWinner = _p_InvidoCore->GetPlayer(winnerIx);
    Player* pLoser = _p_InvidoCore->GetPlayer(loserIx);
    if (pWinner == NULL || pLoser == NULL) {
        return ERR_UTIL::ErrorCreate("Match winner or loser player not found");
    }
    LPErrInApp err = _p_HighScoreGfx->SaveScoreWin(pWinner->GetName());
    if (err != NULL) {
        return err;
    }
    return _p_HighScoreGfx->SaveScoreLost(pLoser->GetName());
}

void InvidoGfx::ALG_MatchEnd(I_MatchScore* pScore) {
    LPErrInApp highScoreError = saveMatchHighScore(pScore);
    if (highScoreError != NULL) {
        TRACE("Unable to save Invido high score: %s\n",
              highScoreError->ErrorText.c_str());
    }

    GameSettings* pGameSettings = GameSettings::GetSettings();
    Languages* pLang = pGameSettings->GetLanguageMan();

    int playerIx = pScore->GetMatchWinner();
    int iPlayLoser;
    if (playerIx == _playerGuiIndex) {
        iPlayLoser = _opponentIndex;
    } else {
        iPlayLoser = _playerGuiIndex;
    }
    Player* pPlayer = _p_InvidoCore->GetPlayer(playerIx);
    _isPlayerCanPlay = false;

    // partita finita. player vince x:x
    char buff[256];
    snprintf(buff, sizeof(buff), "%s. \"%s\" %s  %d : %d.",
            pLang->GetStringId(Languages::ID_INV_MATCHEND).c_str(),
            pPlayer->GetName().c_str(),
            pLang->GetStringId(Languages::ID_INV_WINNER).c_str(),
            pScore->GetPointsPlayer(playerIx),
            pScore->GetPointsPlayer(iPlayLoser));

    TRACE_DEBUG("%s %s\n", lpszCST_INFO, buff);

    // the core sends the match end in a NextAction call after the giocata end,
    // so its animation and message box are already over: only a safety reset
    animEndGiocataInfo_Reset(&g_animEndGiocataInfo);
    drawStaticScene();

    if (playerIx == _playerGuiIndex) {
        // the player has won: victory animation after the message box, then
        // back to the idle scene. No new game question: the player starts a
        // new game with the "New Game" button
        _stateAfter = eState::START_VICTORY;
        _stateAfterVictory = eState::IN_GAME;
    } else {
        _stateAfter = eState::ASK_FOR_NEW_GAME;
    }
    _state = eState::IN_MSGBOX;
    showOkMsgBox(buff);

    _isMatchTerminated = true;
}

void InvidoGfx::BtToggleFullscreenClick() {
    TRACE("Toggle Fullscreen with user input\n");
    const Uint32 flags = SDL_GetWindowFlags(_p_Window);
    const bool isFullscreen = (flags & SDL_WINDOW_FULLSCREEN) != 0;
    SDL_SetWindowFullscreen(_p_Window, !isFullscreen);
    STRING strToggleFullscreen = isFullscreen ? "🗖" : "✕";
    _p_BtToggleFullscreen->SetButtonText(strToggleFullscreen.c_str());
    drawStaticScene();
}

void InvidoGfx::BtQuitClick() {
    TRACE("Quit with user button\n");
    LPGameSettings pGameSettings = GameSettings::GetSettings();
    Languages* pLanguages = pGameSettings->GetLanguageMan();
    _stateAfterYes = eState::FADING_OUT;
    _stateAfterNo = _state;
    _state = eState::IN_MSGBOX;
    showYesNoMsgBox(pLanguages->GetCStringId(Languages::ASK_QUIT));
}

void InvidoGfx::BtNewGameClick() {
    TRACE("New Game click on button\n");
    _state = eState::ASK_FOR_NEW_GAME;
}

LPErrInApp InvidoGfx::ALG_HaveToPlay() {
    if (_regionDeckRemainCardsGfx.IsEmpty()) {
        LPErrInApp err = createDeckRemainCards();
        if (err != NULL) {
            return err;
        }
    }
    guiPlayerTurn(_playerGuiIndex);
    enableCmds();
    return NULL;
}

LPErrInApp InvidoGfx::createDeckRemainCards() {
    for (Uint8 cardIndex : _mazzo.GetCardIndexOrder()) {
        CardGfx* pCard = new CardGfx();
        pCard->SetWidth(_p_DeckLoader->GetCardWidth());
        pCard->SetHeight(_p_DeckLoader->GetCardHeight());
        pCard->SetScaleFactor(_scaleFactor);
        pCard->SetDeckSurface(_p_DeckLoader->GetDeckSurface());
        pCard->SetSymbSurf(_p_DeckLoader->GetSymbolSurface(),
                           _p_DeckLoader->GetSymbolWidth(),
                           _p_DeckLoader->GetSymbolHeight());
        LPErrInApp err = pCard->SetIdx(cardIndex, _deckType);
        if (err != NULL) {
            delete pCard;
            _regionDeckRemainCardsGfx.CleanUp();
            return err;
        }
        pCard->SetFaceUp(false);
        pCard->State = CardGfx::CSW_ST_BACK;
        _regionDeckRemainCardsGfx.PushCard(pCard);
    }
    _regionDeckRemainCardsGfx.InitCardCoords();
    return NULL;
}

void InvidoGfx::ALG_GicataScoreChange(eGiocataScoreState eNewScore) {
    GameSettings* pGameSettings = GameSettings::GetSettings();
    Languages* pLang = pGameSettings->GetLanguageMan();
    STRING lpsNamePoints = _MapPunti[eNewScore];
    // Punteggio della giocata ora è:
    TRACE_DEBUG("%s %s: %s\n", lpszCST_INFO,
                pLang->GetStringId(Languages::ID_SCORE).c_str(),
                lpsNamePoints.c_str());
}

void InvidoGfx::ALG_PlayerSaidWrong(Uint8 playerIx) {
    GameSettings* pGameSettings = GameSettings::GetSettings();
    Languages* pLang = pGameSettings->GetLanguageMan();

    if (playerIx == _playerGuiIndex) {
        // Quello che hai chiamato non è corretto
        TRACE_DEBUG("%s, %s\n", lpszCST_SU,
                    pLang->GetStringId(Languages::ID_SCORE).c_str());
    }
}

void InvidoGfx::INP_PlayerSay(eSayPlayer eSay) {
    _p_InvidoCore->Say(_playerGuiIndex, eSay);
}
