#include "TressetteGfx.h"

#include <SDL3_image/SDL_image.h>

#include <algorithm>

#include "../Core/AlgSupport.h"
#include "../Core/MatchStateWithScore.h"
#include "../Core/TressetteCore.h"
#include "BalloonGfx.h"
#include "ButtonGfx.h"
#include "DeckLoader.h"
#include "ExpanderGfx.h"
#include "Fading.h"
#include "GameSettings.h"
#include "GfxUtil.h"
#include "HighScoreTressetteGfx.h"
#include "MesgBoxGfx.h"
#include "MusicManager.h"
#include "TressetteSettings.h"

using namespace tressette;

static const char* g_ImageFilenames[] = {
    DATA_PREFIX "tressette/images/tocca.png",
    DATA_PREFIX "tressette/images/balloon_body.pcx",
    DATA_PREFIX "tressette/images/balloon_up.pcx"};

// how long a card that is not admitted is shown with the colors inverted
static const Uint64 WRONG_CARD_MS = 120;
static const int SELECTION_BORDER = 3;

static const int SCENE_HEIGHT = 768;
// scene without the command buttons, that are below it in portrait
static const int PORTRAIT_TOTAL_HEIGHT = 910;
static const int NAME_BAR_WIDTH = 150;
static const int NAME_BAR_HEIGHT = 25;
static const int BACK_CARDS_OFFSET = 15;
static const float TAROCK_SCALE_FACTOR = 0.7f;
// giocate in the score when it is collapsed
static const int SCORE_LAST_GIOCATE = 2;
static const int SCORE_WIDTH = 230;
static const int SCORE_HEIGHT = 126;
static const int SCORE_EXPANDER_HEIGHT = 22;

static const Uint64 DEAL_STEP_MS = 90;
static const Uint64 PLAY_CARD_MS = 220;
static const Uint64 MANO_END_JOIN_MS = 220;
static const Uint64 MANO_END_LEAVE_MS = 350;
static const Uint64 CARD_PLAYED_DELAY_MS = 350;
static const Uint64 LAST_CARD_PLAYED_DELAY_MS = 1200;
static const Uint64 ANNOUNCE_DELAY_MS = 900;
static const Uint64 BALLOON_MIN_MS = 1400;
static const Uint32 BALLOON_SHOW_MS = 3000;

// Delay between game actions (state DELAY_ACTION).
// See .claude/features/invido-cpp-sdl3/delay-status.md
typedef struct delayInfo {
    Uint64 startTicks = 0;
    Uint64 minMs = 0;
    std::function<LPErrInApp()> continueCb;
}* LPdelayInfo;

static delayInfo g_delayInfo;

static void delayInfo_Reset(LPdelayInfo self) { *self = delayInfo(); }

static bool delayInfo_IsWaiting(LPdelayInfo self) {
    return SDL_GetTicks() - self->startTicks < self->minMs;
}

typedef struct movingCard {
    CardGfx card;
    SDL_Point from;
    SDL_Point to;
} movingCard;

// Cards that move in a straight line over a saved scene (states ANIMATE_...)
typedef struct animInfo {
    std::vector<movingCard> cards;
    Uint64 startTicks = 0;
    Uint64 durationMs = 0;
    // ANIMATE_BEGIN_GIOCATA: card of the hand that is moving.
    // ANIMATE_END_MANO: 0 the cards join, 1 they go to the winner
    int step = 0;
    Uint8 playerIx = 0;
    Uint64 delayAfterMs = 0;
    bool isSceneSaved = false;
}* LPanimInfo;

static animInfo g_animInfo;

static void animInfo_Reset(LPanimInfo self) { *self = animInfo(); }

static void animInfo_StartMove(LPanimInfo self, Uint64 durationMs) {
    self->startTicks = SDL_GetTicks();
    self->durationMs = durationMs;
    self->isSceneSaved = false;
}

static std::string shortenText(const std::string& text, int maxWidth,
                               TTF_Font* pFont) {
    std::string result = text;
    std::string base = text;
    int width = 0;
    TTF_GetStringSize(pFont, result.c_str(), 0, &width, NULL);
    while (width > maxWidth && !base.empty()) {
        // remove a whole UTF-8 character
        while (base.size() > 1 && (base.back() & 0xC0) == 0x80) {
            base.pop_back();
        }
        base.pop_back();
        result = base + "...";
        TTF_GetStringSize(pFont, result.c_str(), 0, &width, NULL);
    }
    return result;
}

static void invertColors(SDL_Surface* pSurface, const SDL_Rect& rct) {
    for (int y = rct.y; y < rct.y + rct.h; y++) {
        for (int x = rct.x; x < rct.x + rct.w; x++) {
            Uint8 r, g, b, a;
            // false outside the surface
            if (SDL_ReadSurfacePixel(pSurface, x, y, &r, &g, &b, &a)) {
                SDL_WriteSurfacePixel(pSurface, x, y, 255 - r, 255 - g, 255 - b,
                                      a);
            }
        }
    }
}

// Victory animation, same as in SolitarioGfx: random cards fall and bounce
// across the screen until the user presses a key or clicks
typedef struct victoryInfo {
    int id = 0;
    int x = 0;
    int y = 0;
    int xspeed = 0;
    int yspeed = 0;
    Uint64 lastStepTicks = 0;
}* LPvictoryInfo;

static const int VICTORY_GRAVITY = 1;
static const float VICTORY_BOUNCE = 0.8f;
static const Uint64 VICTORY_FRAME_MS = 16;

static victoryInfo g_victoryInfo;

static void victoryInfo_Reset(LPvictoryInfo self) { *self = victoryInfo(); }

// The same signal can have another name in another variant
static Languages::eStringID sayToStringId(eSayPlayer eSay, eVariant variant) {
    switch (eSay) {
        case SP_VOLO:
            return Languages::ID_TRE_VOLO;
        case SP_BUSSO_LAMIGLIORE:
            return Languages::ID_TRE_BUSSO;
        case SP_STRISCIO_NEHOTANTE:
            return variant == VR_BREDA ? Languages::ID_TRE_STRISCIO
                                       : Languages::ID_TRE_STRISCIOLUNGO;
        case SP_PUNTO_ANCORAUNA:
            return Languages::ID_TRE_PUNTO;
        case SP_VIA_DAQUESTOGIOCO:
            return Languages::ID_TRE_VIA;
        case SP_HO_ILTRE:
            return Languages::ID_TRE_HOILTRE;
        case SP_HO_ILDUE:
            return Languages::ID_TRE_HOILDUE;
        case SP_HO_ASSO:
            return Languages::ID_TRE_HOLASSO;
        case SP_LISCIO_NEHOANCORAPIUBASSE:
            return variant == VR_CHITARELLA ? Languages::ID_TRE_STRISCIO
                                            : Languages::ID_TRE_LISCIO;
        case SP_PIOMBO:
            return Languages::ID_TRE_PIOMBO;
        case SP_LAMIGLIORE:
            return Languages::ID_TRE_LAMEGLIO;
        case SP_VOGLIO_ILVENTICINQUE:
            return Languages::ID_TRE_VOGLIO25;
        case SP_HO_ILVENTICINQUE:
            return Languages::ID_TRE_HO25;
        case SP_BUSSO_ILTRE:
            return Languages::ID_TRE_BUSSO;
        case SP_RIBUSSO_ILDUE:
            return Languages::ID_TRE_RIBUSSO;
        case SP_ALTRA_CARTA:
            return Languages::ID_TRE_ALTRACARTA;
        case SP_ALTRE_DUE:
            return Languages::ID_TRE_ALTREDUE;
        case SP_ALTRE_TRE:
            return Languages::ID_TRE_ALTRETRE;
        case SP_ALTRE_LUNGO:
            return Languages::ID_TRE_STRISCIOLUNGO;
        case SP_PIOMBO_UNPALO:
            return Languages::ID_TRE_PIOMBO1;
        case SP_PIOMBO_DUEPALI:
            return Languages::ID_TRE_PIOMBO2;
        case SP_PIOMBO_TREPALI:
            return Languages::ID_TRE_PIOMBO3;
    }
    SDL_assert(0);
    return Languages::ID_TRE_BUSSO;
}

static Languages::eStringID goodGameToStringId(eDeclGoodGame goodGame) {
    switch (goodGame) {
        case TRE_TRE:
            return Languages::ID_TRE_GG_TRETRE;
        case TRE_DUE:
            return Languages::ID_TRE_GG_TREDUE;
        case TRE_ASSI:
            return Languages::ID_TRE_GG_TREASSI;
        case QUATTRO_TRE:
            return Languages::ID_TRE_GG_4TRE;
        case QUATTRO_DUE:
            return Languages::ID_TRE_GG_4DUE;
        case QUATTRO_ASSI:
            return Languages::ID_TRE_GG_4ASSI;
        case NAPOLETANA:
            return Languages::ID_TRE_GG_NAPOLETANA;
    }
    SDL_assert(0);
    return Languages::ID_TRE_GG_NAPOLETANA;
}

static Languages::eStringID suitToStringId(Uint8 suitIx) {
    switch (suitIx) {
        case BASTONI:
            return Languages::ID_TRE_BASTONI;
        case COPPE:
            return Languages::ID_TRE_COPPE;
        case DENARI:
            return Languages::ID_TRE_DENARI;
        default:
            return Languages::ID_TRE_SPADE;
    }
}

static void fncBind_ButtonCmdClick(void* self, int iVal) {
    ((TressetteGfx*)self)->ButCmdClicked(iVal);
}

static void fncBind_ButtonQuitClick(void* self, int iVal) {
    ((TressetteGfx*)self)->BtQuitClick();
}

static void fncBind_ButtonNewGameClick(void* self, int iVal) {
    ((TressetteGfx*)self)->BtNewGameClick();
}

static void fncBind_ButtonToggleFullscreenClick(void* self, int iVal) {
    ((TressetteGfx*)self)->BtToggleFullscreenClick();
}

static void fncBind_ExpanderScoreClick(void* self, int iVal) {
    ((TressetteGfx*)self)->ExpanderScoreClick();
}

ClickCb TressetteGfx::prepClickCmdCb() {
    static VClickCb const tc = {.Click = (&fncBind_ButtonCmdClick)};
    return (ClickCb){.tc = &tc, .self = this};
}

ClickCb TressetteGfx::prepClickQuitCb() {
    static VClickCb const tc = {.Click = (&fncBind_ButtonQuitClick)};
    return (ClickCb){.tc = &tc, .self = this};
}

ClickCb TressetteGfx::prepClickNewGameCb() {
    static VClickCb const tc = {.Click = (&fncBind_ButtonNewGameClick)};
    return (ClickCb){.tc = &tc, .self = this};
}

ClickCb TressetteGfx::prepClickToggleFullscreenCb() {
    static VClickCb const tc = {.Click =
                                    (&fncBind_ButtonToggleFullscreenClick)};
    return (ClickCb){.tc = &tc, .self = this};
}

ClickCb TressetteGfx::prepClickExpanderScoreCb() {
    static VClickCb const tc = {.Click = (&fncBind_ExpanderScoreClick)};
    return (ClickCb){.tc = &tc, .self = this};
}

TressetteGfx::TressetteGfx() {
    _p_Screen = NULL;
    _p_SceneBackground = NULL;
    _p_MsgBoxBackground = NULL;
    _p_ScreenBackbuffer = NULL;
    _p_SurfBar = NULL;
    for (int i = 0; i < NUM_ANIMAGES; i++) {
        _vctImages[i] = NULL;
    }
    _p_Window = NULL;
    _p_FontButton = NULL;
    _p_FontMedium = NULL;
    _p_FontText = NULL;
    _fnUpdateScreen.tc = NULL;
    _fnUpdateScreen.self = NULL;
    _p_DeckLoader = NULL;
    _p_HighScoreGfx = NULL;
    _p_MusicMgr = NULL;
    _p_MsgBox = NULL;
    _p_FadeAction = new FadeAction();
    _p_TressetteCore = NULL;
    _p_CoreGame = NULL;
    _p_MatchStateWithScore = NULL;
    _playerGuiIndex = PLAYER_ME;
    _playerWithMarkup = NOT_VALID_INDEX;
    _isPlayerCanPlay = false;
    _variant = VR_BREDA;
    for (int i = 0; i < NUMOFBUTTON; i++) {
        _vctBtCmd[i] = NULL;
        _vctCmdSay[i] = SP_VOLO;
    }
    _rctCmds = {0, 0, 0, 0};
    _lastMousePt = {-1, -1};
    _p_BtQuit = NULL;
    _p_BtNewGame = NULL;
    _p_BtToggleFullscreen = NULL;
    _p_ExpanderScore = new ExpanderGfx();
    for (int i = 0; i < NUM_PLAYERS; i++) {
        _vctBalloon[i] = new BalloonGfx();
        _vctBalloonTicks[i] = 0;
        _vctHandPos[i] = {0, 0};
        _vctHandOffset[i] = {0, 0};
        _vctNamePos[i] = {0, 0};
        _vctMarkupPos[i] = {0, 0};
    }
    _sceneTopY = 0;
    _cardWidth = 0;
    _cardHeight = 0;
    _scaleFactor = 0.0f;
    _rctScore = {0, 0, 0, 0};
    _state = eState::READY_TO_START;
    _stateAfter = eState::IN_GAME;
    _stateAfterYes = eState::IN_GAME;
    _stateAfterNo = eState::IN_GAME;
    _stateAfterVictory = eState::IN_GAME;
    _selectedCardIx = -1;
    _isCardPressed = false;
    _wrongCardIx = -1;
    _wrongCardTicks = 0;
}

TressetteGfx::~TressetteGfx() {
    cleanup();
    for (int i = 0; i < NUMOFBUTTON; i++) {
        delete _vctBtCmd[i];
    }
    delete _p_BtQuit;
    delete _p_BtNewGame;
    delete _p_BtToggleFullscreen;
    delete _p_ExpanderScore;
    for (int i = 0; i < NUM_PLAYERS; i++) {
        delete _vctBalloon[i];
    }
    delete _p_FadeAction;
    delete _p_MsgBox;
}

void TressetteGfx::cleanup() {
    resetPendingActions();
    // AppGfx owns the background
    _p_SceneBackground = NULL;
    SDL_DestroySurface(_p_MsgBoxBackground);
    _p_MsgBoxBackground = NULL;
    SDL_DestroySurface(_p_ScreenBackbuffer);
    _p_ScreenBackbuffer = NULL;
    SDL_DestroySurface(_p_SurfBar);
    _p_SurfBar = NULL;
    for (int i = 0; i < NUM_ANIMAGES; i++) {
        SDL_DestroySurface(_vctImages[i]);
        _vctImages[i] = NULL;
    }
    delete _p_DeckLoader;
    _p_DeckLoader = NULL;
    delete _p_TressetteCore;
    _p_TressetteCore = NULL;
    _p_CoreGame = NULL;
    _p_MatchStateWithScore = NULL;
}

void TressetteGfx::resetPendingActions() {
    delayInfo_Reset(&g_delayInfo);
    animInfo_Reset(&g_animInfo);
    victoryInfo_Reset(&g_victoryInfo);
    clearBalloons();
    _vctGiocataEndLines.clear();
    _isPlayerCanPlay = false;
    clearSelection();
    _isCardPressed = false;
    _wrongCardIx = -1;
}

LPErrInApp TressetteGfx::Initialize(SDL_Surface* pScreen,
                                    UpdateScreenCb& fnUpdateScreen,
                                    SDL_Window* pWindow,
                                    SDL_Surface* pSceneBackground) {
    TRACE("Initialize Tressette\n");
    cleanup();
    _fnUpdateScreen = fnUpdateScreen;
    _p_Screen = pScreen;
    _p_Window = pWindow;
    _p_SceneBackground = pSceneBackground;

    GameSettings* pGameSettings = GameSettings::GetSettings();
    _deckType.CopyFrom(pGameSettings->DeckTypeVal);
    if (!_deckType.IsPacType()) {
        return ERR_UTIL::ErrorCreate("Only pac file supported");
    }
    _p_DeckLoader = new DeckLoader();
    LPErrInApp err = _p_DeckLoader->LoadCardPac(_deckType);
    if (err != NULL) {
        return err;
    }
    err = _p_DeckLoader->LoadSymbolsForPac(_deckType);
    if (err != NULL) {
        return err;
    }

    _p_FontButton = pGameSettings->GetFontDjvMedium();
    _p_FontMedium = pGameSettings->GetFontDjvMedium();
    _p_FontText = pGameSettings->GetFontDjvSmall();
    _p_MusicMgr = pGameSettings->GetMusicManager();

    for (int i = 0; i < NUM_ANIMAGES; i++) {
        _vctImages[i] = IMG_Load(g_ImageFilenames[i]);
        if (_vctImages[i] == NULL) {
            return ERR_UTIL::ErrorCreate("Cannot load image %s: %s",
                                         g_ImageFilenames[i], SDL_GetError());
        }
        Uint8 r, g, b, a;
        if (!SDL_ReadSurfacePixel(_vctImages[i], 0, 0, &r, &g, &b, &a) ||
            !SDL_SetSurfaceColorKey(
                _vctImages[i], true,
                SDL_MapRGB(SDL_GetPixelFormatDetails(_vctImages[i]->format),
                           SDL_GetSurfacePalette(_vctImages[i]), r, g, b))) {
            return ERR_UTIL::ErrorCreate("Cannot set color key for %s: %s",
                                         g_ImageFilenames[i], SDL_GetError());
        }
    }

    _p_SurfBar = GFX_UTIL::SDL_CreateRGBSurface(300, 300, 32, 0, 0, 0, 0);
    if (_p_SurfBar == NULL) {
        return ERR_UTIL::ErrorCreate("Cannot create bar surface: %s",
                                     SDL_GetError());
    }
    SDL_FillSurfaceRect(
        _p_SurfBar, NULL,
        SDL_MapRGB(SDL_GetPixelFormatDetails(_p_SurfBar->format), NULL, 0, 0,
                   0));
    SDL_SetSurfaceBlendMode(_p_SurfBar, SDL_BLENDMODE_BLEND);
    SDL_SetSurfaceAlphaMod(_p_SurfBar, 127);

    for (int i = 0; i < NUM_PLAYERS; i++) {
        for (int j = 0; j < NUM_CARDS_HAND; j++) {
            _vctHandCards[i][j].State = CardGfx::CSW_ST_INVISIBLE;
        }
        _vctTableCards[i].State = CardGfx::CSW_ST_INVISIBLE;
    }
    return OnResize(pScreen);
}

LPErrInApp TressetteGfx::OnResize(SDL_Surface* pScreen) {
    if (pScreen == NULL) {
        return ERR_UTIL::ErrorCreate("Invalid screen in TressetteGfx");
    }
    _p_Screen = pScreen;

    SDL_DestroySurface(_p_MsgBoxBackground);
    SDL_DestroySurface(_p_ScreenBackbuffer);
    _p_MsgBoxBackground =
        SDL_CreateSurface(pScreen->w, pScreen->h, SDL_PIXELFORMAT_XRGB8888);
    _p_ScreenBackbuffer =
        SDL_CreateSurface(pScreen->w, pScreen->h, pScreen->format);
    if (_p_MsgBoxBackground == NULL || _p_ScreenBackbuffer == NULL) {
        return ERR_UTIL::ErrorCreate("Cannot create back buffer: %s",
                                     SDL_GetError());
    }

    updateLayout();
    LPErrInApp err = initButtons();
    if (err != NULL) {
        return err;
    }
    if (isAnimating()) {
        // the coordinates are old: go to the end of the current movement
        g_animInfo.startTicks = 0;
        g_animInfo.isSceneSaved = false;
    }
    if (_p_TressetteCore != NULL) {
        if (_selectedCardIx >= 0) {
            enableCmds();
        }
        drawStaticScene();
    }
    return NULL;
}

// Landscape, 1024x768:
//
//   name 3   [cards 3]                name 2
//  name 4                             [cards
//  [cards        card 3                2]
//   4]      card 4    card 2
//                card 1
//   name 1    commands                score
//   [cards 1                         ]
//                       exit  new game
//
// In portrait the commands are below the cards of player 1, and the score has
// their place.
void TressetteGfx::updateLayout() {
    const int screenW = _p_Screen->w;
    const int screenH = _p_Screen->h;
    const bool isPortrait = screenH > screenW;

    _scaleFactor = _deckType.GetType() == eDeckType::TAROCK_PIEMONT
                       ? TAROCK_SCALE_FACTOR
                       : 0.0f;
    _cardWidth = _p_DeckLoader->GetCardWidth();
    _cardHeight = _p_DeckLoader->GetCardHeight();
    if (_scaleFactor > 0.0f) {
        _cardWidth = static_cast<int>(_cardWidth * _scaleFactor);
        _cardHeight = static_cast<int>(_cardHeight * _scaleFactor);
    }

    _sceneTopY = 0;
    if (isPortrait) {
        _sceneTopY = std::max(0, std::min((screenH - SCENE_HEIGHT) / 2,
                                          screenH - PORTRAIT_TOTAL_HEIGHT));
    }

    // player 1: all the cards side by side, or overlapped if the screen is
    // narrow
    const int margin = 10;
    const int lastCardIx = NUM_CARDS_HAND - 1;
    const int handOffset = std::min(
        _cardWidth + 4, (screenW - 2 * margin - _cardWidth) / lastCardIx);
    const int handWidth = handOffset * lastCardIx + _cardWidth;
    const int handY = _sceneTopY + (isPortrait ? 612 : 566);
    _vctHandOffset[PLAYER1] = {handOffset, 0};
    _vctHandPos[PLAYER1] = {(screenW - handWidth) / 2, handY};
    _vctNamePos[PLAYER1] = {20, handY - 138};

    const int backsWidth = BACK_CARDS_OFFSET * lastCardIx + _cardWidth;
    _vctHandOffset[PLAYER3] = {BACK_CARDS_OFFSET, 0};
    _vctHandPos[PLAYER3] = {(screenW - backsWidth) / 2, _sceneTopY + margin};
    _vctNamePos[PLAYER3] = {_vctHandPos[PLAYER3].x - NAME_BAR_WIDTH - margin,
                            _sceneTopY + margin};

    const int sideNameY = _sceneTopY + (isPortrait ? 155 : 40);
    const int sideHandY = sideNameY + NAME_BAR_HEIGHT + 5;
    _vctHandOffset[PLAYER2] = {0, BACK_CARDS_OFFSET};
    _vctHandPos[PLAYER2] = {screenW - margin - _cardWidth, sideHandY};
    _vctNamePos[PLAYER2] = {screenW - margin - NAME_BAR_WIDTH, sideNameY};
    _vctHandOffset[PLAYER4] = {0, BACK_CARDS_OFFSET};
    _vctHandPos[PLAYER4] = {margin, sideHandY};
    _vctNamePos[PLAYER4] = {margin, sideNameY};

    const SDL_Surface* pMarkup = _vctImages[IMG_TOCCA_PLAYER];
    _vctMarkupPos[PLAYER1] = {
        _vctNamePos[PLAYER1].x + NAME_BAR_WIDTH + margin,
        _vctNamePos[PLAYER1].y + (NAME_BAR_HEIGHT - pMarkup->h) / 2};
    _vctMarkupPos[PLAYER2] = {_vctHandPos[PLAYER2].x - pMarkup->w - 5,
                              sideHandY + _cardHeight / 2};
    _vctMarkupPos[PLAYER3] = {_vctHandPos[PLAYER3].x + backsWidth + margin,
                              _sceneTopY + margin};
    _vctMarkupPos[PLAYER4] = {_vctHandPos[PLAYER4].x + _cardWidth + 5,
                              sideHandY + _cardHeight / 2};

    placeScore();
    placeCards();
    placeBalloons();
}

// The bottom is fixed. The expanded score goes up to the top of the scene and
// covers the cards of player 2. The expander is always on its top border
void TressetteGfx::placeScore() {
    const int margin = 10;
    // a selected card must not cover it
    const int bottomY = _vctHandPos[PLAYER1].y - selectedCardRaise() - 6;
    const int topY = _p_ExpanderScore->IsExpanded()
                         ? _sceneTopY + margin + SCORE_EXPANDER_HEIGHT
                         : bottomY - SCORE_HEIGHT;
    _rctScore = {_p_Screen->w - margin - SCORE_WIDTH, topY, SCORE_WIDTH,
                 bottomY - topY};
    _p_ExpanderScore->SetPosition(_rctScore.x,
                                  _rctScore.y - SCORE_EXPANDER_HEIGHT);
}

SDL_Point TressetteGfx::handCardPos(Uint8 playerIx, int cardIx) const {
    return {_vctHandPos[playerIx].x + cardIx * _vctHandOffset[playerIx].x,
            _vctHandPos[playerIx].y + cardIx * _vctHandOffset[playerIx].y};
}

int TressetteGfx::selectedCardRaise() const { return _cardHeight / 10; }

SDL_Point TressetteGfx::tableCardPos(Uint8 playerIx) const {
    const int centerX = (_p_Screen->w - _cardWidth) / 2;
    const int topY = _sceneTopY + 162;
    const int offsetX = _cardWidth + 10;
    const int offsetY = _cardHeight / 2;
    switch (playerIx) {
        case PLAYER1:
            return {centerX, topY + 2 * offsetY + 4};
        case PLAYER2:
            return {centerX + offsetX, topY + offsetY};
        case PLAYER3:
            return {centerX, topY};
        default:
            return {centerX - offsetX, topY + offsetY};
    }
}

void TressetteGfx::setupCard(CardGfx& card) {
    card.SetWidth(_p_DeckLoader->GetCardWidth());
    card.SetHeight(_p_DeckLoader->GetCardHeight());
    card.SetScaleFactor(_scaleFactor);
    card.SetDeckSurface(_p_DeckLoader->GetDeckSurface());
    card.SetSymbSurf(_p_DeckLoader->GetSymbolSurface(),
                     _p_DeckLoader->GetSymbolWidth(),
                     _p_DeckLoader->GetSymbolHeight());
}

void TressetteGfx::placeCards() {
    for (Uint8 i = 0; i < NUM_PLAYERS; i++) {
        for (int j = 0; j < NUM_CARDS_HAND; j++) {
            setupCard(_vctHandCards[i][j]);
            const bool isSelected =
                i == _playerGuiIndex && j == _selectedCardIx;
            const SDL_Point pos = handCardPos(i, j);
            _vctHandCards[i][j].SetCardLoc(
                pos.x, isSelected ? pos.y - selectedCardRaise() : pos.y);
        }
        setupCard(_vctTableCards[i]);
        const SDL_Point pos = tableCardPos(i);
        _vctTableCards[i].SetCardLoc(pos.x, pos.y);
    }
}

LPErrInApp TressetteGfx::setCardSpec(CardGfx& card, const CardSpec& cardSpec) {
    return card.SetIdx(TressetteSettings::GetCardIndexInDeck(
                           cardSpec.GetCardIndex(), _deckType),
                       _deckType);
}

void TressetteGfx::placeBalloons() {
    SDL_Surface* pBody = _vctImages[IMG_BALLOON];
    SDL_Surface* pArrow = _vctImages[IMG_BALL_ARROW_UP];
    for (int i = 0; i < NUM_PLAYERS; i++) {
        SDL_Rect rct;
        rct.w = pBody->w;
        rct.h = pBody->h;
        rct.x = _vctNamePos[i].x + (NAME_BAR_WIDTH - rct.w) / 2;
        rct.x = std::max(2, std::min(rct.x, _p_Screen->w - rct.w - 2));
        rct.y = _vctNamePos[i].y + NAME_BAR_HEIGHT + 2 + pArrow->h;
        _vctBalloon[i]->Initialize(&rct, pBody, _p_FontMedium, 230);
        _vctBalloon[i]->SetStyle(BalloonGfx::ARROW_UP, pArrow);
    }
}

void TressetteGfx::initButton(ButtonGfx** ppButton, const SDL_Rect& rct,
                              ClickCb cb, Languages::eStringID captionId) {
    if (*ppButton == NULL) {
        *ppButton = new ButtonGfx();
    }
    SDL_Rect rctButton = rct;
    (*ppButton)->Initialize(&rctButton, _p_Screen, _p_FontButton, 0, cb);
    (*ppButton)->SetButtonText(getString(captionId).c_str());
    (*ppButton)->SetVisibleState(ButtonGfx::VISIBLE);
}

// Breda has 8 signals, the other variants at most 3 but with longer texts
void TressetteGfx::initCmds() {
    const int spacing = 10;
    const bool isPortrait = _p_Screen->h > _p_Screen->w;
    const bool isBreda = _variant == VR_BREDA;
    const int buttonsPerRow = isBreda ? 4 : 3;

    SDL_Rect rct = {0, 0, 170, 34};
    if (isBreda) {
        rct.w = isPortrait ? 160 : 124;
    }
    const int rowWidth = buttonsPerRow * (rct.w + spacing) - spacing;
    const int firstX = (_p_Screen->w - rowWidth) / 2;
    const int firstY = isPortrait
                           ? _vctHandPos[PLAYER1].y + _cardHeight + 12
                           : _vctHandPos[PLAYER1].y - selectedCardRaise() -
                                 2 * (rct.h + spacing);
    _rctCmds = {firstX, firstY, rowWidth, rct.h};
    ClickCb cbCmd = prepClickCmdCb();
    for (int i = 0; i < NUMOFBUTTON; i++) {
        rct.x = firstX + (i % buttonsPerRow) * (rct.w + spacing);
        rct.y = firstY + (i / buttonsPerRow) * (rct.h + spacing);
        if (_vctBtCmd[i] == NULL) {
            _vctBtCmd[i] = new ButtonGfx();
        }
        _vctBtCmd[i]->Initialize(&rct, _p_Screen, _p_FontButton, i, cbCmd);
        _vctBtCmd[i]->SetNormalTextColor(GFX_UTIL_COLOR::White);
    }
    hideCmds();
}

LPErrInApp TressetteGfx::initButtons() {
    const int spacing = 10;
    const bool isPortrait = _p_Screen->h > _p_Screen->w;
    initCmds();

    SDL_Rect rct = {0, 0, 0, 34};
    const int fullscreenWidth = 60;
    rct.w = 130;
    rct.y = isPortrait ? _p_Screen->h - 50 : _p_Screen->h - 44;
    rct.x = (_p_Screen->w - (2 * rct.w + fullscreenWidth + 2 * spacing)) / 2;
    initButton(&_p_BtQuit, rct, prepClickQuitCb(), Languages::ID_EXIT);
    rct.x += rct.w + spacing;
    initButton(&_p_BtNewGame, rct, prepClickNewGameCb(), Languages::ID_NEWGAME);

    rct.x += rct.w + spacing;
    rct.w = fullscreenWidth;
    if (_p_BtToggleFullscreen == NULL) {
        _p_BtToggleFullscreen = new ButtonGfx();
    }
    ClickCb cbFullscreen = prepClickToggleFullscreenCb();
    _p_BtToggleFullscreen->InitializeAsSymbol(
        &rct, _p_Screen, GameSettings::GetSettings()->GetFontSymb(), 0,
        cbFullscreen);
    const bool isFullscreen =
        (SDL_GetWindowFlags(_p_Window) & SDL_WINDOW_FULLSCREEN) != 0;
    _p_BtToggleFullscreen->SetButtonText(isFullscreen ? "✕" : "🗖");
#if HASFULLSCREENBUTTON
    _p_BtToggleFullscreen->SetVisibleState(ButtonGfx::VISIBLE);
#endif

    const SDL_Rect rctExpander = {_rctScore.x,
                                  _rctScore.y - SCORE_EXPANDER_HEIGHT,
                                  _rctScore.w, SCORE_EXPANDER_HEIGHT};
    _p_ExpanderScore->SetVisibleState(ExpanderGfx::VISIBLE);
    return _p_ExpanderScore->Initialize(rctExpander, 0,
                                        prepClickExpanderScoreCb());
}

LPErrInApp TressetteGfx::Show() {
    LPErrInApp err = startNewMatch();
    _state = eState::READY_TO_START;
    return err;
}

LPErrInApp TressetteGfx::startNewMatch() {
    resetPendingActions();
    _variant = TressetteSettings::GetVariant();
    initCmds();
    _playerWithMarkup = NOT_VALID_INDEX;
    for (int i = 0; i < NUM_PLAYERS; i++) {
        for (int j = 0; j < NUM_CARDS_HAND; j++) {
            _vctHandCards[i][j].State = CardGfx::CSW_ST_INVISIBLE;
        }
        _vctTableCards[i].State = CardGfx::CSW_ST_INVISIBLE;
    }

    delete _p_TressetteCore;
    _p_TressetteCore = NULL;
    _p_CoreGame = NULL;

    _playersOnTable = PlayersOnTable();
    for (Uint8 i = 0; i < NUM_PLAYERS; i++) {
        const bool isGuiPlayer = i == PLAYER_ME;
        Player player;
        player.Init(isGuiPlayer ? this : NULL,
                    isGuiPlayer ? PT_LOCAL : PT_MACHINE,
                    TressetteSettings::GetPlayerName(i).c_str(), i);
        _playersOnTable.AddPlayer(player);
    }
    _mazzo = Mazzo();
    _mazzo.Init();

    GameSettings* pGameSettings = GameSettings::GetSettings();
    _p_TressetteCore = new TressetteCore();
    _p_TressetteCore->SetRecordingLocation(pGameSettings->SettingsDir,
                                           pGameSettings->GameName);
    _p_TressetteCore->Init(&_playersOnTable, &_mazzo);
    _p_TressetteCore->SetGoodGamesEnabled(
        TressetteSettings::IsGoodGamesEnabled());
    _p_TressetteCore->SetVariant(_variant);
    _p_MatchStateWithScore = _p_TressetteCore->GetMatchStateWithScoreInstance();
    _p_MatchStateWithScore->SetScoreGoal(TressetteSettings::GetScoreGoal());
    return _p_TressetteCore->NewMatch();
}

LPErrInApp TressetteGfx::HandleEvent(SDL_Event* pEvent,
                                     const SDL_Point& targetPos) {
    if (pEvent == NULL) {
        return ERR_UTIL::ErrorCreate("Invalid Tressette event");
    }
    if (_p_TressetteCore == NULL) {
        return ERR_UTIL::ErrorCreate("Tressette core is not initialized");
    }
    if (isInVictoryState()) {
        return handleVictoryEvent(pEvent);
    }
    if (pEvent->type == SDL_EVENT_QUIT) {
        _state = eState::FADING_OUT;
        return NULL;
    }
    if (_state == eState::IN_MSGBOX) {
        return _p_MsgBox->HandleEvent(pEvent, targetPos);
    }
    if (_state == eState::FADING_OUT || _state == eState::WAIT_FOR_FADING) {
        if (pEvent->type == SDL_EVENT_KEY_DOWN &&
            pEvent->key.key == SDLK_ESCAPE) {
            _state = eState::TERMINATED;
        }
        return NULL;
    }
    if (_state != eState::IN_GAME && _state != eState::DELAY_ACTION &&
        !isAnimating()) {
        return NULL;
    }

    switch (pEvent->type) {
        case SDL_EVENT_KEY_DOWN:
            if (pEvent->key.key == SDLK_ESCAPE) {
                if (SDL_GetWindowFlags(_p_Window) & SDL_WINDOW_FULLSCREEN) {
                    BtToggleFullscreenClick();
                } else {
                    BtQuitClick();
                }
            } else if (pEvent->key.key == SDLK_A) {
                if (_state == eState::IN_GAME ||
                    _state == eState::DELAY_ACTION) {
                    startVictoryAnimation(_state);
                }
            } else if (pEvent->key.key == SDLK_N) {
                BtNewGameClick();
            } else if (pEvent->key.key == SDLK_F) {
                BtToggleFullscreenClick();
            }
            break;
#if HASTOUCH
        case SDL_EVENT_FINGER_DOWN:
            handleFingerDown(pEvent);
            break;
#endif
#if HASMOUSE
        case SDL_EVENT_MOUSE_BUTTON_DOWN:
            return handleMouseDown(pEvent, targetPos);
        case SDL_EVENT_MOUSE_MOTION:
            handleMouseMove(pEvent, targetPos);
            break;
        case SDL_EVENT_MOUSE_BUTTON_UP:
            handleMouseUp(pEvent, targetPos);
            break;
#endif
        default:
            break;
    }
    return NULL;
}

LPErrInApp TressetteGfx::handleVictoryEvent(SDL_Event* pEvent) {
    switch (pEvent->type) {
        case SDL_EVENT_QUIT:
            endVictoryAnimation();
            _state = eState::FADING_OUT;
            break;
        case SDL_EVENT_KEY_DOWN:
            if (pEvent->key.key == SDLK_ESCAPE ||
                pEvent->key.key == SDLK_SPACE ||
                pEvent->key.key == SDLK_RETURN) {
                endVictoryAnimation();
            }
            break;
        case SDL_EVENT_MOUSE_BUTTON_DOWN:
        case SDL_EVENT_FINGER_DOWN:
            endVictoryAnimation();
            break;
        default:
            break;
    }
    return NULL;
}

LPErrInApp TressetteGfx::HandleIterate(bool& done) {
    iterateWrongCard();
    if (_state == eState::WAIT_FOR_FADING) {
        if (_p_FadeAction->IsInProgress()) {
            _p_FadeAction->Iterate();
            return NULL;
        }
        _state = _stateAfter;
    }

    switch (_state) {
        case eState::READY_TO_START:
            _state = eState::FIRST_SCENE;
            return NULL;

        case eState::FIRST_SCENE:
            drawStaticScene();
            _state = eState::IN_GAME;
            return NULL;

        case eState::ASK_FOR_NEW_GAME:
            _stateAfterYes = eState::DO_NEWGAME;
            _state = eState::IN_MSGBOX;
            showMsgBox({getString(Languages::ASK_NEWGAME)}, true);
            return NULL;

        case eState::DO_NEWGAME: {
            LPErrInApp err = startNewMatch();
            _state = eState::FIRST_SCENE;
            return err;
        }

        case eState::FADING_OUT: {
            resetPendingActions();
            LPErrInApp err = _p_FadeAction->Fade(_p_Screen, _p_Screen, 1, true,
                                                 _fnUpdateScreen, NULL);
            if (err != NULL) {
                return err;
            }
            if (_p_MusicMgr->IsPlayingMusic()) {
                _p_MusicMgr->StopMusic(300);
            }
            _state = eState::WAIT_FOR_FADING;
            _stateAfter = eState::TERMINATED;
            return NULL;
        }

        case eState::TERMINATED:
            resetPendingActions();
            if (_p_MusicMgr->IsPlayingMusic()) {
                _p_MusicMgr->StopMusic(0);
            }
            done = true;
            return NULL;

        case eState::IN_MSGBOX: {
            bool isMsgBoxDone = false;
            LPErrInApp err = _p_MsgBox->HandleIterate(isMsgBoxDone);
            if (err != NULL || !isMsgBoxDone) {
                return err;
            }
            if (_p_MsgBox->GetType() == MesgBoxGfx::TY_MB_YES_NO) {
                _state = _p_MsgBox->GetResult() == MesgBoxGfx::RES_YES
                             ? _stateAfterYes
                             : _stateAfterNo;
            } else {
                _state = _stateAfter;
            }
            // the message box has left its last frame on the screen
            drawStaticScene();
            return NULL;
        }

        case eState::START_VICTORY:
        case eState::NEW_CARD_VICTORY:
        case eState::IN_CARD_VICTORY:
            return victoryAnimationIterate();

        case eState::ANIMATE_BEGIN_GIOCATA:
        case eState::ANIMATE_PLAY_CARD:
        case eState::ANIMATE_END_MANO:
            return iterateAnimation();

        case eState::DELAY_ACTION: {
            iterateBalloons();
            if (delayInfo_IsWaiting(&g_delayInfo) || isAnnouncementPending()) {
                return NULL;
            }
            // a copy: the continuation may start a new delay
            std::function<LPErrInApp()> continueCb = g_delayInfo.continueCb;
            delayInfo_Reset(&g_delayInfo);
            _state = eState::IN_GAME;
            return continueCb ? continueCb() : NULL;
        }

        case eState::IN_GAME: {
            iterateBalloons();
            if (_state != eState::IN_GAME) {
                return NULL;
            }
            if (!_vctGiocataEndLines.empty()) {
                const std::vector<std::string> vctLines = _vctGiocataEndLines;
                _vctGiocataEndLines.clear();
                _stateAfter = eState::IN_GAME;
                _state = eState::IN_MSGBOX;
                drawStaticScene();
                showMsgBox(vctLines, false);
                return NULL;
            }
            bool hasAction = false;
            return _p_TressetteCore->NextAction(hasAction);
        }

        default:
            return NULL;
    }
}

void TressetteGfx::startDelay(Uint64 minMs,
                              std::function<LPErrInApp()> continueCb) {
    if (_state != eState::IN_GAME && _state != eState::DELAY_ACTION) {
        // never override a message box, the fading or an animation
        return;
    }
    const Uint64 now = SDL_GetTicks();
    if (_state == eState::DELAY_ACTION) {
        // requested before the end of the previous one: keep the longest
        const Uint64 deadline = g_delayInfo.startTicks + g_delayInfo.minMs;
        if (deadline > now) {
            minMs = std::max(minMs, deadline - now);
        }
    } else {
        delayInfo_Reset(&g_delayInfo);
    }
    g_delayInfo.startTicks = now;
    g_delayInfo.minMs = minMs;
    if (continueCb) {
        SDL_assert(!g_delayInfo.continueCb);
        g_delayInfo.continueCb = continueCb;
    }
    _state = eState::DELAY_ACTION;
}

bool TressetteGfx::isAnimating() const {
    return _state == eState::ANIMATE_BEGIN_GIOCATA ||
           _state == eState::ANIMATE_PLAY_CARD ||
           _state == eState::ANIMATE_END_MANO;
}

LPErrInApp TressetteGfx::saveSceneInBackbuffer() {
    if (!SDL_BlitSurface(_p_Screen, NULL, _p_ScreenBackbuffer, NULL)) {
        return ERR_UTIL::ErrorCreate("Cannot save the scene: %s",
                                     SDL_GetError());
    }
    return NULL;
}

// One frame of the cards in g_animInfo
LPErrInApp TressetteGfx::moveCardsStep(bool& isOver) {
    if (!g_animInfo.isSceneSaved) {
        drawScene();
        LPErrInApp err = saveSceneInBackbuffer();
        if (err != NULL) {
            return err;
        }
        g_animInfo.isSceneSaved = true;
    }
    const Uint64 elapsed = SDL_GetTicks() - g_animInfo.startTicks;
    isOver = elapsed >= g_animInfo.durationMs;
    if (isOver) {
        return NULL;
    }
    const float ratio =
        static_cast<float>(elapsed) / static_cast<float>(g_animInfo.durationMs);
    SDL_BlitSurface(_p_ScreenBackbuffer, NULL, _p_Screen, NULL);
    for (movingCard& moving : g_animInfo.cards) {
        moving.card.SetCardLoc(
            moving.from.x +
                static_cast<int>((moving.to.x - moving.from.x) * ratio),
            moving.from.y +
                static_cast<int>((moving.to.y - moving.from.y) * ratio));
        LPErrInApp err = drawCard(moving.card);
        if (err != NULL) {
            return err;
        }
    }
    updateTextureAsFlipScreen();
    return NULL;
}

LPErrInApp TressetteGfx::iterateAnimation() {
    if (_state == eState::ANIMATE_BEGIN_GIOCATA) {
        return animateBeginGiocataStep();
    }
    bool isOver = false;
    LPErrInApp err = moveCardsStep(isOver);
    if (err != NULL || !isOver) {
        return err;
    }

    if (_state == eState::ANIMATE_PLAY_CARD) {
        _vctTableCards[g_animInfo.playerIx].State = CardGfx::CSW_ST_VISIBLE;
        const Uint64 delayMs = g_animInfo.delayAfterMs;
        animInfo_Reset(&g_animInfo);
        _state = eState::IN_GAME;
        drawStaticScene();
        startDelay(delayMs);
        return NULL;
    }

    if (g_animInfo.step == 0) {
        // the cards are joined, now they go to the winner
        const SDL_Point name = _vctNamePos[g_animInfo.playerIx];
        SDL_Point to = {name.x + (NAME_BAR_WIDTH - _cardWidth) / 2, name.y};
        switch (g_animInfo.playerIx) {
            case PLAYER1:
                to = {(_p_Screen->w - _cardWidth) / 2, _p_Screen->h};
                break;
            case PLAYER2:
                to.x = _p_Screen->w;
                break;
            case PLAYER3:
                to = {(_p_Screen->w - _cardWidth) / 2, -_cardHeight};
                break;
            default:
                to.x = -_cardWidth;
                break;
        }
        for (movingCard& moving : g_animInfo.cards) {
            moving.from = moving.to;
            moving.to = to;
        }
        g_animInfo.step = 1;
        animInfo_StartMove(&g_animInfo, MANO_END_LEAVE_MS);
        return NULL;
    }
    animInfo_Reset(&g_animInfo);
    _state = eState::IN_GAME;
    drawStaticScene();
    return NULL;
}

void TressetteGfx::animateBeginGiocata() {
    if (_state != eState::IN_GAME) {
        for (int i = 0; i < NUM_PLAYERS; i++) {
            for (int j = 0; j < NUM_CARDS_HAND; j++) {
                _vctHandCards[i][j].State = i == _playerGuiIndex
                                                ? CardGfx::CSW_ST_VISIBLE
                                                : CardGfx::CSW_ST_BACK;
            }
        }
        drawStaticScene();
        return;
    }
    animInfo_Reset(&g_animInfo);
    prepareDealStep();
    _state = eState::ANIMATE_BEGIN_GIOCATA;
}

// One card for each player, from the middle of the table
void TressetteGfx::prepareDealStep() {
    g_animInfo.cards.clear();
    for (Uint8 i = 0; i < NUM_PLAYERS; i++) {
        CardGfx& handCard = _vctHandCards[i][g_animInfo.step];
        movingCard moving;
        moving.card.Copy(&handCard);
        moving.card.State = CardGfx::CSW_ST_BACK;
        moving.from = {(_p_Screen->w - _cardWidth) / 2,
                       tableCardPos(PLAYER2).y};
        moving.to = handCardPos(i, g_animInfo.step);
        g_animInfo.cards.push_back(moving);
    }
    animInfo_StartMove(&g_animInfo, DEAL_STEP_MS);
}

LPErrInApp TressetteGfx::animateBeginGiocataStep() {
    bool isOver = false;
    LPErrInApp err = moveCardsStep(isOver);
    if (err != NULL || !isOver) {
        return err;
    }
    for (Uint8 i = 0; i < NUM_PLAYERS; i++) {
        _vctHandCards[i][g_animInfo.step].State = i == _playerGuiIndex
                                                      ? CardGfx::CSW_ST_VISIBLE
                                                      : CardGfx::CSW_ST_BACK;
    }
    g_animInfo.step++;
    if (g_animInfo.step < NUM_CARDS_HAND) {
        prepareDealStep();
        return NULL;
    }
    animInfo_Reset(&g_animInfo);
    _state = eState::IN_GAME;
    drawStaticScene();
    return NULL;
}

// The card is already set on the table, but still invisible
void TressetteGfx::animatePlayCard(Uint8 playerIx, CardGfx& handCard) {
    const bool isLastCard =
        _p_MatchStateWithScore->GetCurrNumCardPlayed() == NUM_CARDS_PLAYED;
    Uint64 delayMs =
        isLastCard ? LAST_CARD_PLAYED_DELAY_MS : CARD_PLAYED_DELAY_MS;
    if (_state == eState::DELAY_ACTION) {
        // the player has just said something: do not lose the delay
        const Uint64 elapsed = SDL_GetTicks() - g_delayInfo.startTicks;
        if (g_delayInfo.minMs > elapsed) {
            delayMs = std::max(delayMs, g_delayInfo.minMs - elapsed);
        }
        SDL_assert(!g_delayInfo.continueCb);
        delayInfo_Reset(&g_delayInfo);
    } else if (_state != eState::IN_GAME) {
        _vctTableCards[playerIx].State = CardGfx::CSW_ST_VISIBLE;
        drawStaticScene();
        return;
    }

    animInfo_Reset(&g_animInfo);
    movingCard moving;
    moving.card.Copy(&_vctTableCards[playerIx]);
    LPErrInApp err =
        moving.card.SetIdx(_vctTableCards[playerIx].Index(), _deckType);
    SDL_assert(err == NULL);
    moving.card.State = CardGfx::CSW_ST_VISIBLE;
    moving.from = {handCard.X(), handCard.Y()};
    moving.to = tableCardPos(playerIx);
    g_animInfo.cards.push_back(moving);
    g_animInfo.playerIx = playerIx;
    g_animInfo.delayAfterMs = delayMs;
    animInfo_StartMove(&g_animInfo, PLAY_CARD_MS);
    _state = eState::ANIMATE_PLAY_CARD;
}

void TressetteGfx::animateManoEnd(Uint8 playerWinnerIx) {
    animInfo_Reset(&g_animInfo);
    // the card of the winner is drawn on top
    for (int i = 1; i <= NUM_PLAYERS; i++) {
        CardGfx& tableCard = _vctTableCards[(playerWinnerIx + i) % NUM_PLAYERS];
        if (tableCard.State != CardGfx::CSW_ST_VISIBLE) {
            continue;
        }
        movingCard moving;
        moving.card.Copy(&tableCard);
        LPErrInApp err = moving.card.SetIdx(tableCard.Index(), _deckType);
        SDL_assert(err == NULL);
        moving.from = {tableCard.X(), tableCard.Y()};
        moving.to = {(_p_Screen->w - _cardWidth) / 2, tableCardPos(PLAYER2).y};
        g_animInfo.cards.push_back(moving);
        tableCard.State = CardGfx::CSW_ST_INVISIBLE;
    }
    g_animInfo.playerIx = playerWinnerIx;
    animInfo_StartMove(&g_animInfo, MANO_END_JOIN_MS);
    _state = eState::ANIMATE_END_MANO;
}

bool TressetteGfx::isInVictoryState() const {
    return _state == eState::START_VICTORY ||
           _state == eState::NEW_CARD_VICTORY ||
           _state == eState::IN_CARD_VICTORY;
}

void TressetteGfx::startVictoryAnimation(eState stateAfterVictory) {
    _stateAfterVictory = stateAfterVictory;
    _state = eState::START_VICTORY;
}

void TressetteGfx::endVictoryAnimation() {
    _state = _stateAfterVictory;
    _stateAfterVictory = eState::IN_GAME;
    drawStaticScene();
}

LPErrInApp TressetteGfx::victoryAnimationIterate() {
    LPvictoryInfo pVict = &g_victoryInfo;
    if (_state == eState::START_VICTORY) {
        victoryInfo_Reset(pVict);
        drawStaticScene();
        _state = eState::NEW_CARD_VICTORY;
        return NULL;
    }
    const Uint64 now = SDL_GetTicks();
    if (now - pVict->lastStepTicks < VICTORY_FRAME_MS) {
        return NULL;
    }
    pVict->lastStepTicks = now;

    if (_state == eState::NEW_CARD_VICTORY) {
        pVict->id = SDL_rand(_deckType.GetNumCards());
        pVict->x = SDL_rand(_p_Screen->w);
        pVict->y = SDL_rand(_p_Screen->h / 2);
        pVict->xspeed = SDL_rand(2) == 0 ? 4 : -4;
        pVict->yspeed = 0;
        _state = eState::IN_CARD_VICTORY;
    }

    pVict->yspeed += VICTORY_GRAVITY;
    pVict->x += pVict->xspeed;
    pVict->y += pVict->yspeed;
    if (pVict->y + _cardHeight > _p_Screen->h) {
        pVict->y = _p_Screen->h - _cardHeight;
        pVict->yspeed = static_cast<int>(-pVict->yspeed * VICTORY_BOUNCE);
    }

    CardGfx card;
    setupCard(card);
    LPErrInApp err = card.SetIdx(pVict->id, _deckType);
    if (err != NULL) {
        return err;
    }
    card.SetCardLoc(pVict->x, pVict->y);
    err = drawCard(card);
    if (err != NULL) {
        return err;
    }
    updateTextureAsFlipScreen();
    if (pVict->x + _cardWidth <= 0 || pVict->x >= _p_Screen->w) {
        _state = eState::NEW_CARD_VICTORY;
    }
    return NULL;
}

void TressetteGfx::drawSceneBackground() {
    SDL_FillSurfaceRect(_p_Screen, NULL,
                        SDL_MapRGB(SDL_GetPixelFormatDetails(_p_Screen->format),
                                   NULL, 0, 0, 0));
    if (_p_SceneBackground == NULL) {
        return;
    }
    SDL_Rect rctTarget = {(_p_Screen->w - _p_SceneBackground->w) / 2,
                          (_p_Screen->h - _p_SceneBackground->h) / 2,
                          _p_SceneBackground->w, _p_SceneBackground->h};
    SDL_BlitSurface(_p_SceneBackground, NULL, _p_Screen, &rctTarget);
}

LPErrInApp TressetteGfx::drawCard(CardGfx& card) {
    switch (card.State) {
        case CardGfx::CSW_ST_VISIBLE:
            return card.DrawCardPac(_p_Screen);
        case CardGfx::CSW_ST_BACK: {
            // the first image of the symbols is the back of the card
            SDL_Rect src = {0, 0, _p_DeckLoader->GetSymbolWidth(),
                            _p_DeckLoader->GetSymbolHeight()};
            SDL_Rect dest = {card.X(), card.Y(), _cardWidth, _cardHeight};
            if (!SDL_BlitSurfaceScaled(_p_DeckLoader->GetSymbolSurface(), &src,
                                       _p_Screen, &dest,
                                       SDL_SCALEMODE_NEAREST)) {
                return ERR_UTIL::ErrorCreate("Cannot draw the card back: %s",
                                             SDL_GetError());
            }
            return NULL;
        }
        default:
            return NULL;
    }
}

// The border of the selected card, or the colors of a card that is not admitted
void TressetteGfx::drawCardMarks(int cardIx) {
    CardGfx& card = _vctHandCards[_playerGuiIndex][cardIx];
    if (card.State != CardGfx::CSW_ST_VISIBLE) {
        return;
    }
    const SDL_Rect rct = {card.X(), card.Y(), _cardWidth, _cardHeight};
    if (cardIx == _selectedCardIx) {
        for (int i = 0; i < SELECTION_BORDER; i++) {
            GFX_UTIL::DrawRect(_p_Screen, rct.x + i, rct.y + i,
                               rct.x + rct.w - 1 - i, rct.y + rct.h - 1 - i,
                               GFX_UTIL_COLOR::Orange);
        }
    }
    if (cardIx == _wrongCardIx) {
        invertColors(_p_Screen, rct);
    }
}

void TressetteGfx::drawScene() {
    drawSceneBackground();
    for (int i = 0; i < NUM_PLAYERS; i++) {
        for (int j = 0; j < NUM_CARDS_HAND; j++) {
            drawCard(_vctHandCards[i][j]);
            if (i == _playerGuiIndex) {
                drawCardMarks(j);
            }
        }
    }
    for (int i = 0; i < NUM_PLAYERS; i++) {
        drawCard(_vctTableCards[i]);
        renderPlayerName(i);
    }
    drawPlayerMarkup();
    drawScore();
    drawButtons();
    for (int i = 0; i < NUM_PLAYERS; i++) {
        _vctBalloon[i]->Draw(_p_Screen);
    }
}

void TressetteGfx::drawStaticScene() {
    drawScene();
    updateTextureAsFlipScreen();
}

void TressetteGfx::updateTextureAsFlipScreen() {
    (_fnUpdateScreen.tc)->UpdateScreen(_fnUpdateScreen.self, _p_Screen);
}

void TressetteGfx::drawButtons() {
    for (int i = 0; i < NUMOFBUTTON; i++) {
        _vctBtCmd[i]->DrawButton(_p_Screen);
    }
    drawCmdsHint();
    _p_BtQuit->DrawButton(_p_Screen);
    _p_BtNewGame->DrawButton(_p_Screen);
    _p_BtToggleFullscreen->DrawButton(_p_Screen);
}

void TressetteGfx::drawCmdsHint() {
    if (_cmdsHint.empty()) {
        return;
    }
    int tx = 0;
    int ty = 0;
    TTF_GetStringSize(_p_FontMedium, _cmdsHint.c_str(), 0, &tx, &ty);
    const int width = tx + 20;
    const int centerX = _rctCmds.x + _rctCmds.w / 2;
    GFX_UTIL::FillRect(_p_Screen, centerX - width / 2, _rctCmds.y, width,
                       _rctCmds.h,
                       SDL_MapRGB(SDL_GetPixelFormatDetails(_p_Screen->format),
                                  NULL, 10, 21, 14));
    drawCenteredText(_cmdsHint, centerX, _rctCmds.y + (_rctCmds.h - ty) / 2,
                     _p_FontMedium, GFX_UTIL_COLOR::White);
}

void TressetteGfx::renderPlayerName(Uint8 playerIx) {
    const SDL_Point& pos = _vctNamePos[playerIx];
    const std::string name = _p_TressetteCore->GetPlayer(playerIx)->GetName();
    GFX_UTIL::DrawStaticSpriteEx(_p_Screen, 0, 0, NAME_BAR_WIDTH,
                                 NAME_BAR_HEIGHT, pos.x, pos.y, _p_SurfBar);
    GFX_UTIL::DrawString(_p_Screen, name.c_str(), pos.x + 5, pos.y + 5,
                         playerIx == _playerGuiIndex ? GFX_UTIL_COLOR::Orange
                                                     : GFX_UTIL_COLOR::White,
                         _p_FontText);
}

void TressetteGfx::drawPlayerMarkup() {
    if (_playerWithMarkup >= NUM_PLAYERS) {
        return;
    }
    SDL_Surface* pMarkup = _vctImages[IMG_TOCCA_PLAYER];
    SDL_Rect dest = {_vctMarkupPos[_playerWithMarkup].x,
                     _vctMarkupPos[_playerWithMarkup].y, pMarkup->w,
                     pMarkup->h};
    SDL_BlitSurface(pMarkup, NULL, _p_Screen, &dest);
}

void TressetteGfx::drawCenteredText(const std::string& text, int centerX, int y,
                                    TTF_Font* pFont, const SDL_Color& color) {
    int tx = 0;
    int ty = 0;
    TTF_GetStringSize(pFont, text.c_str(), 0, &tx, &ty);
    GFX_UTIL::DrawString(_p_Screen, text.c_str(), centerX - tx / 2, y, color,
                         pFont);
}

void TressetteGfx::drawScore() {
    const SDL_Rect& rct = _rctScore;
    const bool isExpanded = _p_ExpanderScore->IsExpanded();
    if (isExpanded) {
        // opaque, also behind the expander: the cards of player 2 are below it
        GFX_UTIL::FillRect(
            _p_Screen, rct.x, rct.y - SCORE_EXPANDER_HEIGHT, rct.w,
            rct.h + SCORE_EXPANDER_HEIGHT,
            SDL_MapRGB(SDL_GetPixelFormatDetails(_p_Screen->format), NULL, 10,
                       21, 14));
    } else {
        GFX_UTIL::DrawStaticSpriteEx(_p_Screen, 0, 0, rct.w, rct.h, rct.x,
                                     rct.y, _p_SurfBar);
    }
    _p_ExpanderScore->Draw(_p_Screen);
    GFX_UTIL::DrawRect(_p_Screen, rct.x, rct.y, rct.x + rct.w, rct.y + rct.h,
                       GFX_UTIL_COLOR::Gray);

    const Uint8 teamUs = MatchStateWithScore::GetTeamOfPlayer(_playerGuiIndex);
    const int vctCenterX[] = {rct.x + rct.w / 4, rct.x + 3 * rct.w / 4};
    const int smallLineH = TTF_GetFontHeight(_p_FontText) + 2;
    const int bigLineH = TTF_GetFontHeight(_p_FontMedium);
    const size_t numGiocate =
        _p_MatchStateWithScore->GetNumGiocateInCurrMatch();
    const int separatorY = rct.y + 5 + smallLineH + bigLineH + 4;
    const int goalY = rct.y + rct.h - smallLineH - 5;
    const int maxGiocate =
        isExpanded ? std::max(SCORE_LAST_GIOCATE,
                              (goalY - 4 - (separatorY + 4)) / smallLineH)
                   : SCORE_LAST_GIOCATE;
    const size_t numShown =
        std::min(numGiocate, static_cast<size_t>(maxGiocate));

    for (int i = 0; i < NUM_TEAMS; i++) {
        const Uint8 teamIx = (teamUs + i) % NUM_TEAMS;
        int y = rct.y + 5;
        drawCenteredText(
            shortenText(getScoreName(i == 0), rct.w / 2 - 10, _p_FontText),
            vctCenterX[i], y, _p_FontText, GFX_UTIL_COLOR::White);
        y += smallLineH;
        drawCenteredText(
            std::to_string(_p_MatchStateWithScore->GetPointsPlayer(teamIx)),
            vctCenterX[i], y, _p_FontMedium, GFX_UTIL_COLOR::Orange);
        y += bigLineH + 8;

        // points of the last giocate, the newest first
        for (size_t j = 0; j < numShown; j++) {
            GiocataInfo info;
            if (!_p_MatchStateWithScore->GetGiocataInfo(numGiocate - 1 - j,
                                                        info)) {
                break;
            }
            char buff[32];
            snprintf(buff, sizeof(buff), "%d + %d", info.points[teamIx],
                     info.goodGamePoints[teamIx]);
            drawCenteredText(buff, vctCenterX[i], y, _p_FontText,
                             GFX_UTIL_COLOR::White);
            y += smallLineH;
        }
    }

    GFX_UTIL::DrawStaticLine(_p_Screen, rct.x, separatorY, rct.x + rct.w,
                             separatorY, GFX_UTIL_COLOR::Gray);
    GFX_UTIL::DrawStaticLine(_p_Screen, rct.x, goalY - 4, rct.x + rct.w,
                             goalY - 4, GFX_UTIL_COLOR::Gray);
    GFX_UTIL::DrawStaticLine(_p_Screen, rct.x + rct.w / 2, rct.y,
                             rct.x + rct.w / 2, goalY - 4,
                             GFX_UTIL_COLOR::Gray);
    drawCenteredText(getString(Languages::ID_TRE_GOAL) + ": " +
                         std::to_string(_p_MatchStateWithScore->GetScoreGoal()),
                     rct.x + rct.w / 2, goalY, _p_FontText,
                     GFX_UTIL_COLOR::White);
}

LPErrInApp TressetteGfx::handleMouseDown(SDL_Event* pEvent,
                                         const SDL_Point& targetPos) {
    if (pEvent->button.button == SDL_BUTTON_LEFT) {
        _isCardPressed = playerCardIxOnPoint(targetPos) >= 0;
        pointerDownOnCards(targetPos, pEvent->button.clicks >= 2);
    } else if (pEvent->button.button == SDL_BUTTON_RIGHT) {
        pointerDownOnCards(targetPos, true);
    }
    return NULL;
}

void TressetteGfx::handleMouseMove(SDL_Event* pEvent,
                                   const SDL_Point& targetPos) {
    _lastMousePt = targetPos;
    bool isChanged = false;
    for (int i = 0; i < NUMOFBUTTON; i++) {
        isChanged = _vctBtCmd[i]->MouseMove(pEvent, targetPos) || isChanged;
    }
    isChanged = _p_BtQuit->MouseMove(pEvent, targetPos) || isChanged;
    isChanged = _p_BtNewGame->MouseMove(pEvent, targetPos) || isChanged;
    isChanged =
        _p_BtToggleFullscreen->MouseMove(pEvent, targetPos) || isChanged;
    isChanged = _p_ExpanderScore->MouseMove(pEvent, targetPos) || isChanged;
    if (!isChanged) {
        return;
    }
    if (isAnimating()) {
        // the next frame takes the scene with the new state of the buttons
        g_animInfo.isSceneSaved = false;
    } else {
        drawStaticScene();
    }
}

void TressetteGfx::handleMouseUp(SDL_Event* pEvent,
                                 const SDL_Point& targetPos) {
    if (_isCardPressed) {
        // the click started on a card: it is not a click on a button, also if
        // the pointer is now on one of them
        if (pEvent->button.button == SDL_BUTTON_LEFT) {
            _isCardPressed = false;
        }
        return;
    }
    for (int i = 0; i < NUMOFBUTTON; i++) {
        _vctBtCmd[i]->MouseUp(pEvent, targetPos);
    }
    _p_BtQuit->MouseUp(pEvent, targetPos);
    _p_BtNewGame->MouseUp(pEvent, targetPos);
    _p_BtToggleFullscreen->MouseUp(pEvent, targetPos);
    _p_ExpanderScore->MouseUp(pEvent, targetPos);
}

#if HASTOUCH
void TressetteGfx::handleFingerDown(SDL_Event* pEvent) {
    for (int i = 0; i < NUMOFBUTTON; i++) {
        _vctBtCmd[i]->FingerDown(pEvent);
    }
    _p_BtQuit->FingerDown(pEvent);
    _p_BtNewGame->FingerDown(pEvent);
    _p_BtToggleFullscreen->FingerDown(pEvent);
    _p_ExpanderScore->FingerDown(pEvent);

    SDL_Point pt;
    GameSettings::GetSettings()->GetTouchPoint(pEvent->tfinger, &pt);
    // a double tap needs no special case: the first tap selects the card and
    // the second one plays it
    pointerDownOnCards(pt, false);
}
#endif

int TressetteGfx::playerCardIxOnPoint(const SDL_Point& pt) {
    // the cards overlap: the last one is on top
    for (int i = NUM_CARDS_HAND - 1; i >= 0; i--) {
        CardGfx& card = _vctHandCards[_playerGuiIndex][i];
        if (card.State != CardGfx::CSW_ST_VISIBLE) {
            continue;
        }
        // the selected card keeps also the place it has left, so that a second
        // click in the same point always finds it
        const bool isInOldPlace =
            i == _selectedCardIx &&
            card.MouseInCard(pt.x, pt.y - selectedCardRaise());
        if (isInOldPlace || card.MouseInCard(pt.x, pt.y)) {
            return i;
        }
    }
    return -1;
}

bool TressetteGfx::canPlayCard(int cardIx) {
    return _state == eState::IN_GAME && _isPlayerCanPlay && cardIx >= 0 &&
           cardIx < NUM_CARDS_HAND &&
           _vctHandCards[_playerGuiIndex][cardIx].State ==
               CardGfx::CSW_ST_VISIBLE;
}

void TressetteGfx::pointerDownOnCards(const SDL_Point& pt, bool isPlayNow) {
    const int cardIx = playerCardIxOnPoint(pt);
    if (!canPlayCard(cardIx)) {
        return;
    }
    if (isPlayNow || cardIx == _selectedCardIx) {
        playCard(cardIx);
    } else {
        selectCard(cardIx);
    }
}

void TressetteGfx::selectCard(int cardIx) {
    if (!_p_TressetteCore->IsCardAdmitted(_playerGuiIndex,
                                          _vctPlayerCardSpecs[cardIx])) {
        showWrongCard(cardIx);
        return;
    }
    clearSelection();
    _selectedCardIx = cardIx;
    const SDL_Point pos = handCardPos(_playerGuiIndex, cardIx);
    _vctHandCards[_playerGuiIndex][cardIx].SetCardLoc(
        pos.x, pos.y - selectedCardRaise());
    enableCmds();
    drawStaticScene();
}

void TressetteGfx::clearSelection() {
    if (_selectedCardIx < 0) {
        return;
    }
    const SDL_Point pos = handCardPos(_playerGuiIndex, _selectedCardIx);
    _vctHandCards[_playerGuiIndex][_selectedCardIx].SetCardLoc(pos.x, pos.y);
    _selectedCardIx = -1;
}

void TressetteGfx::showWrongCard(int cardIx) {
    _wrongCardIx = cardIx;
    _wrongCardTicks = SDL_GetTicks();
    _p_MusicMgr->PlayEffect(MusicManager::SND_EFC_CARDFALSE);
    drawStaticScene();
}

void TressetteGfx::iterateWrongCard() {
    if (_wrongCardIx < 0 || SDL_GetTicks() - _wrongCardTicks < WRONG_CARD_MS) {
        return;
    }
    _wrongCardIx = -1;
    if (isAnimating()) {
        g_animInfo.isSceneSaved = false;
    } else if (_state == eState::IN_GAME || _state == eState::DELAY_ACTION) {
        drawStaticScene();
    }
}

void TressetteGfx::playCard(int cardIx) {
    if (!canPlayCard(cardIx)) {
        return;
    }
    sendCardToCore(cardIx);
}

void TressetteGfx::sendCardToCore(int cardIx) {
    // before the call: the core notifies ALG_PlayerHasPlayed inside it
    _isPlayerCanPlay = false;
    if (!_p_CoreGame->PlayCard(_playerGuiIndex, _vctPlayerCardSpecs[cardIx])) {
        _isPlayerCanPlay = true;
        showWrongCard(cardIx);
    }
}

void TressetteGfx::announce(Uint8 playerIx, const std::string& text,
                            Uint64 delayMs) {
    _vctBalloonTexts[playerIx].push_back(text);
    startDelay(delayMs);
    iterateBalloons();
}

// A balloon shows one text at a time: a player can declare more good games
void TressetteGfx::iterateBalloons() {
    const Uint64 now = SDL_GetTicks();
    bool isChanged = false;
    for (int i = 0; i < NUM_PLAYERS; i++) {
        std::deque<std::string>& texts = _vctBalloonTexts[i];
        if (!texts.empty() && (!_vctBalloon[i]->IsVisible() ||
                               now - _vctBalloonTicks[i] >= BALLOON_MIN_MS)) {
            _vctBalloon[i]->StartShow(texts.front().c_str(), BALLOON_SHOW_MS);
            _vctBalloonTicks[i] = now;
            texts.pop_front();
            startDelay(ANNOUNCE_DELAY_MS);
        }
        isChanged = _vctBalloon[i]->Iterate() || isChanged;
    }
    if (isChanged) {
        drawStaticScene();
    }
}

bool TressetteGfx::isAnnouncementPending() const {
    for (int i = 0; i < NUM_PLAYERS; i++) {
        if (!_vctBalloonTexts[i].empty()) {
            return true;
        }
    }
    return false;
}

void TressetteGfx::clearBalloons() {
    for (int i = 0; i < NUM_PLAYERS; i++) {
        _vctBalloonTexts[i].clear();
        _vctBalloon[i]->Disable();
    }
}

void TressetteGfx::enableCmds() {
    SDL_assert(_selectedCardIx >= 0);
    VCT_COMMANDS vctCommands;
    _p_CoreGame->GetAdmittedCommands(vctCommands, _playerGuiIndex,
                                     _vctPlayerCardSpecs[_selectedCardIx]);
    SDL_assert(vctCommands.size() <= NUMOFBUTTON);
    hideCmds();
    for (size_t i = 0; i < vctCommands.size() && i < NUMOFBUTTON; i++) {
        _vctCmdSay[i] = vctCommands[i];
        _vctBtCmd[i]->SetButtonText(
            getString(sayToStringId(vctCommands[i], _variant)).c_str());
        _vctBtCmd[i]->Enable(true);
        _vctBtCmd[i]->SetVisibleState(ButtonGfx::VISIBLE);
        // a hidden button does not follow the mouse
        _vctBtCmd[i]->MouseMove(NULL, _lastMousePt);
    }
    if (vctCommands.empty()) {
        _cmdsHint = getNoCmdsHint();
    }
}

// Breda has no signals only in the last trick, where no variant has them
std::string TressetteGfx::getNoCmdsHint() const {
    if (_p_MatchStateWithScore->GetManoRound() >= NUM_HANDS - 1) {
        return "";
    }
    const bool isOnlyFirst = _variant == VR_CHITARELLA || _variant == VR_ROMANA;
    const bool isFirst = _p_MatchStateWithScore->GetCurrNumCardPlayed() == 0;
    return getString(isOnlyFirst && !isFirst ? Languages::ID_TRE_HINT_ONLYFIRST
                                             : Languages::ID_TRE_HINT_NOSIGNAL);
}

void TressetteGfx::hideCmds() {
    _cmdsHint.clear();
    for (int i = 0; i < NUMOFBUTTON; i++) {
        _vctBtCmd[i]->Enable(false);
        _vctBtCmd[i]->SetVisibleState(ButtonGfx::INVISIBLE);
    }
}

void TressetteGfx::ButCmdClicked(int buttonIx) {
    if (buttonIx < 0 || buttonIx >= NUMOFBUTTON ||
        !canPlayCard(_selectedCardIx)) {
        return;
    }
    // The core admits a signal only before the card. The signal starts a delay,
    // so the card does not pass from playCard, that waits for the end of it
    if (_p_CoreGame->Say(_playerGuiIndex, _vctCmdSay[buttonIx],
                         _vctPlayerCardSpecs[_selectedCardIx])) {
        sendCardToCore(_selectedCardIx);
    }
}

void TressetteGfx::BtQuitClick() {
    _stateAfterYes = eState::FADING_OUT;
    _stateAfterNo = _state;
    _state = eState::IN_MSGBOX;
    showMsgBox({getString(Languages::ASK_QUIT)}, true);
}

void TressetteGfx::BtNewGameClick() {
    _stateAfterNo = _state;
    _state = eState::ASK_FOR_NEW_GAME;
}

void TressetteGfx::BtToggleFullscreenClick() {
    const bool isFullscreen =
        (SDL_GetWindowFlags(_p_Window) & SDL_WINDOW_FULLSCREEN) != 0;
    SDL_SetWindowFullscreen(_p_Window, !isFullscreen);
    _p_BtToggleFullscreen->SetButtonText(isFullscreen ? "🗖" : "✕");
    if (isAnimating()) {
        g_animInfo.isSceneSaved = false;
    } else {
        drawStaticScene();
    }
}

void TressetteGfx::ExpanderScoreClick() {
    placeScore();
    // the expander has moved away from the pointer
    _p_ExpanderScore->MouseMove(NULL, _lastMousePt);
    if (isAnimating()) {
        g_animInfo.isSceneSaved = false;
    } else {
        drawStaticScene();
    }
}

void TressetteGfx::showMsgBox(const std::vector<std::string>& vctLines,
                              bool isYesNo) {
    delete _p_MsgBox;
    _p_MsgBox = new MesgBoxGfx();

    const int numLines = static_cast<int>(vctLines.size());
    int textHeight = 0;
    int textWidth = 0;
    for (const std::string& line : vctLines) {
        int tx = 0;
        int ty = 0;
        TTF_GetStringSize(_p_FontMedium, line.c_str(), 0, &tx, &ty);
        textWidth = std::max(textWidth, tx);
        textHeight = std::max(textHeight, ty);
    }
    SDL_Rect rctBox;
    rctBox.w = std::min(_p_Screen->w - 20, std::max(textWidth + 40, 500));
    rctBox.h = std::max(130, numLines * textHeight + 80);
    rctBox.x = (_p_Screen->w - rctBox.w) / 2;
    rctBox.y = (_p_Screen->h - rctBox.h) / 2;

    _p_MsgBox->ChangeAlpha(220);
    LPErrInApp err = _p_MsgBox->Initialize(
        &rctBox, _p_Screen, _p_FontMedium,
        isYesNo ? MesgBoxGfx::TY_MB_YES_NO : MesgBoxGfx::TY_MBOK,
        _fnUpdateScreen);
    SDL_assert(err == NULL);

    SDL_BlitSurface(_p_Screen, NULL, _p_MsgBoxBackground, NULL);
    if (numLines > 1) {
        for (const std::string& line : vctLines) {
            _p_MsgBox->AddLineText(line.c_str());
        }
    }
    const std::string button1 =
        getString(isYesNo ? Languages::ID_YES : Languages::ID_OK);
    const std::string button2 = getString(Languages::ID_NO);
    _p_MsgBox->Show(_p_MsgBoxBackground, button1.c_str(), button2.c_str(),
                    numLines == 1 ? vctLines[0].c_str() : "");
}

std::string TressetteGfx::getString(Languages::eStringID id) const {
    return GameSettings::GetSettings()->GetLanguageMan()->GetStringId(id);
}

std::string TressetteGfx::getTeamName(Uint8 teamIx) const {
    return _p_TressetteCore->GetPlayer(teamIx)->GetName() + " " +
           getString(Languages::ID_TRE_AND) + " " +
           _p_TressetteCore->GetPlayer(teamIx + NUM_TEAMS)->GetName();
}

// In the score a team has the name of one player, as in SDL2: the gui player,
// and for the opponents the player on the left
std::string TressetteGfx::getScoreName(bool isUs) const {
    const Uint8 playerIx =
        isUs ? _playerGuiIndex : (_playerGuiIndex + PLAYER4) % NUM_PLAYERS;
    return _p_TressetteCore->GetPlayer(playerIx)->GetName();
}

std::string TressetteGfx::getTeamPointsText(Languages::eStringID labelId,
                                            int pointsUs,
                                            int pointsThem) const {
    char buff[256];
    snprintf(buff, sizeof(buff), "%s: %s %d, %s %d", getString(labelId).c_str(),
             getScoreName(true).c_str(), pointsUs, getScoreName(false).c_str(),
             pointsThem);
    return buff;
}

void TressetteGfx::hideAllHands() {
    for (int i = 0; i < NUM_PLAYERS; i++) {
        for (int j = 0; j < NUM_CARDS_HAND; j++) {
            _vctHandCards[i][j].State = CardGfx::CSW_ST_INVISIBLE;
        }
    }
}

// I_ALG_Player interface - start
void TressetteGfx::ALG_NewGiocata(const VCT_CARDSPEC& vctCards,
                                  Uint8 playerStartIx) {
    SDL_assert(vctCards.size() == NUM_CARDS_HAND);
    resetPendingActions();
    hideCmds();

    VCT_CARDSPEC vctSorted = vctCards;
    std::sort(vctSorted.begin(), vctSorted.end(),
              [](const CardSpec& a, const CardSpec& b) {
                  if (a.GetSuit() != b.GetSuit()) {
                      return a.GetSuit() < b.GetSuit();
                  }
                  return a.GetRank() > b.GetRank();
              });
    hideAllHands();
    for (CardGfx& card : _vctTableCards) {
        card.State = CardGfx::CSW_ST_INVISIBLE;
    }
    for (size_t j = 0; j < vctSorted.size() && j < NUM_CARDS_HAND; j++) {
        _vctPlayerCardSpecs[j] = vctSorted[j];
        LPErrInApp err =
            setCardSpec(_vctHandCards[_playerGuiIndex][j], vctSorted[j]);
        SDL_assert(err == NULL);
    }
    _playerWithMarkup = playerStartIx;
    animateBeginGiocata();
}

LPErrInApp TressetteGfx::ALG_HaveToPlay() {
    _isPlayerCanPlay = true;
    _playerWithMarkup = _playerGuiIndex;
    if (_p_MatchStateWithScore->GetManoRound() == 0) {
        declareGoodGames();
    }
    // the commands appear when a card is selected
    drawStaticScene();
    return NULL;
}

void TressetteGfx::declareGoodGames() {
    VCT_CARDSPEC vctCards(_vctPlayerCardSpecs,
                          _vctPlayerCardSpecs + NUM_CARDS_HAND);
    VCT_GOODGAMEDETAIL vctGoodGames;
    AlgSupport::GetAvailbDeclGoodGames(vctCards, vctGoodGames);
    for (const GoodGameDetail& detail : vctGoodGames) {
        // refused by the core when the good games are disabled
        _p_CoreGame->DeclareGoodGame(_playerGuiIndex, detail.goodGame,
                                     detail.suitIx);
    }
}

void TressetteGfx::ALG_PlayerHasPlayed(Uint8 playerIx,
                                       const CardSpec& cardSpec) {
    const bool isTrickOver =
        _p_MatchStateWithScore->GetCurrNumCardPlayed() == NUM_CARDS_PLAYED;
    _playerWithMarkup =
        isTrickOver ? static_cast<Uint8>(NOT_VALID_INDEX)
                    : _p_TressetteCore->GetPlayerInPlaying()->GetIndex();

    const bool isGuiPlayer = playerIx == _playerGuiIndex;
    int cardIx = -1;
    for (int i = 0; i < NUM_CARDS_HAND; i++) {
        const CardGfx& card = _vctHandCards[playerIx][i];
        if (isGuiPlayer ? _vctPlayerCardSpecs[i] == cardSpec
                        : card.State == CardGfx::CSW_ST_BACK) {
            cardIx = i;
            if (isGuiPlayer) {
                break;
            }
        }
    }
    SDL_assert(cardIx >= 0);
    LPErrInApp err = setCardSpec(_vctTableCards[playerIx], cardSpec);
    SDL_assert(err == NULL);
    if (cardIx < 0 || err != NULL) {
        return;
    }
    if (isGuiPlayer) {
        _isPlayerCanPlay = false;
        hideCmds();
    }
    _p_MusicMgr->PlayEffect(MusicManager::SND_EFC_CLICK);
    _vctHandCards[playerIx][cardIx].State = CardGfx::CSW_ST_INVISIBLE;
    animatePlayCard(playerIx, _vctHandCards[playerIx][cardIx]);
    if (isGuiPlayer) {
        // after the start of the animation, that begins from the raised card
        clearSelection();
    }
}

void TressetteGfx::ALG_PLayerDeclareGoodGame(Uint8 playerIx,
                                             eDeclGoodGame goodGame,
                                             Uint8 suitIx) {
    std::string text = getString(goodGameToStringId(goodGame));
    if (suitIx < NUM_SUITS) {
        if (goodGame != NAPOLETANA) {
            text += " " + getString(_variant == VR_ROMANA
                                        ? Languages::ID_TRE_GG_MENO
                                        : Languages::ID_TRE_GG_SENZA);
        }
        text += " " + getString(suitToStringId(suitIx));
    }
    announce(playerIx, text, ANNOUNCE_DELAY_MS);
}

void TressetteGfx::ALG_PlayerHasSaid(Uint8 playerIx, eSayPlayer eSay) {
    if (playerIx == _playerGuiIndex) {
        // only one signal in a trick
        hideCmds();
    }
    announce(playerIx, getString(sayToStringId(eSay, _variant)),
             ANNOUNCE_DELAY_MS);
}

void TressetteGfx::ALG_ManoEnd(I_MatchScore* pScore) {
    _isPlayerCanPlay = false;
    hideCmds();
    _playerWithMarkup = pScore->IsGiocataEnd()
                            ? static_cast<Uint8>(NOT_VALID_INDEX)
                            : pScore->GetManoWinner();
    SDL_assert(_state == eState::IN_GAME);
    animateManoEnd(pScore->GetManoWinner());
}

// It can arrive in the same NextAction call of ALG_ManoEnd: the message box is
// shown when the animation is over
void TressetteGfx::ALG_GiocataEnd(I_MatchScore* pScore) {
    const Uint8 teamUs = MatchStateWithScore::GetTeamOfPlayer(_playerGuiIndex);
    const Uint8 teamThem = (teamUs + 1) % NUM_TEAMS;
    GiocataInfo info;
    if (!_p_MatchStateWithScore->GetGiocataInfo(
            _p_MatchStateWithScore->GetNumGiocateInCurrMatch() - 1, info)) {
        SDL_assert(0);
        return;
    }
    _vctGiocataEndLines.clear();
    _vctGiocataEndLines.push_back(getString(Languages::ID_INV_GIOCWIN) + " " +
                                  getTeamName(pScore->GetGiocataWinner()));
    _vctGiocataEndLines.push_back(" ");
    // In Romana the good games can end the match after the first trick: the
    // other cards are not played
    const bool isEarlyEnd = pScore->GetManoRound() < NUM_HANDS;
    if (isEarlyEnd) {
        hideAllHands();
    } else {
        _vctGiocataEndLines.push_back(
            getTeamPointsText(Languages::ID_TRE_PUNTIGIOCATA,
                              info.points[teamUs], info.points[teamThem]));
    }
    if (isEarlyEnd || TressetteSettings::IsGoodGamesEnabled()) {
        _vctGiocataEndLines.push_back(getTeamPointsText(
            Languages::ID_TRE_PUNTIACCUSE, info.goodGamePoints[teamUs],
            info.goodGamePoints[teamThem]));
    }
    _vctGiocataEndLines.push_back(getTeamPointsText(
        Languages::ID_TRE_PUNTITOT, pScore->GetPointsPlayer(teamUs),
        pScore->GetPointsPlayer(teamThem)));
    _vctGiocataEndLines.push_back(" ");
    _vctGiocataEndLines.push_back(
        getString(Languages::ID_TRE_GOAL) + ": " +
        std::to_string(_p_MatchStateWithScore->GetScoreGoal()));
}

void TressetteGfx::ALG_MatchEnd(I_MatchScore* pScore) {
    const Uint8 teamWinnerIx = pScore->GetMatchWinner();
    const Uint8 teamLoserIx = (teamWinnerIx + 1) % NUM_TEAMS;
    LPErrInApp err = saveMatchHighScore(teamWinnerIx);
    if (err != NULL) {
        TRACE("Unable to save the high score: %s\n", err->ErrorText.c_str());
    }
    _isPlayerCanPlay = false;
    _playerWithMarkup = NOT_VALID_INDEX;

    char buff[256];
    snprintf(buff, sizeof(buff), "%s %s %d : %d",
             getTeamName(teamWinnerIx).c_str(),
             getString(Languages::ID_TRE_WINNERS).c_str(),
             pScore->GetPointsPlayer(teamWinnerIx),
             pScore->GetPointsPlayer(teamLoserIx));
    drawStaticScene();

    const bool isWinner =
        teamWinnerIx == MatchStateWithScore::GetTeamOfPlayer(_playerGuiIndex);
    _stateAfter = isWinner ? eState::START_VICTORY : eState::ASK_FOR_NEW_GAME;
    _stateAfterVictory = eState::IN_GAME;
    _stateAfterNo = eState::IN_GAME;
    _state = eState::IN_MSGBOX;
    showMsgBox({getString(Languages::ID_INV_MATCHEND), " ", buff}, false);
}
// I_ALG_Player interface - end

LPErrInApp TressetteGfx::saveMatchHighScore(Uint8 teamWinnerIx) {
    if (_p_HighScoreGfx == NULL) {
        return ERR_UTIL::ErrorCreate("High score not initialized");
    }
    for (Uint8 i = 0; i < NUM_PLAYERS; i++) {
        const std::string name = _p_TressetteCore->GetPlayer(i)->GetName();
        const bool isWinner =
            MatchStateWithScore::GetTeamOfPlayer(i) == teamWinnerIx;
        LPErrInApp err = isWinner ? _p_HighScoreGfx->SaveScoreWin(name)
                                  : _p_HighScoreGfx->SaveScoreLost(name);
        if (err != NULL) {
            return err;
        }
    }
    return NULL;
}
