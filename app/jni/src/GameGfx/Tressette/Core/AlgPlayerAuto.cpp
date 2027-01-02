#include "AlgPlayerAuto.h"

using namespace tressette;

typedef GameActionReplayer::PlayerAction PlayerAction;

AlgPlayerAuto::AlgPlayerAuto(GameActionReplayer& replayer, Uint8 playerIx)
    : _replayer(replayer), _p_CoreGame(NULL), _myIndex(playerIx) {}

AlgPlayerAuto::~AlgPlayerAuto() {}

void AlgPlayerAuto::ALG_SetCoreInterface(I_CORE_Game* pCore) {
    _p_CoreGame = pCore;
}

void AlgPlayerAuto::ALG_SetPlayerIndex(Uint8 playerIx) { _myIndex = playerIx; }

LPErrInApp AlgPlayerAuto::ALG_HaveToPlay() {
    if (_p_CoreGame == NULL) {
        return ERR_UTIL::ErrorCreate("Player %d has no core", _myIndex);
    }
    // Only a card ends the turn: after a good game or a signal the core does
    // not call the player again
    PlayerAction action;
    do {
        LPErrInApp error = _replayer.PeekPlayerAction(_myIndex, action);
        if (error != NULL) {
            return error;
        }
        if (!execute(action)) {
            return ERR_UTIL::ErrorCreate("The core has refused the action %d",
                                         static_cast<int>(action.sequence));
        }
        _replayer.ConsumePlayerAction();
    } while (action.type != PlayerAction::Type::PlayCard);
    return NULL;
}

bool AlgPlayerAuto::execute(const PlayerAction& action) {
    switch (action.type) {
        case PlayerAction::Type::Say: {
            CardSpec cardToPlay;
            LPErrInApp error = _replayer.PeekNextCard(_myIndex, cardToPlay);
            if (error != NULL) {
                TRACE("[AlgPlayerAuto] %s\n", error->ErrorText.c_str());
                return false;
            }
            return _p_CoreGame->Say(
                _myIndex, static_cast<eSayPlayer>(action.value), cardToPlay);
        }
        case PlayerAction::Type::DeclareGoodGame:
            return _p_CoreGame->DeclareGoodGame(
                _myIndex, static_cast<eDeclGoodGame>(action.value),
                action.suitIx);
        case PlayerAction::Type::PlayCard: {
            CardSpec card;
            card.SetCardIndex(static_cast<Uint8>(action.value));
            return _p_CoreGame->PlayCard(_myIndex, card);
        }
    }
    return false;
}
