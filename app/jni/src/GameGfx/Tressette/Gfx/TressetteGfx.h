#ifndef __TRESSETTE_GFX_H
#define __TRESSETTE_GFX_H

#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>

#include <deque>
#include <functional>
#include <string>
#include <vector>

#include "../Core/AlgCoreInterface.h"
#include "../Core/Mazzo.h"
#include "../Core/PlayersOnTable.h"
#include "../Core/TressetteCoreDef.h"
#include "CardGfx.h"
#include "Config.h"
#include "DeckType.h"
#include "ErrorInfo.h"
#include "Languages.h"
#include "Traits.h"

using namespace traits;

class BalloonGfx;
class ButtonGfx;
class DeckLoader;
class ExpanderGfx;
class FadeAction;
class MesgBoxGfx;
class MusicManager;

namespace tressette {

class HighScoreTressetteGfx;
class MatchStateWithScore;
class TressetteCore;

class TressetteGfx : public I_ALG_Player {
    enum eState {
        READY_TO_START,
        FIRST_SCENE,
        IN_GAME,
        DELAY_ACTION,
        ANIMATE_BEGIN_GIOCATA,
        ANIMATE_PLAY_CARD,
        ANIMATE_END_MANO,
        START_VICTORY,
        NEW_CARD_VICTORY,
        IN_CARD_VICTORY,
        ASK_FOR_NEW_GAME,
        DO_NEWGAME,
        IN_MSGBOX,
        FADING_OUT,
        WAIT_FOR_FADING,
        TERMINATED
    };
    enum { IMG_TOCCA_PLAYER, IMG_BALLOON, IMG_BALL_ARROW_UP, NUM_ANIMAGES };
    enum { NUMOFBUTTON = 8 };

   public:
    TressetteGfx();
    ~TressetteGfx();
    LPErrInApp Initialize(SDL_Surface* pScreen, UpdateScreenCb& fnUpdateScreen,
                          SDL_Window* pWindow, SDL_Surface* pSceneBackground);
    void SetSceneBackground(SDL_Surface* pSceneBackground) {
        _p_SceneBackground = pSceneBackground;
    }
    void SetHighScore(HighScoreTressetteGfx* pHighScore) {
        _p_HighScoreGfx = pHighScore;
    }
    LPErrInApp OnResize(SDL_Surface* pScreen);
    LPErrInApp HandleEvent(SDL_Event* pEvent, const SDL_Point& targetPos);
    LPErrInApp HandleIterate(bool& done);
    LPErrInApp Show();

    void BtQuitClick();
    void BtNewGameClick();
    void BtToggleFullscreenClick();
    void ButCmdClicked(int buttonIx);
    void ExpanderScoreClick();

    // I_ALG_Player interface - start
    void ALG_SetCoreInterface(I_CORE_Game* pCore) { _p_CoreGame = pCore; }
    void ALG_SetPlayerIndex(Uint8 playerIx) { _playerGuiIndex = playerIx; }
    void ALG_SetOpponentIndex(Uint8) {}
    void ALG_SetAssociateIndex(Uint8) {}
    void ALG_SetLevel(eGameLevel) {}
    void ALG_SetVariant(eVariant variant) { _variant = variant; }
    void ALG_NewMatch(int) {}
    void ALG_NewGiocata(const VCT_CARDSPEC& vctCards, Uint8 playerStartIx);
    void ALG_PlayerHasPlayed(Uint8 playerIx, const CardSpec& cardSpec);
    void ALG_PLayerDeclareGoodGame(Uint8 playerIx, eDeclGoodGame goodGame,
                                   Uint8 suitIx);
    void ALG_PlayerHasSaid(Uint8 playerIx, eSayPlayer eSay);
    void ALG_ManoEnd(I_MatchScore* pScore);
    void ALG_GiocataEnd(I_MatchScore* pScore);
    void ALG_MatchEnd(I_MatchScore* pScore);
    LPErrInApp ALG_HaveToPlay();
    // I_ALG_Player interface - end

   private:
    void cleanup();
    void resetPendingActions();
    LPErrInApp startNewMatch();

    // layout
    void updateLayout();
    void placeScore();
    void placeCards();
    void hideAllHands();
    void placeBalloons();
    LPErrInApp initButtons();
    void initCmds();
    void initButton(ButtonGfx** ppButton, const SDL_Rect& rct, ClickCb cb,
                    Languages::eStringID captionId);
    SDL_Point handCardPos(Uint8 playerIx, int cardIx) const;
    int selectedCardRaise() const;
    SDL_Point tableCardPos(Uint8 playerIx) const;
    void setupCard(CardGfx& card);
    LPErrInApp setCardSpec(CardGfx& card, const CardSpec& cardSpec);

    // drawing
    void drawSceneBackground();
    void drawScene();
    void drawStaticScene();
    LPErrInApp drawCard(CardGfx& card);
    void drawCardMarks(int cardIx);
    void renderPlayerName(Uint8 playerIx);
    void drawPlayerMarkup();
    void drawScore();
    void drawCenteredText(const std::string& text, int centerX, int y,
                          TTF_Font* pFont, const SDL_Color& color);
    void drawButtons();
    void updateTextureAsFlipScreen();
    LPErrInApp saveSceneInBackbuffer();

    // events
    LPErrInApp handleMouseDown(SDL_Event* pEvent, const SDL_Point& targetPos);
    void handleMouseMove(SDL_Event* pEvent, const SDL_Point& targetPos);
    void handleMouseUp(SDL_Event* pEvent, const SDL_Point& targetPos);
#if HASTOUCH
    void handleFingerDown(SDL_Event* pEvent);
#endif
    LPErrInApp handleVictoryEvent(SDL_Event* pEvent);
    int playerCardIxOnPoint(const SDL_Point& pt);
    bool canPlayCard(int cardIx);
    void pointerDownOnCards(const SDL_Point& pt, bool isPlayNow);
    void selectCard(int cardIx);
    void clearSelection();
    void showWrongCard(int cardIx);
    void iterateWrongCard();
    void playCard(int cardIx);
    void sendCardToCore(int cardIx);

    // delays and animations
    void startDelay(Uint64 minMs,
                    std::function<LPErrInApp()> continueCb = NULL);
    bool isAnimating() const;
    void animateBeginGiocata();
    void prepareDealStep();
    LPErrInApp animateBeginGiocataStep();
    void animatePlayCard(Uint8 playerIx, CardGfx& handCard);
    void animateManoEnd(Uint8 playerWinnerIx);
    LPErrInApp moveCardsStep(bool& isOver);
    LPErrInApp iterateAnimation();
    bool isInVictoryState() const;
    void startVictoryAnimation(eState stateAfterVictory);
    void endVictoryAnimation();
    LPErrInApp victoryAnimationIterate();

    // balloons
    void announce(Uint8 playerIx, const std::string& text, Uint64 delayMs);
    void iterateBalloons();
    bool isAnnouncementPending() const;
    void clearBalloons();

    // commands
    void enableCmds();
    void hideCmds();
    std::string getNoCmdsHint() const;
    void drawCmdsHint();
    void declareGoodGames();

    void showMsgBox(const std::vector<std::string>& vctLines, bool isYesNo);
    std::string getString(Languages::eStringID id) const;
    std::string getTeamName(Uint8 teamIx) const;
    std::string getScoreName(bool isUs) const;
    std::string getTeamPointsText(Languages::eStringID labelId, int pointsUs,
                                  int pointsThem) const;
    LPErrInApp saveMatchHighScore(Uint8 teamWinnerIx);

    ClickCb prepClickCmdCb();
    ClickCb prepClickQuitCb();
    ClickCb prepClickNewGameCb();
    ClickCb prepClickToggleFullscreenCb();
    ClickCb prepClickExpanderScoreCb();

   private:
    SDL_Surface* _p_Screen;
    SDL_Surface* _p_SceneBackground;
    SDL_Surface* _p_MsgBoxBackground;
    // the scene without the cards that are moving
    SDL_Surface* _p_ScreenBackbuffer;
    SDL_Surface* _p_SurfBar;
    SDL_Surface* _vctImages[NUM_ANIMAGES];
    SDL_Window* _p_Window;
    TTF_Font* _p_FontButton;
    TTF_Font* _p_FontMedium;
    TTF_Font* _p_FontText;
    UpdateScreenCb _fnUpdateScreen;
    DeckType _deckType;
    DeckLoader* _p_DeckLoader;
    HighScoreTressetteGfx* _p_HighScoreGfx;
    MusicManager* _p_MusicMgr;
    MesgBoxGfx* _p_MsgBox;
    FadeAction* _p_FadeAction;

    TressetteCore* _p_TressetteCore;
    I_CORE_Game* _p_CoreGame;
    MatchStateWithScore* _p_MatchStateWithScore;
    PlayersOnTable _playersOnTable;
    Mazzo _mazzo;
    Uint8 _playerGuiIndex;
    Uint8 _playerWithMarkup;
    bool _isPlayerCanPlay;
    eVariant _variant;

    // cards of the gui player, in the order of the hand
    CardSpec _vctPlayerCardSpecs[NUM_CARDS_HAND];
    CardGfx _vctHandCards[NUM_PLAYERS][NUM_CARDS_HAND];
    CardGfx _vctTableCards[NUM_PLAYERS];

    ButtonGfx* _vctBtCmd[NUMOFBUTTON];
    eSayPlayer _vctCmdSay[NUMOFBUTTON];
    // first row of the command buttons
    SDL_Rect _rctCmds;
    // in the place of the buttons, when the selected card has no signals
    std::string _cmdsHint;
    SDL_Point _lastMousePt;
    ButtonGfx* _p_BtQuit;
    ButtonGfx* _p_BtNewGame;
    ButtonGfx* _p_BtToggleFullscreen;
    ExpanderGfx* _p_ExpanderScore;

    BalloonGfx* _vctBalloon[NUM_PLAYERS];
    std::deque<std::string> _vctBalloonTexts[NUM_PLAYERS];
    Uint64 _vctBalloonTicks[NUM_PLAYERS];

    // layout, see updateLayout
    int _sceneTopY;
    int _cardWidth;
    int _cardHeight;
    float _scaleFactor;
    SDL_Point _vctHandPos[NUM_PLAYERS];
    SDL_Point _vctHandOffset[NUM_PLAYERS];
    SDL_Point _vctNamePos[NUM_PLAYERS];
    SDL_Point _vctMarkupPos[NUM_PLAYERS];
    SDL_Rect _rctScore;

    eState _state;
    eState _stateAfter;
    eState _stateAfterYes;
    eState _stateAfterNo;
    eState _stateAfterVictory;
    std::vector<std::string> _vctGiocataEndLines;

    int _selectedCardIx;  // -1 when no card is selected
    bool _isCardPressed;  // the left button went down on a card
    int _wrongCardIx;     // -1 when no card is shown as not admitted
    Uint64 _wrongCardTicks;
};

}  // namespace tressette
#endif
