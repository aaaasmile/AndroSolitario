#include "Partita.h"

using namespace tressette;

Partita::Partita() {
    _partitaState = WAIT_NEW_PARTITA;
    _partitaCb = {NULL, NULL};
}

LPErrInApp Partita::NextAction(bool& hasAction) {
    hasAction = false;
    if (_deqNextAction.empty()) {
        return NULL;
    }
    hasAction = true;

    ActionItemPartita action = _deqNextAction.front();
    _deqNextAction.pop_front();

    switch (action.nextAction) {
        case ACT_PARTITA_STARTED:
            _partitaCb.tc->ActionExecuted(_partitaCb.self, "Started",
                                          action.playerIx);
            _partitaCb.tc->PartitaStarted(_partitaCb.self, action.playerIx);
            break;

        case ACT_PARTITA_END:
            _partitaCb.tc->ActionExecuted(_partitaCb.self, "Ended",
                                          action.playerIx);
            _partitaState = PARTITA_END;
            _partitaCb.tc->PartitaEnded(_partitaCb.self);
            break;

        default:
            SDL_assert(0);
            break;
    }
    return NULL;
}

void Partita::Reset() {
    _partitaState = WAIT_NEW_PARTITA;
    _deqNextAction.clear();
}

LPErrInApp Partita::NewPartita(Uint8 playerStartIx) {
    if (_partitaState == PARTITA_ONGOING) {
        return ERR_UTIL::ErrorCreate("Partita state is not correct %d",
                                     _partitaState);
    }
    _partitaState = PARTITA_ONGOING;
    _deqNextAction.push_back({ACT_PARTITA_STARTED, playerStartIx});
    return NULL;
}

void Partita::PartitaEnd() {
    _deqNextAction.push_back({ACT_PARTITA_END, NOT_VALID_INDEX});
}
