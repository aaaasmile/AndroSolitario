#ifndef __CINVIDO_GFX_H
#define __CINVIDO_GFX_H

#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>

#include <functional>
#include <map>

#include "../Core/AlgCoreInterface.h"
#include "../Core/InvidoCore.h"
#include "../Core/Mazzo.h"
#include "CardRegionGfx.h"
#include "CardGfx.h"
#include "Config.h"
#include "DeckType.h"
#include "ErrorInfo.h"
#include "Traits.h"

using namespace traits;

class ButtonGfx;
class BalloonGfx;
class Languages;
class MusicManager;
class DeckLoader;
class MesgBoxGfx;
class HighScoreInvidoGfx;
class FadeAction;

namespace invido {

class InvidoCore;

typedef std::map<eGiocataScoreState, STRING> MAP_SCORE;
typedef std::map<eSayPlayer, STRING> MAP_SAY;
typedef std::map<eSayPlayer, int> MAP_INTID;
typedef std::vector<int> VCT_INT;

class InvidoGfx : public I_ALG_Player {
    enum eState {
        READY_TO_START,
        FIRST_SCENE,
        IN_GAME,
        DELAY_ACTION,
        ANIMATE_BEGIN_GIOCATA,
        ANIMATE_END_MANO,
        ANIMATE_END_GIOCATA,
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

   private:
    enum {
        IMG_TOCCA_PLAYER,
        IMG_LEDGREEN_OFF,
        IMG_LEDGREEN_ON,
        IMG_CANELA,
        IMG_UOVO,
        IMG_VERTICAL,
        IMG_CORNER_DL,
        IMG_CORNER_DR,
        IMG_CORNER_UL,
        IMG_CORNER_UR,
        IMG_HORIZONTAL,
        IMG_LED_BLUEON,
        IMG_LED_REDON,
        IMG_CANELA_OBL,
        IMG_BALLOON,
        IMG_BALL_ARROW_UP,
        NUM_ANIMAGES
    };
    enum { NUMOFBUTTON = 6 };

   public:
    InvidoGfx();
    ~InvidoGfx();
    LPErrInApp Initialize(SDL_Surface* pScreen, UpdateScreenCb& fnUpdateScreen,
                          SDL_Window* pWindow, SDL_Surface* pSceneBackground);
    void SetSceneBackground(SDL_Surface* pSceneBackground) {
        _p_Scene_background = pSceneBackground;
    }
    void SetHighScore(HighScoreInvidoGfx* pHighScore) {
        _p_HighScoreGfx = pHighScore;
    }
    LPErrInApp OnResize(SDL_Surface* pScreen);
    LPErrInApp HandleEvent(SDL_Event* pEvent, const SDL_Point& targetPos);
    LPErrInApp HandleIterate(bool& done);
    LPErrInApp Show();
    void BtQuitClick();
    void BtNewGameClick();
    void BtToggleFullscreenClick();
    LPErrInApp VictoryAnimationIterate();

    void InitInvidoVsCPU();
    void INP_PlayerSay(eSayPlayer eSay);
    void ButCmdClicked(int iButID);
    Player* GetPlayer(Uint8 playerIx) {
        return _p_InvidoCore->GetPlayer(playerIx);
    }
    // I_ALG_Player interface - start
    void ALG_SetCoreInterface(I_CORE_Game* pCore) { _p_CoreGame = pCore; }
    void ALG_SetPlayerIndex(Uint8 playerIx) { _playerGuiIndex = playerIx; }
    void ALG_SetOpponentIndex(Uint8 playerIx) { _opponentIndex = playerIx; }
    void ALG_SetAssociateIndex(Uint8 playerIx) {}
    void ALG_NewMatch(int iNumPlayer) {}
    void ALG_NewGiocata(const VCT_CARDSPEC& vctCards, Uint8 playerIx);
    void ALG_PlayerHasPlayed(Uint8 playerIx, const CardSpec& cardSpec);
    void ALG_PlayerHasSaid(Uint8 playerIx, eSayPlayer eSay);
    void ALG_PlayerHasVadoDentro(Uint8 playerIx);
    void ALG_Play();
    void ALG_ManoEnd(I_MatchScore* pScore);
    void ALG_GiocataEnd(I_MatchScore* pScore);
    void ALG_MatchEnd(I_MatchScore* pScore);
    LPErrInApp ALG_HaveToPlay();
    LPErrInApp ALG_HaveToRespond();
    void ALG_GicataScoreChange(eGiocataScoreState eNewScore);
    void ALG_PlayerSaidWrong(Uint8 playerIx);
    // I_ALG_Player interface - end

   private:
    bool isInVictoryState();
    void startVictoryAnimation(eState stateAfterVictory);
    void endVictoryAnimation();
    void drawSceneBackground();
    void drawStaticScene();
    void initButtons();
    void createRegionsInit();
    void repositionRegions();
    LPErrInApp createDeckRemainCards();
    LPErrInApp drawCardStack(CardRegionGfx& cardRegion);
    bool moveCardToTable(CardRegionGfx& cardRegion, int cardIndex);

    LPErrInApp handleGameLoopMouseDownEvent(SDL_Event* pEvent,
                                             const SDL_Point& targetPos);
    void handleGameLoopMouseMoveEvent(SDL_Event* pEvent,
                                      const SDL_Point& targetPos);
    LPErrInApp handleGameLoopMouseUpEvent(SDL_Event* pEvent,
                                           const SDL_Point& targetPos);
#if HASTOUCH
    void handleGameLoopFingerDownEvent(SDL_Event* pEvent);
    void handleGameLoopFingerMotionEvent(SDL_Event* pEvent);
    void handleGameLoopFingerUpEvent(SDL_Event* pEvent);
#endif
    // card drag and drop from the player hand
    enum eDropTarget { DROP_NONE, DROP_TABLE, DROP_DECK };
    int playerCardIxOnPoint(const SDL_Point& pt);
    bool canDragPlayerCard(int cardIx);
    void pointerDownOnCards(const SDL_Point& pt, bool isDoubleClick);
    void pointerMoveOnCards(const SDL_Point& pt);
    void pointerUpOnCards();
    void startDrag();
    void cancelDrag();
    void drawDragCard();
    eDropTarget findDropTarget();
    void clickOnPlayerCard(int iIndex);
    void vadoDentro(int cardIx);
    void drawVadoDentroCard(CardGfx* pCard);
    void showPlayerMarkup(Uint8 playerIx);
    void showManoScore(bool bIsPlayed, Uint8 playerIx, bool bIsPata,
                       int iManoNum);
    void guiPlayerTurn(int iPlayer);
    void showCurrentScore();
    void showPointsPlayer(Uint8 playerIx, VCT_INT& vct_Points, int iX_grid,
                          int iY_start);
    void animGiocataEnd(Uint8 playerIx, bool bIsPata, const STRING& strMsg);
    void startAnimGiocataEnd();
    bool animGiocataEndStep();
    void enableCmds();
    void setCmdButton(size_t iButtonIndex, eSayPlayer eSay, LPCSTR strCaption);
    void enableOnlyCmdButtons(size_t iNumButt);
    void renderPlayerName(Uint8 playerIx);
    void initOpponentBalloon();
    void initPlayerBalloon();
    ClickCb prepClickQuitCb();
    ClickCb prepClickNewGameCb();
    ClickCb prepClickToggleFullscreenCb();
    void cleanup();
    void animateBeginGiocata();
    bool animateBeginGiocataStep();
    void showOkMsgBox(LPCSTR strText);
    void showYesNoMsgBox(LPCSTR strText);
    LPErrInApp saveMatchHighScore(I_MatchScore* pScore);
    void animateManoEnd(Uint8 playerIx);
    bool animateManoEndStep();
    void opponentHasPlayedCard(const CardSpec& card, bool vadoDentro);
    ClickCb prepClickCb();
    void updateTextureAsFlipScreen();
    void setDeckType(DeckType& dt) { _deckType.CopyFrom(dt); }
    void setMapValues();
    void startDelay(Uint64 minMs, int soundChannel = -1,
                    std::function<LPErrInApp()> continueCb = NULL);

   private:
    SDL_Surface* _p_Screen;
    SDL_Surface* _p_Scene_background;
    SDL_Surface* _p_AlphaDisplay;
    DeckType _deckType;
    TTF_Font* _p_FontStatus;
    TTF_Font* _p_FontText;
    SDL_Surface* _p_Surf_Bar;
    InvidoCore* _p_InvidoCore;
    I_CORE_Game* _p_CoreGame;
    PlayersOnTable _playersOnTable;
    Mazzo _mazzo;
    CardRegionGfx _regionPlayerCardsGfx;
    CardRegionGfx _regionOpponentCardsGfx;
    CardRegionGfx _regionTableCardsGfx;
    CardRegionGfx _regionDeckRemainCardsGfx;
    CardGfx _CardsTakenPla;
    CardGfx _CardsTakenOpp;
    SDL_Surface* _p_AnImages[NUM_ANIMAGES];
    int _playerGuiIndex;
    int _opponentIndex;
    int _cardVadoDentroIndex;
    MAP_SCORE _MapPunti;
    MAP_SAY _Map_bt_Say;
    MAP_SAY _Map_fb_Say;
    MAP_INTID _Map_id_EchoSay;
    MAP_INTID _Map_idSynth_Say;
    MatchStateWithScore* _p_MatchStateWithScore;
    bool _isPlayerCanPlay;
    int _playerThatHaveMarkup;
    ButtonGfx* _p_btArrayCmd[NUMOFBUTTON];
    ButtonGfx* _p_BtQuit;
    ButtonGfx* _p_BtNewGame;
    ButtonGfx* _p_BtToggleFullscreen;
    eSayPlayer _CmdDet[NUMOFBUTTON];
    BalloonGfx* _p_balGfx;
    // balloon of the gui player, below its name bar
    BalloonGfx* _p_balGfxPlayer;
    // y of the gui player name bar, below _regionPlayerCardsGfx
    int _playerNameBarY;
    // y where the scene (cards, names, score) starts: the top of the
    // background image in narrow portrait, otherwise 0
    int _sceneTopY;
    MusicManager* _p_MusicMgr;
    bool _isMatchTerminated;
    eState _state;
    eState _stateAfter;
    eState _stateAfterYes;
    eState _stateAfterNo;
    eState _stateAfterVictory;
    UpdateScreenCb _fnUpdateScreen;
    SDL_Window* _p_Window;
    HighScoreInvidoGfx* _p_HighScoreGfx;
    DeckLoader* _p_DeckLoader;
    MesgBoxGfx* _p_MsgBox;
    FadeAction* _p_FadeAction;
    float _scaleFactor;
    // drag and drop of a player card
    int _dragCardIx;  // -1 when no card is pressed
    bool _isDragging;
    SDL_Point _dragStartPt;
    SDL_Point _dragGrabOffset;
    CardGfx _dragCardGfx;
    SDL_Surface* _p_ScreenBackbufferDrag;
    Uint64 _lastTapTimestamp;
    int _lastTapCardIx;
};

}  // namespace invido
#endif
