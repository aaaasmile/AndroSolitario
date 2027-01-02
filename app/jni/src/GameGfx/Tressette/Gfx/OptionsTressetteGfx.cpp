#include "OptionsTressetteGfx.h"

#include <SDL3_image/SDL_image.h>

#include "CompGfx/ButtonGfx.h"
#include "CompGfx/CheckBoxGfx.h"
#include "CompGfx/ComboGfx.h"
#include "CompGfx/KeyboardGfx.h"
#include "CompGfx/TextInputGfx.h"
#include "DeckLoader.h"
#include "GfxUtil.h"
#include "MusicManager.h"
#include "TressetteSettings.h"

using namespace tressette;

static const int CTRL_WIDTH = 220;
static const int CTRL_HEIGHT = 36;
static const int HEADER_HEIGHT = 30;
static const int LABEL_OFFSET_Y = 25;
static const int LEFT_COLUMN_X = 40;
static const int RIGHT_COLUMN_X = 390;
static const int FIRST_ROW_Y = 70;
static const int NAME_ROW_HEIGHT = 66;
static const size_t MAX_NAME_LENGTH = 20;
static const int BACKGROUND_IMAGE_IX = 0;
static const int BACKGROUND_GREEN_IX = 1;
// the index in the combo is the value of eVariant
static const Languages::eStringID g_VariantNames[NUM_VARIANTS] = {
    Languages::ID_TRE_VR_BREDA, Languages::ID_TRE_VR_NEUTRA,
    Languages::ID_TRE_VR_CHITARELLA, Languages::ID_TRE_VR_ROMANA};
static const float TAROCK_SCALE_FACTOR = 0.7f;

static const Languages::eStringID g_NameLabels[NUM_PLAYERS] = {
    Languages::ID_TRE_OPT_YOU, Languages::ID_TRE_OPT_RIGHT,
    Languages::ID_TRE_OPT_PARTNER, Languages::ID_TRE_OPT_LEFT};

bool OptionsTressetteGfx::OptionValues::operator==(
    const OptionValues& r) const {
    for (int i = 0; i < NUM_PLAYERS; i++) {
        if (names[i] != r.names[i]) {
            return false;
        }
    }
    return langIx == r.langIx && deckIx == r.deckIx &&
           backgroundIx == r.backgroundIx && goalIx == r.goalIx &&
           variantIx == r.variantIx && isMusicEnabled == r.isMusicEnabled &&
           isGoodGamesEnabled == r.isGoodGamesEnabled;
}

OptionsTressetteGfx::OptionsTressetteGfx() {
    _rctOptBox = {0, 0, 0, 0};
    _p_SurfBar = NULL;
    _p_Screen = NULL;
    _p_ShadowSrf = NULL;
    _p_SceneBackground = NULL;
    _p_FontText = NULL;
    _p_FontCtrl = NULL;
    _p_Window = NULL;
    _p_GameSettings = GameSettings::GetSettings();
    _p_MusicManager = NULL;
    _p_ButtonOK = NULL;
    _p_BtToggleKeyboard = NULL;
    _rctBtKeyboard = {0, 0, 0, 0};
    _p_CheckMusic = NULL;
    _p_CheckGoodGames = NULL;
    _p_ComboLang = NULL;
    _p_ComboDeck = NULL;
    _p_ComboBackground = NULL;
    _p_ComboGoal = NULL;
    _p_ComboVariant = NULL;
    _lastVariantIx = VR_BREDA;
    _goalIxBeforeRomana = TressetteSettings::GetIndexOfScoreGoal(SCORE_GOAL);
    _p_KeyboardGfx = NULL;
    for (int i = 0; i < NUM_PLAYERS; i++) {
        _vctNameInput[i] = NULL;
    }
    for (int i = 0; i < eDeckType::NUM_OF_DECK; i++) {
        _vctDeckLoader[i] = NULL;
    }
    _fnUpdateScreen.tc = NULL;
    _fnUpdateScreen.self = NULL;
    _isInProgress = false;
    _isMouseDownRec = false;
    _isKeyboardCloseRequested = false;
}

OptionsTressetteGfx::~OptionsTressetteGfx() {
    deleteControls();
    for (int i = 0; i < eDeckType::NUM_OF_DECK; i++) {
        delete _vctDeckLoader[i];
    }
}

void OptionsTressetteGfx::deleteControls() {
    delete _p_ButtonOK;
    _p_ButtonOK = NULL;
    delete _p_BtToggleKeyboard;
    _p_BtToggleKeyboard = NULL;
    _rctBtKeyboard = {0, 0, 0, 0};
    delete _p_CheckMusic;
    _p_CheckMusic = NULL;
    delete _p_CheckGoodGames;
    _p_CheckGoodGames = NULL;
    delete _p_ComboLang;
    _p_ComboLang = NULL;
    delete _p_ComboDeck;
    _p_ComboDeck = NULL;
    delete _p_ComboBackground;
    _p_ComboBackground = NULL;
    delete _p_ComboGoal;
    _p_ComboGoal = NULL;
    delete _p_ComboVariant;
    _p_ComboVariant = NULL;
    delete _p_KeyboardGfx;
    _p_KeyboardGfx = NULL;
    for (int i = 0; i < NUM_PLAYERS; i++) {
        delete _vctNameInput[i];
        _vctNameInput[i] = NULL;
    }
    SDL_DestroySurface(_p_SurfBar);
    _p_SurfBar = NULL;
    SDL_DestroySurface(_p_ShadowSrf);
    _p_ShadowSrf = NULL;
}

static void fncBind_ButtonClicked(void* self, int iVal) {
    OptionsTressetteGfx* pOptionsGfx = (OptionsTressetteGfx*)self;
    switch (iVal) {
        case OptionsTressetteGfx::MYIDOK:
            pOptionsGfx->OptionsEnd();
            break;
        case OptionsTressetteGfx::MYIDKYB:
            pOptionsGfx->ToggleScreenKeyboard();
            break;
        default:
            break;
    }
}

ClickCb OptionsTressetteGfx::prepClickCb() {
    static VClickCb const tc = {.Click = (&fncBind_ButtonClicked)};
    return (ClickCb){.tc = &tc, .self = this};
}

static void fncBind_CheckboxMusicClicked(void* self, bool state) {
    ((OptionsTressetteGfx*)self)->CheckboxMusicClicked(state);
}

CheckboxClickCb OptionsTressetteGfx::prepCheckBoxClickMusic() {
    static VCheckboxClickCb const tc = {.Click =
                                            (&fncBind_CheckboxMusicClicked)};
    return (CheckboxClickCb){.tc = &tc, .self = this};
}

static void fncBind_KeyboardClick(void* self, const char* text) {
    ((OptionsTressetteGfx*)self)->TextFromKeyboard(text);
}

ClickKeyboardCb OptionsTressetteGfx::prepareClickKeyboardCb() {
    static VClickKeyboardCb const tc = {.ClickKey = (&fncBind_KeyboardClick)};
    return (ClickKeyboardCb){.tc = &tc, .self = this};
}

void OptionsTressetteGfx::createCombo(ComboGfx** ppCombo, int id, int x,
                                      int y) {
    SDL_Rect rct = {x, y, CTRL_WIDTH, CTRL_HEIGHT};
    ClickCb nullCb = {NULL, NULL};
    *ppCombo = new ComboGfx();
    (*ppCombo)->Initialize(&rct, _p_Screen, _p_FontText, id, _fnUpdateScreen,
                           nullCb);
    (*ppCombo)->SetVisibleState(ComboGfx::VISIBLE);
}

void OptionsTressetteGfx::createCheckBox(CheckBoxGfx** ppCheckBox, int id,
                                         int x, int y,
                                         CheckboxClickCb& clickCb) {
    SDL_Rect rct = {x, y, CTRL_WIDTH, CTRL_HEIGHT};
    *ppCheckBox = new CheckBoxGfx();
    (*ppCheckBox)->Initialize(&rct, _p_Screen, _p_FontText, id, clickCb);
    (*ppCheckBox)->SetVisibleState(CheckBoxGfx::VISIBLE);
}

LPErrInApp OptionsTressetteGfx::Initialize(SDL_Surface* pScreen,
                                           UpdateScreenCb& fnUpdateScreen,
                                           OptionDelegator& optDlg,
                                           SDL_Window* pWindow) {
    if (pScreen == NULL) {
        return ERR_UTIL::ErrorCreate("pScreen is null");
    }
    deleteControls();

    _p_Screen = pScreen;
    _p_Window = pWindow;
    _optDlgt = optDlg;
    _fnUpdateScreen = fnUpdateScreen;
    _p_MusicManager = _p_GameSettings->GetMusicManager();
    _p_FontCtrl = _p_GameSettings->GetFontDjvBig();
    _p_FontText = _p_GameSettings->GetFontDjvMedium();

    _rctOptBox.w = 680;
    _rctOptBox.h = 620;
    _rctOptBox.x = (pScreen->w - _rctOptBox.w) / 2;
    _rctOptBox.y = (pScreen->h - _rctOptBox.h) / 2;

    _p_SurfBar = GFX_UTIL::SDL_CreateRGBSurface(_rctOptBox.w, _rctOptBox.h, 32,
                                                0, 0, 0, 0);
    _p_ShadowSrf = GFX_UTIL::SDL_CreateRGBSurface(_p_Screen->w, _p_Screen->h,
                                                  32, 0, 0, 0, 0);
    if (_p_SurfBar == NULL || _p_ShadowSrf == NULL) {
        return ERR_UTIL::ErrorCreate("Cannot create options surface: %s\n",
                                     SDL_GetError());
    }
    SDL_FillSurfaceRect(
        _p_SurfBar, NULL,
        SDL_MapRGB(SDL_GetPixelFormatDetails(_p_SurfBar->format), NULL, 10, 10,
                   10));
    SDL_SetSurfaceBlendMode(_p_SurfBar, SDL_BLENDMODE_BLEND);
    SDL_SetSurfaceAlphaMod(_p_SurfBar, 120);

    const int leftX = _rctOptBox.x + LEFT_COLUMN_X;
    const int rightX = _rctOptBox.x + RIGHT_COLUMN_X;
    const int firstRowY = _rctOptBox.y + FIRST_ROW_Y;

    CheckboxClickCb musicCb = prepCheckBoxClickMusic();
    CheckboxClickCb nullCheckboxCb = {NULL, NULL};
    createCombo(&_p_ComboLang, MYIDCOMBOLANG, leftX, firstRowY);
    createCheckBox(&_p_CheckMusic, MYIDMUSICCHK, leftX, firstRowY + 56,
                   musicCb);
    createCombo(&_p_ComboBackground, MYIDCOMBOBACK, leftX, firstRowY + 122);
    createCombo(&_p_ComboGoal, MYIDCOMBOGOAL, leftX, firstRowY + 198);
    createCheckBox(&_p_CheckGoodGames, MYIDGOODGAMESCHK, leftX, firstRowY + 254,
                   nullCheckboxCb);
    createCombo(&_p_ComboDeck, MYIDCOMBODECK, leftX, firstRowY + 320);
    createCombo(&_p_ComboVariant, MYIDCOMBOVARIANT, rightX, firstRowY + 320);

    for (int i = 0; i < NUM_PLAYERS; i++) {
        SDL_Rect rctName = {rightX, firstRowY + i * NAME_ROW_HEIGHT, CTRL_WIDTH,
                            CTRL_HEIGHT};
        _vctNameInput[i] = new TextInputGfx();
        _vctNameInput[i]->Initialize(&rctName, _p_Screen, _p_FontText,
                                     _p_Window);
        _vctNameInput[i]->SetVisibleState(TextInputGfx::VISIBLE);
    }

    ClickCb cbBtClicked = prepClickCb();
    // just below the last name: the label of the variant follows
    _rctBtKeyboard = {rightX, firstRowY + NUM_PLAYERS * NAME_ROW_HEIGHT - 16,
                      60, 34};
    _p_BtToggleKeyboard = new ButtonGfx();
    _p_BtToggleKeyboard->InitializeAsSymbol(&_rctBtKeyboard, _p_Screen,
                                            _p_GameSettings->GetFontSymb(),
                                            MYIDKYB, cbBtClicked);
    _p_BtToggleKeyboard->SetButtonText("⌨");
    _p_BtToggleKeyboard->SetVisibleState(ButtonGfx::VISIBLE);

    SDL_Rect rctOk = {_rctOptBox.x + _rctOptBox.w - 120 - 40,
                      _rctOptBox.y + _rctOptBox.h - 34 - 30, 120, 34};
    _p_ButtonOK = new ButtonGfx();
    _p_ButtonOK->Initialize(&rctOk, _p_Screen, _p_FontText, MYIDOK,
                            cbBtClicked);
    _p_ButtonOK->SetVisibleState(ButtonGfx::VISIBLE);

    if (_vctDeckLoader[0] == NULL) {
        LPErrInApp err = loadDecks();
        if (err != NULL) {
            return err;
        }
    }
    placeDeckCards();
    return NULL;
}

LPErrInApp OptionsTressetteGfx::loadDecks() {
    // re, fante and sei
    const int sampleCards[] = {9, 7, 5};
    for (int i = 0; i < eDeckType::NUM_OF_DECK; i++) {
        DeckType deckType;
        LPErrInApp err = deckType.SetTypeIndex(i);
        if (err != NULL) {
            return err;
        }
        _vctDeckLoader[i] = new DeckLoader();
        err = _vctDeckLoader[i]->LoadCardPac(deckType);
        if (err != NULL) {
            return err;
        }
        for (int j = 0; j < 3; j++) {
            CardGfx& card = _vctDeckCards[i][j];
            err = card.SetIdx(
                TressetteSettings::GetCardIndexInDeck(sampleCards[j], deckType),
                deckType);
            if (err != NULL) {
                return err;
            }
            card.SetWidth(_vctDeckLoader[i]->GetCardWidth());
            card.SetHeight(_vctDeckLoader[i]->GetCardHeight());
            card.SetDeckSurface(_vctDeckLoader[i]->GetDeckSurface());
            if (deckType.GetType() == eDeckType::TAROCK_PIEMONT) {
                card.SetScaleFactor(TAROCK_SCALE_FACTOR);
            }
        }
    }
    return NULL;
}

void OptionsTressetteGfx::placeDeckCards() {
    const int cardsY = _p_ComboDeck->PosY() + _p_ComboDeck->Height() + 20;
    for (int i = 0; i < eDeckType::NUM_OF_DECK; i++) {
        int cardX = _p_ComboDeck->PosX();
        for (int j = 0; j < 3; j++) {
            _vctDeckCards[i][j].SetCardLoc(cardX, cardsY);
            cardX += _vctDeckCards[i][j].Width() + 10;
        }
    }
}

OptionsTressetteGfx::OptionValues OptionsTressetteGfx::valuesFromSettings()
    const {
    OptionValues values;
    values.langIx = _p_GameSettings->CurrentLanguage;
    values.deckIx = _p_GameSettings->DeckTypeVal.GetTypeIndex();
    values.backgroundIx =
        _p_GameSettings->BackgroundType == BackgroundTypeEnum::Green
            ? BACKGROUND_GREEN_IX
            : BACKGROUND_IMAGE_IX;
    values.goalIx = TressetteSettings::GetIndexOfScoreGoal(
        TressetteSettings::GetScoreGoal());
    values.variantIx = TressetteSettings::GetVariant();
    values.isMusicEnabled = _p_GameSettings->MusicEnabled;
    values.isGoodGamesEnabled = TressetteSettings::IsGoodGamesEnabled();
    for (Uint8 i = 0; i < NUM_PLAYERS; i++) {
        values.names[i] = TressetteSettings::GetPlayerName(i);
    }
    return values;
}

OptionsTressetteGfx::OptionValues OptionsTressetteGfx::valuesFromControls()
    const {
    OptionValues values;
    values.langIx = _p_ComboLang->GetSelectedIndex();
    values.deckIx = _p_ComboDeck->GetSelectedIndex();
    values.backgroundIx = _p_ComboBackground->GetSelectedIndex();
    values.goalIx = _p_ComboGoal->GetSelectedIndex();
    values.variantIx = _p_ComboVariant->GetSelectedIndex();
    values.isMusicEnabled = _p_CheckMusic->GetCheckState();
    values.isGoodGamesEnabled = _p_CheckGoodGames->GetCheckState();
    for (int i = 0; i < NUM_PLAYERS; i++) {
        values.names[i] = _vctNameInput[i]->GetText();
    }
    return values;
}

void OptionsTressetteGfx::valuesToControls(const OptionValues& values) {
    setControlLocalCaptions();
    _p_ComboLang->SelectIndex(values.langIx);
    _p_ComboBackground->SelectIndex(values.backgroundIx);

    _p_ComboGoal->ClearLines();
    for (int i = 0; i < TressetteSettings::GetNumScoreGoals(); i++) {
        _p_ComboGoal->AddLineText(
            std::to_string(TressetteSettings::GetScoreGoalOnIndex(i)).c_str());
    }
    _p_ComboGoal->SelectIndex(values.goalIx);
    _p_ComboVariant->SelectIndex(values.variantIx);
    _lastVariantIx = values.variantIx;

    _p_ComboDeck->ClearLines();
    for (int i = 0; i < eDeckType::NUM_OF_DECK; i++) {
        DeckType deckType;
        deckType.SetTypeIndex(i);
        _p_ComboDeck->AddLineText(deckType.GetDeckName().c_str());
    }
    _p_ComboDeck->SelectIndex(values.deckIx);

    _p_CheckMusic->SetCheckState(values.isMusicEnabled);
    _p_CheckGoodGames->SetCheckState(values.isGoodGamesEnabled);
    for (int i = 0; i < NUM_PLAYERS; i++) {
        _vctNameInput[i]->SetText(values.names[i]);
    }
}

void OptionsTressetteGfx::setControlLocalCaptions() {
    LPLanguages pLanguages = _p_GameSettings->GetLanguageMan();
    _p_ComboLang->ClearLines();
    _p_ComboLang->AddLineText(pLanguages->GetCStringId(Languages::ID_ITALIANO));
    _p_ComboLang->AddLineText(pLanguages->GetCStringId(Languages::ID_DIALETMN));
    _p_ComboLang->AddLineText(pLanguages->GetCStringId(Languages::ID_ENGLISH));

    _p_ComboBackground->ClearLines();
    _p_ComboBackground->AddLineText(
        pLanguages->GetCStringId(Languages::ID_TRE_BACKIMAGE));
    _p_ComboBackground->AddLineText(
        pLanguages->GetCStringId(Languages::ID_GREEN));

    _p_ComboVariant->ClearLines();
    for (Languages::eStringID nameId : g_VariantNames) {
        _p_ComboVariant->AddLineText(pLanguages->GetCStringId(nameId));
    }

    _p_ButtonOK->SetButtonText(pLanguages->GetCStringId(Languages::ID_OK));
    _p_CheckMusic->SetWindowText(
        pLanguages->GetCStringId(Languages::ID_SOUNDOPT));
    _p_CheckGoodGames->SetWindowText(
        pLanguages->GetCStringId(Languages::ID_TRE_OPT_GOODGAMES));
}

LPErrInApp OptionsTressetteGfx::Show(SDL_Surface* pSceneBackground,
                                     STRING& strCaption) {
    TRACE_DEBUG("[OptionsTressetteGfx] Show\n");
    _p_SceneBackground = pSceneBackground;
    _headerText = strCaption;
    _prevValues = valuesFromSettings();
    valuesToControls(_prevValues);
    _isInProgress = true;
    return NULL;
}

LPErrInApp OptionsTressetteGfx::UpdateScreen(SDL_Surface* pScreen,
                                             SDL_Surface* pSceneBackground) {
    if (!_isInProgress) {
        return NULL;
    }
    // the controls are created again: keep what the user has already changed
    const OptionValues values = valuesFromControls();
    LPErrInApp err = Initialize(pScreen, _fnUpdateScreen, _optDlgt, _p_Window);
    if (err != NULL) {
        return err;
    }
    _p_SceneBackground = pSceneBackground;
    valuesToControls(values);
    return NULL;
}

TextInputGfx* OptionsTressetteGfx::focusedInput() {
    for (int i = 0; i < NUM_PLAYERS; i++) {
        if (_vctNameInput[i]->GetHasFocus()) {
            return _vctNameInput[i];
        }
    }
    return NULL;
}

void OptionsTressetteGfx::focusInputOnPoint(const SDL_Point& pt) {
    for (int i = 0; i < NUM_PLAYERS; i++) {
        TextInputGfx* pInput = _vctNameInput[i];
        SDL_Rect rct = {pInput->PosX(), pInput->PosY(), CTRL_WIDTH,
                        pInput->Height()};
        if (!SDL_PointInRect(&pt, &rct)) {
            continue;
        }
        TextInputGfx* pPrevInput = focusedInput();
        if (pPrevInput != NULL) {
            pPrevInput->SetHasFocus(false);
        }
        pInput->SetHasFocus(true);
        return;
    }
}

LPErrInApp OptionsTressetteGfx::HandleEvent(SDL_Event* pEvent,
                                            const SDL_Point& targetPos) {
    if (pEvent->type == SDL_EVENT_QUIT) {
        _isInProgress = false;
        return NULL;
    }
    if (_p_KeyboardGfx != NULL) {
#if HASTOUCH
        if (pEvent->type == SDL_EVENT_FINGER_DOWN) {
            SDL_Point pt;
            _p_GameSettings->GetTouchPoint(pEvent->tfinger, &pt);
            focusInputOnPoint(pt);
        }
#endif
        if (pEvent->type == SDL_EVENT_MOUSE_BUTTON_UP) {
            focusInputOnPoint(targetPos);
        }
        _p_KeyboardGfx->HandleEvent(pEvent, targetPos);
        if (_isKeyboardCloseRequested) {
            ToggleScreenKeyboard();
            return NULL;
        }
#if HASTOUCH
        if (pEvent->type == SDL_EVENT_FINGER_DOWN) {
            _p_BtToggleKeyboard->FingerDown(pEvent);
        }
#endif
        if (pEvent->type == SDL_EVENT_MOUSE_BUTTON_UP) {
            _p_BtToggleKeyboard->MouseUp(pEvent, targetPos);
        }
        return NULL;
    }

    if (pEvent->type == SDL_EVENT_KEY_DOWN) {
        const bool isReturn = pEvent->key.key == SDLK_RETURN;
        if (pEvent->key.key == SDLK_ESCAPE ||
            (isReturn && focusedInput() == NULL)) {
            return OptionsEnd();
        }
    }
    ComboGfx* vctCombo[] = {_p_ComboLang, _p_ComboBackground, _p_ComboGoal,
                            _p_ComboDeck, _p_ComboVariant};
#if HASTOUCH
    if (pEvent->type == SDL_EVENT_FINGER_DOWN) {
        _p_ButtonOK->FingerDown(pEvent);
        _p_BtToggleKeyboard->FingerDown(pEvent);
        _p_CheckMusic->FingerDown(pEvent);
        _p_CheckGoodGames->FingerDown(pEvent);
        for (ComboGfx* pCombo : vctCombo) {
            pCombo->FingerDown(pEvent);
        }
    }
#endif
#if HASMOUSE
    if (pEvent->type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
        _isMouseDownRec = true;
    }
    if (pEvent->type == SDL_EVENT_MOUSE_BUTTON_UP && _isMouseDownRec) {
        _isMouseDownRec = false;
        _p_ButtonOK->MouseUp(pEvent, targetPos);
        _p_BtToggleKeyboard->MouseUp(pEvent, targetPos);
        _p_CheckMusic->MouseUp(pEvent, targetPos);
        _p_CheckGoodGames->MouseUp(pEvent, targetPos);
        for (ComboGfx* pCombo : vctCombo) {
            pCombo->MouseUp(pEvent, targetPos);
        }
    }
    if (pEvent->type == SDL_EVENT_MOUSE_MOTION) {
        _p_ButtonOK->MouseMove(pEvent, targetPos);
        _p_BtToggleKeyboard->MouseMove(pEvent, targetPos);
        for (ComboGfx* pCombo : vctCombo) {
            pCombo->MouseMove(pEvent, targetPos);
        }
    }
#endif
    if (_p_KeyboardGfx != NULL) {
        // just opened by this event: do not take the focus away
        return NULL;
    }
    if (pEvent->type == SDL_EVENT_MOUSE_BUTTON_DOWN &&
        SDL_PointInRect(&targetPos, &_rctBtKeyboard)) {
        // the keyboard opens for the input that has the focus: keep it
        return NULL;
    }
    for (int i = 0; i < NUM_PLAYERS; i++) {
        _vctNameInput[i]->HandleEvent(pEvent, targetPos);
    }
    const bool isPress = pEvent->type == SDL_EVENT_MOUSE_BUTTON_DOWN ||
                         pEvent->type == SDL_EVENT_FINGER_DOWN;
    if (isPress && focusedInput() != NULL) {
        // the inputs without focus have stopped the text input of the window
        SDL_StartTextInput(_p_Window);
    }
    return NULL;
}

void OptionsTressetteGfx::drawLabel(Languages::eStringID id, int x,
                                    int controlY) {
    LPLanguages pLanguages = _p_GameSettings->GetLanguageMan();
    GFX_UTIL::DrawString(_p_ShadowSrf, pLanguages->GetCStringId(id), x,
                         controlY - LABEL_OFFSET_Y, GFX_UTIL_COLOR::CustomLbl,
                         _p_FontText);
}

void OptionsTressetteGfx::drawOptionBox() {
    const SDL_Rect& rct = _rctOptBox;
    GFX_UTIL::DrawStaticSpriteEx(_p_ShadowSrf, 0, 0, rct.w, rct.h, rct.x, rct.y,
                                 _p_SurfBar);
    GFX_UTIL::DrawRect(_p_ShadowSrf, rct.x - 1, rct.y - 1, rct.x + rct.w + 1,
                       rct.y + rct.h + 1, GFX_UTIL_COLOR::Gray);
    GFX_UTIL::DrawRect(_p_ShadowSrf, rct.x - 2, rct.y - 2, rct.x + rct.w + 2,
                       rct.y + rct.h + 2, GFX_UTIL_COLOR::Black);
    GFX_UTIL::DrawRect(_p_ShadowSrf, rct.x, rct.y, rct.x + rct.w, rct.y + rct.h,
                       GFX_UTIL_COLOR::Gray);

    SDL_Rect rctHeader = {rct.x + 1, rct.y + 1, rct.w - 1, HEADER_HEIGHT};
    SDL_FillSurfaceRect(
        _p_ShadowSrf, &rctHeader,
        SDL_MapRGB(SDL_GetPixelFormatDetails(_p_ShadowSrf->format), NULL, 153,
                   202, 51));
    GFX_UTIL::DrawStaticLine(_p_ShadowSrf, rctHeader.x,
                             rctHeader.y + rctHeader.h,
                             rctHeader.x + rctHeader.w,
                             rctHeader.y + rctHeader.h, GFX_UTIL_COLOR::White);
    GFX_UTIL::DrawString(_p_ShadowSrf, _headerText.c_str(), rctHeader.x + 10,
                         rctHeader.y, GFX_UTIL_COLOR::White, _p_FontCtrl);
}

LPErrInApp OptionsTressetteGfx::HandleIterate(bool& done) {
    LPErrInApp err = updateLanguageSelection();
    if (err != NULL) {
        return err;
    }
    err = updateBackgroundSelection();
    if (err != NULL) {
        return err;
    }

    updateVariantSelection();

    SDL_FillSurfaceRect(
        _p_ShadowSrf, NULL,
        SDL_MapRGB(SDL_GetPixelFormatDetails(_p_ShadowSrf->format), NULL, 0, 0,
                   0));
    SDL_Rect rctTarget = {(_p_ShadowSrf->w - _p_SceneBackground->w) / 2,
                          (_p_ShadowSrf->h - _p_SceneBackground->h) / 2,
                          _p_SceneBackground->w, _p_SceneBackground->h};
    SDL_BlitSurface(_p_SceneBackground, NULL, _p_ShadowSrf, &rctTarget);

    drawOptionBox();

    drawLabel(Languages::ID_CHOOSELANGUA, _p_ComboLang->PosX(),
              _p_ComboLang->PosY());
    _p_ComboLang->DrawButton(_p_ShadowSrf);
    _p_CheckMusic->DrawButton(_p_ShadowSrf);
    drawLabel(Languages::ID_CHOOSEGAMEBACKGROUND, _p_ComboBackground->PosX(),
              _p_ComboBackground->PosY());
    _p_ComboBackground->DrawButton(_p_ShadowSrf);
    drawLabel(Languages::ID_TRE_GOAL, _p_ComboGoal->PosX(),
              _p_ComboGoal->PosY());
    _p_ComboGoal->DrawButton(_p_ShadowSrf);
    _p_CheckGoodGames->DrawButton(_p_ShadowSrf);
    for (int i = 0; i < NUM_PLAYERS; i++) {
        drawLabel(g_NameLabels[i], _vctNameInput[i]->PosX(),
                  _vctNameInput[i]->PosY());
        _vctNameInput[i]->DrawCtrl(_p_ShadowSrf);
    }
    _p_BtToggleKeyboard->DrawButton(_p_ShadowSrf);

    drawLabel(Languages::ID_CHOOSEDECK, _p_ComboDeck->PosX(),
              _p_ComboDeck->PosY());
    _p_ComboDeck->DrawButton(_p_ShadowSrf);
    drawLabel(Languages::ID_TRE_OPT_VARIANT, _p_ComboVariant->PosX(),
              _p_ComboVariant->PosY());
    _p_ComboVariant->DrawButton(_p_ShadowSrf);
    const int deckIx = _p_ComboDeck->GetSelectedIndex();
    if (deckIx < 0 || deckIx >= eDeckType::NUM_OF_DECK) {
        return ERR_UTIL::ErrorCreate("Deck index out of range: %d", deckIx);
    }
    for (int j = 0; j < 3; j++) {
        err = _vctDeckCards[deckIx][j].DrawCardPac(_p_ShadowSrf);
        if (err != NULL) {
            return err;
        }
    }
    _p_ButtonOK->DrawButton(_p_ShadowSrf);

    if (_p_KeyboardGfx != NULL) {
        _p_KeyboardGfx->DrawCtrl(_p_ShadowSrf);
    }

    SDL_BlitSurface(_p_ShadowSrf, NULL, _p_Screen, NULL);
    (_fnUpdateScreen.tc)->UpdateScreen(_fnUpdateScreen.self, _p_Screen);

    for (int i = 0; i < NUM_PLAYERS; i++) {
        _vctNameInput[i]->Update();
    }
    if (!_isInProgress) {
        done = true;
    }
    return NULL;
}

void OptionsTressetteGfx::TextFromKeyboard(const char* text) {
    TextInputGfx* pInput = focusedInput();
    if (text[0] == '\n') {
        // the keyboard is still using its buttons: HandleEvent closes it
        _isKeyboardCloseRequested = true;
        return;
    }
    if (pInput == NULL) {
        return;
    }
    std::string newText = pInput->GetText();
    if (text[0] == '\b') {
        if (!newText.empty()) {
            newText.pop_back();
        }
    } else if (newText.length() < MAX_NAME_LENGTH) {
        newText += text;
    }
    pInput->SetText(newText);
}

void OptionsTressetteGfx::ToggleScreenKeyboard() {
    TextInputGfx* pInput = focusedInput();
    _isKeyboardCloseRequested = false;
    if (_p_KeyboardGfx != NULL) {
        delete _p_KeyboardGfx;
        _p_KeyboardGfx = NULL;
        if (pInput != NULL) {
            pInput->SetHasFocus(false);
        }
        return;
    }
    SDL_Rect rctKeyboard = {2, _p_Screen->h / 2 + 100, _p_Screen->w - 4,
                            _p_Screen->h / 2 - 100};
    ClickKeyboardCb cbKeyboard = prepareClickKeyboardCb();
    _p_KeyboardGfx = new KeyboardGfx();
    _p_KeyboardGfx->Show(&rctKeyboard, _p_Screen, _p_FontText, cbKeyboard);
    if (pInput == NULL) {
        _vctNameInput[PLAYER1]->SetHasFocus(true);
    }
}

LPErrInApp OptionsTressetteGfx::OptionsEnd() {
    TRACE("Options End\n");
    _isInProgress = false;

    updateVariantSelection();
    OptionValues values = valuesFromControls();
    for (Uint8 i = 0; i < NUM_PLAYERS; i++) {
        TressetteSettings::SetPlayerName(i, values.names[i]);
        values.names[i] = TressetteSettings::GetPlayerName(i);
    }
    if (values == _prevValues) {
        return NULL;
    }

    TRACE("Settings are changed\n");
    _p_GameSettings->CurrentLanguage =
        static_cast<Languages::eLangId>(values.langIx);
    _p_GameSettings->SetCurrentLang();
    _p_GameSettings->MusicEnabled = values.isMusicEnabled;
    setBackgroundInGameSettings(values.backgroundIx);
    DeckType deckType;
    LPErrInApp err = deckType.SetTypeIndex(values.deckIx);
    if (err != NULL) {
        return err;
    }
    _p_GameSettings->DeckTypeVal.CopyFrom(deckType);
    TressetteSettings::SetScoreGoal(
        TressetteSettings::GetScoreGoalOnIndex(values.goalIx));
    TressetteSettings::SetVariant(static_cast<eVariant>(values.variantIx));
    TressetteSettings::SetGoodGamesEnabled(values.isGoodGamesEnabled);

    err = _optDlgt.tc->SettingsChanged(
        _optDlgt.self, values.backgroundIx != _prevValues.backgroundIx,
        values.langIx != _prevValues.langIx);
    if (err != NULL) {
        return err;
    }
    return _p_GameSettings->SaveSettings();
}

LPErrInApp OptionsTressetteGfx::updateLanguageSelection() {
    const int langIx = _p_ComboLang->GetSelectedIndex();
    if (langIx == _p_GameSettings->CurrentLanguage) {
        return NULL;
    }
    if (langIx < 0 || langIx >= Languages::TOT_LANG) {
        return ERR_UTIL::ErrorCreate("Language out of range: %d", langIx);
    }
    _p_GameSettings->CurrentLanguage = static_cast<Languages::eLangId>(langIx);
    _p_GameSettings->SetCurrentLang();
    setControlLocalCaptions();
    return NULL;
}

void OptionsTressetteGfx::setBackgroundInGameSettings(int backgroundIx) {
    _p_GameSettings->BackgroundType = backgroundIx == BACKGROUND_GREEN_IX
                                          ? BackgroundTypeEnum::Green
                                          : BackgroundTypeEnum::Image;
}

LPErrInApp OptionsTressetteGfx::updateBackgroundSelection() {
    const int backgroundIx = _p_ComboBackground->GetSelectedIndex();
    if (backgroundIx == valuesFromSettings().backgroundIx) {
        return NULL;
    }
    setBackgroundInGameSettings(backgroundIx);
    return _optDlgt.tc->ChangeGameSceneBackground(_optDlgt.self);
}

// Romana has its own goal, that the user can still change
void OptionsTressetteGfx::updateVariantSelection() {
    const int variantIx = _p_ComboVariant->GetSelectedIndex();
    if (variantIx == _lastVariantIx) {
        return;
    }
    const int romanaGoalIx =
        TressetteSettings::GetIndexOfScoreGoal(SCORE_GOAL_ROMANA);
    if (variantIx == VR_ROMANA) {
        _goalIxBeforeRomana = _p_ComboGoal->GetSelectedIndex();
        _p_ComboGoal->SelectIndex(romanaGoalIx);
    } else if (_lastVariantIx == VR_ROMANA &&
               _p_ComboGoal->GetSelectedIndex() == romanaGoalIx) {
        _p_ComboGoal->SelectIndex(_goalIxBeforeRomana);
    }
    _lastVariantIx = variantIx;
}

void OptionsTressetteGfx::CheckboxMusicClicked(bool state) {
    if (state) {
        _p_MusicManager->EnableMusic();
        _p_MusicManager->PlayCurrentMusic();
    } else {
        _p_MusicManager->StopMusic(500);
        _p_MusicManager->DisableMusic();
    }
}
