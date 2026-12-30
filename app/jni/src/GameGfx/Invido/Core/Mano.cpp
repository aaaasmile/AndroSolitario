#include "Mano.h"

#include <algorithm>
#include <cstddef>

#include "Config.h"
#include "InvidoCoreDef.h"
#include "MatchStateWithScore.h"
#include "TraceService.h"

using namespace invido;

static const char* stalpzActionName[10] = {
    "MANO_WAITPL_TOPLAY", "MANO_WAIPL_TORESP", "MANO_SAYBUIDA",
    "MANO_AMONTE",        "MANO_VADODENTRO",   "MANO_VADOVIA",
    "MANO_END",           "MANO_CHANGESCORE",  "MANO_NO_ACTION"};

static const char* stalpzManoState[10] = {
    "MNST_WAIT_NEW_MANO",      "MNST_WAIT_PLAY_PLAYER_1",
    "MNST_WAIT_PLAY_PLAYER_2", "MNST_WAIT_PLAY_PLAYER_3",
    "MNST_WAIT_PLAY_PLAYER_4", "MNST_MANO_END",
    "MNST_WAIT_RESP_PLAYER_1", "MNST_WAIT_RESP_PLAYER_2",
    "MNST_WAIT_RESP_PLAYER_3", "MNST_WAIT_RESP_PLAYER_4"};

static eGiocataScoreState intToEScore(int iVal) {
    eGiocataScoreState eVal = SC_PATTA;
    switch (iVal) {
        case 0:
            break;
        case 1:
            eVal = SC_CANELA;
            break;
        case 3:
            eVal = SC_INVIDO;
            break;
        case 6:
            eVal = SC_TRASMAS;
            break;
        case 9:
            eVal = SC_TRASMASNOEF;
            break;
        case 12:
            eVal = SC_FUERAJEUQ;
            break;
        case 24:
            eVal = SC_PARTIDA;
            break;

        default:
            SDL_assert(0);
    }
    return eVal;
}

void PendingQuestion::operator=(const PendingQuestion& r) {
    eScore = r.eScore;
    isAMonte = r.isAMonte;
    playerIx = r.playerIx;
}

Mano::Mano() {
    _eManoState = MNST_WAIT_NEW_MANO;
    _p_Score = NULL;

    // initialize map for action tracing
    _mapActionNames[MANO_WAITPL_TOPLAY] = "WAITPL_TOPLAY";
    _mapActionNames[MANO_WAIPL_TORESP] = "WAIPL_TORESP";
    _mapActionNames[MANO_SAYBUIDA] = "SAYBUIDA";
    _mapActionNames[MANO_AMONTE] = "AMONTE";
    _mapActionNames[MANO_VADODENTRO] = "VADODENTRO";
    _mapActionNames[MANO_VADOVIA] = "VADOVIA";
    _mapActionNames[MANO_END] = "END";
    _mapActionNames[MANO_CHANGESCORE] = "CHANGESCORE";
    _mapActionNames[MANO_NO_ACTION] = "NO_ACTION";

    // initialize map for conversion say and score
    _mapSayScore[eSayPlayer::SP_AMONTE] = SC_AMONTE;
    _mapSayScore[eSayPlayer::SP_INVIDO] = SC_INVIDO;
    _mapSayScore[eSayPlayer::SP_TRASMAS] = SC_TRASMAS;
    _mapSayScore[eSayPlayer::SP_TRASMASNOEF] = SC_TRASMASNOEF;
    _mapSayScore[eSayPlayer::SP_FUERAJEUQ] = SC_FUERAJEUQ;
    _mapSayScore[eSayPlayer::SP_PARTIDA] = SC_PARTIDA;

    // score say map
    _mapScoreSay[SC_AMONTE] = eSayPlayer::SP_AMONTE;
    _mapScoreSay[SC_INVIDO] = eSayPlayer::SP_INVIDO;
    _mapScoreSay[SC_TRASMAS] = eSayPlayer::SP_TRASMAS;
    _mapScoreSay[SC_TRASMASNOEF] = eSayPlayer::SP_TRASMASNOEF;
    _mapScoreSay[SC_FUERAJEUQ] = eSayPlayer::SP_FUERAJEUQ;
    _mapScoreSay[SC_PARTIDA] = eSayPlayer::SP_PARTIDA;

    // initilize map player status
    _mapManoStatePl[eGameConst::PLAYER1] = MNST_WAIT_PLAY_PLAYER_1;
    _mapManoStatePl[eGameConst::PLAYER2] = MNST_WAIT_PLAY_PLAYER_2;
    _mapManoStatePl[eGameConst::PLAYER3] = MNST_WAIT_PLAY_PLAYER_3;
    _mapManoStatePl[eGameConst::PLAYER4] = MNST_WAIT_PLAY_PLAYER_4;

    // responce status
    _mapManoStateResp[eGameConst::PLAYER1] = MNST_WAIT_RESP_PLAYER_1;
    _mapManoStateResp[eGameConst::PLAYER2] = MNST_WAIT_RESP_PLAYER_2;
    _mapManoStateResp[eGameConst::PLAYER3] = MNST_WAIT_RESP_PLAYER_3;
    _mapManoStateResp[eGameConst::PLAYER4] = MNST_WAIT_RESP_PLAYER_4;

    // player index map init
    _mapPlayerOnState[MNST_WAIT_PLAY_PLAYER_1] = eGameConst::PLAYER1;
    _mapPlayerOnState[MNST_WAIT_PLAY_PLAYER_2] = eGameConst::PLAYER2;
    _mapPlayerOnState[MNST_WAIT_PLAY_PLAYER_3] = eGameConst::PLAYER3;
    _mapPlayerOnState[MNST_WAIT_PLAY_PLAYER_4] = eGameConst::PLAYER4;

    // action on state init
    _mapActionOnState[MNST_WAIT_PLAY_PLAYER_1] =
        eFN_MANOACTION::MANO_WAITPL_TOPLAY;
    _mapActionOnState[MNST_WAIT_PLAY_PLAYER_2] =
        eFN_MANOACTION::MANO_WAITPL_TOPLAY;
    _mapActionOnState[MNST_WAIT_PLAY_PLAYER_3] =
        eFN_MANOACTION::MANO_WAITPL_TOPLAY;
    _mapActionOnState[MNST_WAIT_PLAY_PLAYER_4] =
        eFN_MANOACTION::MANO_WAITPL_TOPLAY;
    _mapActionOnState[MNST_MANO_END] = eFN_MANOACTION::MANO_END;
    _mapActionOnState[MNST_WAIT_RESP_PLAYER_1] =
        eFN_MANOACTION::MANO_WAIPL_TORESP;
    _mapActionOnState[MNST_WAIT_RESP_PLAYER_2] =
        eFN_MANOACTION::MANO_WAIPL_TORESP;
    _mapActionOnState[MNST_WAIT_RESP_PLAYER_3] =
        eFN_MANOACTION::MANO_WAIPL_TORESP;
    _mapActionOnState[MNST_WAIT_RESP_PLAYER_4] =
        eFN_MANOACTION::MANO_WAIPL_TORESP;

    // score - score next
    _mapScoreScNext[eGiocataScoreState::SC_CANELA] =
        eGiocataScoreState::SC_INVIDO;
    _mapScoreScNext[eGiocataScoreState::SC_INVIDO] =
        eGiocataScoreState::SC_TRASMAS;
    _mapScoreScNext[eGiocataScoreState::SC_TRASMAS] =
        eGiocataScoreState::SC_TRASMASNOEF;
    _mapScoreScNext[eGiocataScoreState::SC_TRASMASNOEF] =
        eGiocataScoreState::SC_FUERAJEUQ;
    _mapScoreScNext[eGiocataScoreState::SC_FUERAJEUQ] =
        eGiocataScoreState::SC_PARTIDA;
}

LPErrInApp Mano::NextAction(bool& hasAction) {
    hasAction = false;
    bool hasActionNext = false;
    if (_deqNextAction.empty()) {
        return NULL;
    }
    hasAction = true;
    ActionItemMano Action = _deqNextAction.front();
    _deqNextAction.pop_front();

    const int actionParameter =
        Action._vctArg.empty() ? NOT_VALID_INDEX : Action._vctArg.front();
    const char* actionName = stalpzActionName[Action._eNextAction];
    if (Action._eNextAction != MANO_NO_ACTION) {
        _manoCb.tc->ActionExecuted(_manoCb.self, actionName, actionParameter);
    }

    eGiocataScoreState eScore;
    TRACE_DEBUG("[Mano] Process action (NextAction): %s\n",
                stalpzActionName[Action._eNextAction]);

    switch (Action._eNextAction) {
        case MANO_WAITPL_TOPLAY:
            SDL_assert(Action._vctArg.size() > 0);
            // may be _eNextAction is modified
            TRACE_DEBUG("[Mano] Wait play player: %d\n", Action._vctArg[0]);
            {
                LPErrInApp error = _manoCb.tc->NtyWaitingPlayer_Toplay(
                    _manoCb.self, Action._vctArg[0]);
                if (error != NULL) {
                    return error;
                }
            }
            break;

        case MANO_AMONTE:
            _manoCb.tc->Giocata_AMonte(_manoCb.self);
            break;

        case MANO_VADODENTRO:
            break;

        case MANO_VADOVIA:
            _manoCb.tc->Player_VaVia(_manoCb.self, Action._vctArg[0]);
            break;

        case MANO_WAIPL_TORESP: {
            LPErrInApp error = _manoCb.tc->NtyWaitingPlayer_ToResp(
                _manoCb.self, Action._vctArg[0]);
            if (error != NULL) {
                return error;
            }
            break;
        }

        case MANO_END:
            _manoCb.tc->Mano_End(_manoCb.self);
            break;

        case MANO_CHANGESCORE: {
            eScore = intToEScore(Action._vctArg[0]);
            _manoCb.tc->ChangeGiocataScore(_manoCb.self, eScore);
            // process the next action without waiting the next trigger
            LPErrInApp error = NextAction(hasActionNext);
            if (error != NULL) {
                return error;
            }
            break;
        }

        case MANO_NO_ACTION: {
            // This sentinel is consumed without executing an action.
            LPErrInApp error = NextAction(hasActionNext);
            if (error != NULL) {
                return error;
            }
            break;
        }

        case MANO_SAYBUIDA:
            _manoCb.tc->NtyPlayerSayBuiada(_manoCb.self, Action._vctArg[0]);
            break;

        default:
            SDL_assert(0);
            break;
    }
    return NULL;
}

void Mano::GiocataStart() {
    // reset player change score  index
    _playerChangeScoreIx = NOT_VALID_INDEX;
}

void Mano::Init(int numPlayers) { _numOfPlayers = numPlayers; }

static void calcCircleIndex(std::vector<size_t>& paPlayerDeck, int iPlayerIni) {
    SDL_assert(paPlayerDeck.size() > 0);
    size_t size = paPlayerDeck.size();

    paPlayerDeck[0] = iPlayerIni;
    int k = 1;
    while (k < size) {
        paPlayerDeck[k] = paPlayerDeck[k - 1] + 1;
        if (paPlayerDeck[k] >= size) {
            paPlayerDeck[k] = 0;
        }
        k++;
    }
}

LPErrInApp Mano::NewMano(Uint8 playerIx) {
    clearQuestions();
    if (_eManoState == MNST_WAIT_NEW_MANO || _eManoState == MNST_MANO_END) {
        SDL_assert(playerIx >= 0 && playerIx < _numOfPlayers);
        // set action
        add_Action(playerIx, MANO_WAITPL_TOPLAY);

        // prepare state queue on table players
        std::vector<size_t> aTablePlayer;
        aTablePlayer.assign(_numOfPlayers, 0);

        // calculate the array of player indexes
        calcCircleIndex(aTablePlayer, playerIx);
        _deqTableState.clear();
        for (size_t i = 0; i < _numOfPlayers; i++) {
            size_t tmpPlayer = aTablePlayer[i];
            eManoStatus eVal = _mapManoStatePl[tmpPlayer];
            _deqTableState.push_back(eVal);
        }
        _deqTableState.push_back(MNST_MANO_END);

        // next state
        _eManoState = nextTableState();
        _eOldManoState = MNST_WAIT_NEW_MANO;

    } else {
        return ERR_UTIL::ErrorCreate("Mano state is not correct %d",
                                     _eManoState);
    }
    return NULL;
}

bool Mano::Player_PlayACard(Uint8 playerIx, bool vadoDentro,
                            bool* callAccepted) {
    if (callAccepted != NULL) {
        *callAccepted = false;
    }
    TRACE_DEBUG("Player%d play state %s\n", playerIx,
                stalpzManoState[_eManoState]);

    if (_eManoState == MNST_WAIT_NEW_MANO || _eManoState == MNST_MANO_END) {
        // don't accept play if the mano is not initialized
        TRACE_DEBUG("Don't accept card play %d %s\n", playerIx,
                    stalpzManoState[_eManoState]);
        return false;
    }

    if (!IsPlayerOnCardPl()) {
        // status is not card playing: question is pending

        PendingQuestion PendQues;
        if (get_LastPendQuest(PendQues)) {
            if (PendQues.playerIx == playerIx) {
                // same player has make a question: waiting the responce before
                // play
                TRACE_DEBUG("Player %d, question is pending, wait responce\n",
                            playerIx);

                return false;
            }
            if (PendQues.isAMonte) {
                // a monte call is pending: play a card is not admitted
                TRACE_DEBUG("Player %d, monte call is pending, wait responce\n",
                            playerIx);
                return false;
            } else if (_eOldManoState != _mapManoStatePl[playerIx]) {
                // the turn belongs to the player that made the question: refuse
                // the card and leave the question pending
                TRACE_DEBUG("Player %d, not on turn, question is pending\n",
                            playerIx);
                return false;
            } else {
                // score question is pending: silent accept the question
                _p_Score->ChangeCurrentScore(PendQues.eScore,
                                             PendQues.playerIx);
                // save the player index that make a change
                _playerChangeScoreIx = PendQues.playerIx;
                // the response is not needed anymore
                removeObsoleteActions();
                add_Action(PendQues.eScore, MANO_CHANGESCORE);
                // clear question list
                clearQuestions();
                // back to the card playing state, the card is played below
                _eManoState = _eOldManoState;
                if (callAccepted != NULL) {
                    *callAccepted = true;
                }
            }
        } else {
            TRACE_DEBUG("no question and no player state. Wrong state\n");
            SDL_assert(0);
        }
    }

    eManoStatus eExpectedState = _mapManoStatePl[playerIx];
    if (eExpectedState != _eManoState) {
        // player is not allowed to play
        TRACE_DEBUG("Player %d, is not allowed to play, expected state %s\n",
                    playerIx, stalpzManoState[eExpectedState]);
        return false;
    }

    // next state
    _eManoState = nextTableState();
    // new player on play
    int iNewPlayer = _mapPlayerOnState[_eManoState];
    // new action
    eFN_MANOACTION eAct_Type = _mapActionOnState[_eManoState];

    add_Action(iNewPlayer, eAct_Type);
    return true;
}

bool Mano::Player_Say(Uint8 playerIx, eSayPlayer eSay, bool* accepted) {
    if (accepted != NULL) {
        *accepted = false;
    }
    if (_eManoState == MNST_WAIT_NEW_MANO || _eManoState == MNST_MANO_END) {
        // don't accept calls if the mano is not initialized
        return false;
    }

    const DEQ_ACTIONITEM queuedActionsBeforeSay = _deqNextAction;
    bool bRes = true;

    if (eSay == eSayPlayer::SP_INVIDO || eSay == eSayPlayer::SP_TRASMAS ||
        eSay == eSayPlayer::SP_TRASMASNOEF ||
        eSay == eSayPlayer::SP_FUERAJEUQ || eSay == eSayPlayer::SP_PARTIDA) {
        handle_ScoreCalled(playerIx, eSay);
    } else if (eSay == SP_AMONTE) {
        // a monte request
        handle_MonteCall(playerIx, eSay);
    } else if (eSay == eSayPlayer::SP_VABENE || eSay == eSayPlayer::SP_GIOCA) {
        handleVaBene(playerIx);
    } else if (eSay == eSayPlayer::SP_VADOVIA) {
        handleVadoVia(playerIx);
    } else if (eSay == eSayPlayer::SP_CHIAMADIPIU ||
               eSay == eSayPlayer::SP_CHIAMA_BORTOLO) {
        handle_CallMoreOrInvido(playerIx);
    } else if (eSay == eSayPlayer::SP_NO) {
        handle_CallNo(playerIx);
    } else {
        SDL_assert(0);
    }

    const bool rejectedActionScheduled = std::any_of(
        _deqNextAction.begin(), _deqNextAction.end(),
        [&queuedActionsBeforeSay](const ActionItemMano& queuedAction) {
            if (queuedAction._eNextAction != MANO_SAYBUIDA) {
                return false;
            }
            return std::find_if(
                       queuedActionsBeforeSay.begin(),
                       queuedActionsBeforeSay.end(),
                       [&queuedAction](const ActionItemMano& previousAction) {
                           return previousAction._eNextAction ==
                                      queuedAction._eNextAction &&
                                  previousAction._vctArg ==
                                      queuedAction._vctArg;
                       }) == queuedActionsBeforeSay.end();
        });
    if (accepted != NULL) {
        *accepted = !rejectedActionScheduled;
    }
    return bRes;
}

bool Mano::isScoreBigClosed(eGiocataScoreState eS1, eGiocataScoreState eS2) {
    bool bRes = false;

    // eS2 is the smaller score
    eGiocataScoreState eTmp = _mapScoreScNext[eS2];
    if (eTmp == eS1) {
        // ok the 2 score are enought closed
        bRes = true;
    }
    return bRes;
}

void Mano::handle_ScoreCalled(Uint8 playerIx, eSayPlayer eSay) {
    int iAttScore = _p_Score->GetCurrScore();
    eGiocataScoreState eScore;
    eScore = _mapSayScore[eSay];

    PendingQuestion PendScoreQuesLast;
    PendingQuestion PendQuesMonte;
    if (get_LastPendScoreQuest(PendScoreQuesLast)) {
        // pending point question
        // score call is admitted only if the pending question  was a small of
        // the call score from opponent How small? only the closest call is
        // admitted (canela->invido->trasmas->noef->foera->partida)
        if (PendScoreQuesLast.playerIx != playerIx &&
            isScoreBigClosed(eScore, PendScoreQuesLast.eScore)) {
            // score call admitted

            // implicit change of score to the first call
            _p_Score->ChangeCurrentScore(PendScoreQuesLast.eScore,
                                         PendScoreQuesLast.playerIx);
            // save the player index that make a change
            _playerChangeScoreIx = PendScoreQuesLast.playerIx;
            add_Action(PendScoreQuesLast.eScore, MANO_CHANGESCORE);

            // new question state
            PendingQuestion NewPendQues(false, eScore, playerIx);
            _deqPendingQuestion.push_back(NewPendQues);

            actionOnQuestion(NewPendQues);

        } else {
            // call not admitted
            add_Action(playerIx, MANO_SAYBUIDA);
            PendingQuestion PendTmp;
            if (get_LastPendQuest(PendTmp)) {
                // repeat trigger to restore the status before call
                actionOnQuestion(PendTmp);
            } else {
                SDL_assert(0);
            }
        }
    } else if (get_LastPendQuest(PendQuesMonte)) {
        // if a question is pending, it could be only a monte
        // a monte pending question
        SDL_assert(PendQuesMonte.isAMonte);
        if (playerIx == _playerChangeScoreIx) {
            // the same player can't increment the score
            // call not admitted
            add_Action(playerIx, MANO_SAYBUIDA);
            actionOnQuestion(PendQuesMonte);
        }

    } else if (eScore > iAttScore) {
        if (playerIx == _playerChangeScoreIx) {
            // the same player can't change the score
            add_Action(playerIx, MANO_SAYBUIDA);
            actionWithoutQuestion();
        } else {
            // no pending question, call accepted
            PendingQuestion NewPendQues(false, eScore, playerIx);
            _deqPendingQuestion.push_back(NewPendQues);

            actionOnQuestion(NewPendQues);
        }
    } else {
        // invalid callbecause eScore is to small
        add_Action(playerIx, MANO_SAYBUIDA);
        actionWithoutQuestion();
    }
}

void Mano::handle_MonteCall(Uint8 playerIx, eSayPlayer eSay) {
    PendingQuestion PendQuesLast;

    if (get_LastPendQuest(PendQuesLast)) {
        if (PendQuesLast.isAMonte) {
            // there is a MONTE pending question
            if (PendQuesLast.playerIx != playerIx) {
                // ok this giocata goes a monte
                giocata_Go_Amonte(playerIx);
            } else {
                // the same player call a monte, ignore it
            }
        } else {
            // insert the question
            add_QuestMonte(playerIx);
        }
    } else {
        // insert the question
        add_QuestMonte(playerIx);
    }
}

void Mano::giocata_Go_Amonte(Uint8 playerIx) {
    _p_Score->ChangeCurrentScore(SC_AMONTE, playerIx);
    add_Action(playerIx, MANO_AMONTE);
    _eManoState = MNST_WAIT_NEW_MANO;

    // clear question list
    clearQuestions();
}

void Mano::handle_CallMoreOrInvido(Uint8 playerIx) {
    // Nothing to do here
}

void Mano::handle_CallNo(Uint8 playerIx) {
    PendingQuestion PendQues;
    if (get_LastPendQuest(PendQues)) {
        // there is question pending, the responce is no
        // no is admitted only on "A monte" call
        if (PendQues.isAMonte) {
            // remove the monte question
            remove_LastQuestion();
            if (get_LastPendQuest(PendQues)) {
                // there are other call pending
                actionOnQuestion(PendQues);
            } else {
                // no more question
                // action on no question
                actionWithoutQuestion();
            }
        } else {
            // not admitted, call is not amonte
            add_Action(playerIx, MANO_SAYBUIDA);
            actionOnQuestion(PendQues);
        }
    } else {
        // not admitted
        add_Action(playerIx, MANO_SAYBUIDA);
        actionWithoutQuestion();
    }
}

void Mano::handleVaBene(Uint8 playerIx) {
    PendingQuestion PendQues;
    if (get_LastPendQuest(PendQues)) {
        // question was pending
        if (PendQues.isAMonte) {
            // question was a monte, accept it
            giocata_Go_Amonte(playerIx);

        } else {
            // change score question, set the new score
            _p_Score->ChangeCurrentScore(PendQues.eScore, PendQues.playerIx);
            // save the player index that make a change
            _playerChangeScoreIx = PendQues.playerIx;
            add_Action(PendQues.eScore, MANO_CHANGESCORE);
            // clear question list
            clearQuestions();

            // restore the state before question
            restore_StateBeforeQuest();
        }

    } else {
        // no question was pending
        add_Action(playerIx, MANO_SAYBUIDA);
        actionWithoutQuestion();
    }
}

void Mano::handleVadoVia(Uint8 playerIx) {
    PendingQuestion PendQues;
    if (get_LastPendQuest(PendQues)) {
        if (PendQues.playerIx != playerIx && !PendQues.isAMonte) {
            // last change score question not accepted
            add_Action(playerIx, MANO_VADOVIA);
            // clear question list
            clearQuestions();
            _eManoState = MNST_WAIT_NEW_MANO;

        } else {
            // amonte question or the player was already asking
            add_Action(playerIx, MANO_SAYBUIDA);
            // restore trigger and state
            actionOnQuestion(PendQues);
        }
    } else {
        // no question was pending, the player leave the giocata
        add_Action(playerIx, MANO_VADOVIA);
        // clear question list
        clearQuestions();
        _eManoState = MNST_WAIT_NEW_MANO;
    }
}

void Mano::actionOnQuestion(PendingQuestion& PendQues) {
    if (IsPlayerOnCardPl()) {
        // save the state because we are going in calling phase
        save_StateBeforeQuest();
    }

    Uint8 playerIxNext = getNextPlayerIxAfter(PendQues.playerIx);
    add_Action(playerIxNext, MANO_WAIPL_TORESP);
    _eManoState = _mapManoStateResp[playerIxNext];
}

Uint8 Mano::getNextPlayerIxAfter(Uint8 playerIx) {
    Uint8 nextIx = playerIx + 1;
    if (nextIx >= _numOfPlayers) {
        return 0;
    }
    return nextIx;
}

void Mano::actionWithoutQuestion() {
    SDL_assert(_deqPendingQuestion.size() == 0);
    if (!IsPlayerOnCardPl()) {
        // status is not card playing, but responding
        // restore the old state playing
        restore_StateBeforeQuest();

    } else {
        // retrigger the play status
        Uint8 playerIx = _mapPlayerOnState[_eManoState];
        eFN_MANOACTION eAct_Type = _mapActionOnState[_eManoState];
        add_Action(playerIx, eAct_Type);
    }
}

void Mano::Reset() {
    _deqNextAction.clear();
    _eManoState = MNST_WAIT_NEW_MANO;
}

void Mano::add_QuestMonte(Uint8 playerIx) {
    // add the MONTE question to the queue
    PendingQuestion PendQues(true, SC_AMONTE, playerIx);
    _deqPendingQuestion.push_back(PendQues);

    actionOnQuestion(PendQues);
}

void Mano::add_Action(int iPar_0, eFN_MANOACTION eAct) {
    ActionItemMano Action;

    Action._eNextAction = eAct;
    Action._vctArg.push_back(iPar_0);
    if (eAct == MANO_WAITPL_TOPLAY || eAct == MANO_WAIPL_TORESP) {
        // remove action scheduled but not yet executed because obsolete
        removeObsoleteActions();
    }
    _deqNextAction.push_back(Action);

    STRING strActName = _mapActionNames[eAct];
    TRACE_DEBUG("[Mano] Action scheduled %s, param: %d\n", strActName.c_str(),
                iPar_0);
}

void Mano::removeObsoleteActions() {
    size_t iNumAct = _deqNextAction.size();
    for (int i = 0; i < iNumAct; i++) {
        ActionItemMano Action = _deqNextAction[i];
        if (Action._eNextAction == MANO_WAITPL_TOPLAY ||
            Action._eNextAction == MANO_WAIPL_TORESP) {
            // this is an obselete action, make it inoffensive
            _deqNextAction[i]._eNextAction = MANO_NO_ACTION;
        }
    }
}

bool Mano::get_LastPendQuest(PendingQuestion& PendQues) {
    bool bRes = false;
    size_t iNumEle = _deqPendingQuestion.size();
    if (iNumEle > 0) {
        PendQues = _deqPendingQuestion[iNumEle - 1];
        bRes = true;
    }
    return bRes;
}

bool Mano::get_LastPendScoreQuest(PendingQuestion& PendQues) {
    bool bRes = false;
    size_t iNumEle = _deqPendingQuestion.size();
    int iCurr = 0;
    while (iNumEle - iCurr > 0) {
        size_t iIndexLast = iNumEle - iCurr - 1;
        PendQues = _deqPendingQuestion[iIndexLast];

        if (!PendQues.isAMonte) {
            // this is a score question, ok we have it
            bRes = true;
            break;
        }
        iCurr++;
    }
    return bRes;
}

void Mano::remove_LastQuestion() {
    size_t iNumEle = _deqPendingQuestion.size();
    if (iNumEle > 0) {
        _deqPendingQuestion.pop_back();
    }
}

void Mano::restore_StateBeforeQuest() {
    _eManoState = _eOldManoState;
    eFN_MANOACTION eAct_Type = _mapActionOnState[_eManoState];

    Uint8 playerIx = _mapPlayerOnState[_eManoState];
    add_Action(playerIx, eAct_Type);
}

void Mano::save_StateBeforeQuest() { _eOldManoState = _eManoState; }

void Mano::clearQuestions() {
    TRACE_DEBUG("[Mano] Clear all pending questions\n");
    _deqPendingQuestion.clear();
}

bool Mano::IsPlayerOnCardPl() {
    bool bRes = false;
    if (_eManoState == MNST_WAIT_PLAY_PLAYER_1 ||
        _eManoState == MNST_WAIT_PLAY_PLAYER_2 ||
        _eManoState == MNST_WAIT_PLAY_PLAYER_3 ||
        _eManoState == MNST_WAIT_PLAY_PLAYER_4) {
        bRes = true;
    }
    return bRes;
}

eManoStatus Mano::nextTableState() {
    SDL_assert(_deqTableState.size() > 0);
    eManoStatus eRetState = MNST_WAIT_NEW_MANO;
    if (_deqTableState.size() > 0) {
        eRetState = _deqTableState[0];
        _deqTableState.pop_front();
    }

    return eRetState;
}

void Mano::CommandWithPendingQuestion(PendingQuestion& PendQues,
                                      VCT_COMMANDS& vct_Commands,
                                      Uint8 playerIx) {
    if (playerIx == PendQues.playerIx) {
        // if pending question is from the same player,
        // he can say anything
        vct_Commands.clear();
        return;
    }
    // the question is an opponent question
    if (PendQues.isAMonte) {
        // pending question is "a monte"
        vct_Commands.push_back(eSayPlayer::SP_VABENE);
        vct_Commands.push_back(eSayPlayer::SP_NO);
    } else {
        // pending question is score
        vct_Commands.push_back(eSayPlayer::SP_VADOVIA);
        vct_Commands.push_back(eSayPlayer::SP_AMONTE);
        vct_Commands.push_back(eSayPlayer::SP_GIOCA);
        // get the next score
        if (PendQues.eScore != eGiocataScoreState::SC_PARTIDA) {
            // it is possible to call more score
            eGiocataScoreState eNextScore = _mapScoreScNext[PendQues.eScore];
            eSayPlayer eCallMore = _mapScoreSay[eNextScore];
            vct_Commands.push_back(eCallMore);
        }
    }
}

void Mano::GetMoreCommands(VCT_COMMANDS& vct_Commands, Uint8 playerIx) {
    vct_Commands.clear();

    PendingQuestion PendQues;
    if (get_LastPendQuest(PendQues)) {
        CommandWithPendingQuestion(PendQues, vct_Commands, playerIx);
        return;
    }
    vct_Commands.push_back(eSayPlayer::SP_VADODENTRO);
    if (_playerChangeScoreIx == playerIx) {
        vct_Commands.push_back(eSayPlayer::SP_CHIAMADIPIU);
    } else if (_playerChangeScoreIx == eGameConst::NOT_VALID_INDEX) {
        vct_Commands.push_back(eSayPlayer::SP_CHIAMA_BORTOLO);
    }
}

void Mano::GetAdmittedCommands(VCT_COMMANDS& vct_Commands, Uint8 playerIx) {
    vct_Commands.clear();

    PendingQuestion PendQues;
    eSayPlayer eSayAvail;
    if (get_LastPendQuest(PendQues)) {
        CommandWithPendingQuestion(PendQues, vct_Commands, playerIx);
        return;
    }

    // no pending questions

    // check if the giocata is a monte
    if (isGiocataAMonte()) {
        // game is gone a monte, no command available
        vct_Commands.clear();
    } else {
        // we are on game
        vct_Commands.push_back(eSayPlayer::SP_VADOVIA);
        vct_Commands.push_back(eSayPlayer::SP_AMONTE);
        if (_playerChangeScoreIx != playerIx) {
            // player can call in order to increase the score
            if (nextAvailSayScore(&eSayAvail)) {
                vct_Commands.push_back(eSayAvail);
            }
        } else {
            // increment score not admitted, but the player that raised the
            // score can ask the opponent to call more
            vct_Commands.push_back(eSayPlayer::SP_CHIAMADIPIU);
        }
    }
}

bool Mano::nextAvailSayScore(eSayPlayer* peSayAvail) {
    bool bRet = true;
    SDL_assert(peSayAvail);
    eSayPlayer eTmp = eSayPlayer::SP_AMONTE;

    // retrive current score
    SDL_assert(_p_Score);
    eGiocataScoreState eCurrScore = _p_Score->GetCurrScore();

    if (eCurrScore == SC_PARTIDA) {
        // there is no points bigger as "partida"
        bRet = false;
    } else {
        switch (eCurrScore) {
            case SC_CANELA:
                eTmp = eSayPlayer::SP_INVIDO;
                break;
            case SC_INVIDO:
                eTmp = eSayPlayer::SP_TRASMAS;
                break;

            case SC_TRASMAS:
                eTmp = eSayPlayer::SP_TRASMASNOEF;
                break;

            case SC_TRASMASNOEF:
                eTmp = eSayPlayer::SP_FUERAJEUQ;
                break;

            case SC_FUERAJEUQ:
                eTmp = eSayPlayer::SP_PARTIDA;
                break;

            default:
                SDL_assert(0);
                break;
        }
    }
    *peSayAvail = eTmp;
    return bRet;
}

bool Mano::isGiocataAMonte() {
    bool bRet = false;
    SDL_assert(_p_Score);
    eGiocataScoreState eCurrScore = _p_Score->GetCurrScore();
    if (eCurrScore == eGiocataScoreState::SC_AMONTE ||
        eCurrScore == eGiocataScoreState::SC_PATTA) {
        bRet = true;
    }
    return bRet;
}
