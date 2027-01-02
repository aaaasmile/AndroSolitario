#ifndef _OPTIONS_TRESSETTE_GFX_H
#define _OPTIONS_TRESSETTE_GFX_H

#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>

#include <string>

#include "../Core/TressetteCoreDef.h"
#include "CardGfx.h"
#include "Config.h"
#include "ErrorInfo.h"
#include "GameSettings.h"
#include "Traits.h"

class ButtonGfx;
class CheckBoxGfx;
class ComboGfx;
class DeckLoader;
class KeyboardGfx;
class MusicManager;
class TextInputGfx;

using namespace traits;

namespace tressette {

class OptionsTressetteGfx {
   public:
    enum {
        MYIDOK = 0,
        MYIDMUSICCHK,
        MYIDCOMBOLANG,
        MYIDCOMBODECK,
        MYIDCOMBOBACK,
        MYIDCOMBOGOAL,
        MYIDCOMBOVARIANT,
        MYIDGOODGAMESCHK,
        MYIDKYB
    };

    OptionsTressetteGfx();
    ~OptionsTressetteGfx();

    LPErrInApp Initialize(SDL_Surface* pScreen, UpdateScreenCb& fnUpdateScreen,
                          OptionDelegator& optDlg, SDL_Window* pWindow);
    LPErrInApp Show(SDL_Surface* pSceneBackground, STRING& strCaption);
    LPErrInApp HandleEvent(SDL_Event* pEvent, const SDL_Point& targetPos);
    LPErrInApp HandleIterate(bool& done);
    LPErrInApp OptionsEnd();
    void CheckboxMusicClicked(bool state);
    void Reset() { _isInProgress = false; }
    bool IsOngoing() { return _isInProgress; }
    LPErrInApp UpdateScreen(SDL_Surface* pScreen,
                            SDL_Surface* pSceneBackground);
    void ToggleScreenKeyboard();
    void TextFromKeyboard(const char* text);

   private:
    struct OptionValues {
        int langIx;
        int deckIx;
        int backgroundIx;
        int goalIx;
        int variantIx;
        bool isMusicEnabled;
        bool isGoodGamesEnabled;
        std::string names[NUM_PLAYERS];
        bool operator==(const OptionValues& r) const;
    };

    ClickCb prepClickCb();
    CheckboxClickCb prepCheckBoxClickMusic();
    ClickKeyboardCb prepareClickKeyboardCb();
    void deleteControls();
    void createCombo(ComboGfx** ppCombo, int id, int x, int y);
    void createCheckBox(CheckBoxGfx** ppCheckBox, int id, int x, int y,
                        CheckboxClickCb& clickCb);
    LPErrInApp loadDecks();
    void placeDeckCards();
    OptionValues valuesFromSettings() const;
    OptionValues valuesFromControls() const;
    void valuesToControls(const OptionValues& values);
    void setControlLocalCaptions();
    LPErrInApp updateLanguageSelection();
    LPErrInApp updateBackgroundSelection();
    void updateVariantSelection();
    void setBackgroundInGameSettings(int backgroundIx);
    TextInputGfx* focusedInput();
    void focusInputOnPoint(const SDL_Point& pt);
    void drawLabel(Languages::eStringID id, int x, int controlY);
    void drawOptionBox();

   private:
    SDL_Rect _rctOptBox;
    SDL_Surface* _p_SurfBar;
    SDL_Surface* _p_Screen;
    SDL_Surface* _p_ShadowSrf;
    SDL_Surface* _p_SceneBackground;
    TTF_Font* _p_FontText;
    TTF_Font* _p_FontCtrl;
    SDL_Window* _p_Window;
    GameSettings* _p_GameSettings;
    MusicManager* _p_MusicManager;
    ButtonGfx* _p_ButtonOK;
    ButtonGfx* _p_BtToggleKeyboard;
    SDL_Rect _rctBtKeyboard;
    CheckBoxGfx* _p_CheckMusic;
    CheckBoxGfx* _p_CheckGoodGames;
    ComboGfx* _p_ComboLang;
    ComboGfx* _p_ComboDeck;
    ComboGfx* _p_ComboBackground;
    ComboGfx* _p_ComboGoal;
    ComboGfx* _p_ComboVariant;
    KeyboardGfx* _p_KeyboardGfx;
    TextInputGfx* _vctNameInput[NUM_PLAYERS];
    DeckLoader* _vctDeckLoader[eDeckType::NUM_OF_DECK];
    CardGfx _vctDeckCards[eDeckType::NUM_OF_DECK][3];
    STRING _headerText;
    OptionDelegator _optDlgt;
    UpdateScreenCb _fnUpdateScreen;
    OptionValues _prevValues;
    // selected in the last frame
    int _lastVariantIx;
    // to restore when the user only passes from Romana
    int _goalIxBeforeRomana;
    bool _isInProgress;
    bool _isMouseDownRec;
    bool _isKeyboardCloseRequested;
};

}  // namespace tressette

#endif
