#include "Mano.h"

#include "Config.h"

using namespace tressette;

static eManoStatus waitStateOf(Uint8 playerIx) {
    return static_cast<eManoStatus>(MNST_WAIT_PLAY_PLAYER_1 + playerIx);
}

Mano::Mano() {
    _manoCb = {NULL, NULL};
    _numPlayers = NUM_PLAYERS;
    Reset();
}

void Mano::Init(int numPlayers) {
    SDL_assert(numPlayers > 0 && numPlayers <= NUM_PLAYERS);
    _numPlayers = numPlayers;
}

void Mano::Reset() {
    _manoState = MNST_WAIT_NEW_MANO;
    _numCardsPlayed = 0;
    _isSaidOnTurn = false;
    _deqNextAction.clear();
}

LPErrInApp Mano::NextAction(bool& hasAction) {
    hasAction = false;
    if (_deqNextAction.empty()) {
        return NULL;
    }
    hasAction = true;

    // Removed before the callback: a computer player plays inside it
    ActionItemMano action = _deqNextAction.front();
    _deqNextAction.pop_front();

    switch (action.nextAction) {
        case MANO_WAITPL_TOPLAY:
            TRACE_DEBUG("[Mano] Wait play player: %d\n", action.playerIx);
            _manoCb.tc->ActionExecuted(_manoCb.self, "MANO_WAITPL_TOPLAY",
                                       action.playerIx);
            return _manoCb.tc->NtyWaitingPlayer_Toplay(_manoCb.self,
                                                       action.playerIx);

        case MANO_END:
            TRACE_DEBUG("[Mano] End\n");
            _manoCb.tc->ActionExecuted(_manoCb.self, "MANO_END",
                                       action.playerIx);
            _manoCb.tc->Mano_End(_manoCb.self);
            break;

        default:
            SDL_assert(0);
            break;
    }
    return NULL;
}

LPErrInApp Mano::NewMano(Uint8 playerIx) {
    if (_manoState != MNST_WAIT_NEW_MANO && _manoState != MNST_MANO_END) {
        return ERR_UTIL::ErrorCreate("Mano state is not correct %d",
                                     _manoState);
    }
    if (playerIx >= _numPlayers) {
        return ERR_UTIL::ErrorCreate("Mano start player is not correct %d",
                                     playerIx);
    }
    _numCardsPlayed = 0;
    waitPlayer(playerIx);
    return NULL;
}

void Mano::waitPlayer(Uint8 playerIx) {
    _manoState = waitStateOf(playerIx);
    _isSaidOnTurn = false;
    _deqNextAction.push_back({MANO_WAITPL_TOPLAY, playerIx});
}

bool Mano::IsOnTurn(Uint8 playerIx) const {
    return playerIx < _numPlayers && _manoState == waitStateOf(playerIx) &&
           _deqNextAction.empty();
}

bool Mano::Player_PlayACard(Uint8 playerIx) {
    if (!IsOnTurn(playerIx)) {
        TRACE_DEBUG("[Mano] Player %d is not allowed to play, state %d\n",
                    playerIx, _manoState);
        return false;
    }

    _numCardsPlayed++;
    if (_numCardsPlayed < _numPlayers) {
        waitPlayer(static_cast<Uint8>((playerIx + 1) % _numPlayers));
    } else {
        _manoState = MNST_MANO_END;
        _deqNextAction.push_back({MANO_END, NOT_VALID_INDEX});
    }
    return true;
}

bool Mano::IsSayAdmitted(Uint8 playerIx) const {
    return IsOnTurn(playerIx) && !_isSaidOnTurn;
}

bool Mano::Player_Say(Uint8 playerIx) {
    if (!IsSayAdmitted(playerIx)) {
        TRACE_DEBUG("[Mano] Player %d is not allowed to say, state %d\n",
                    playerIx, _manoState);
        return false;
    }
    _isSaidOnTurn = true;
    return true;
}
