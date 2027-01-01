#include "Giocata.h"

#include "Config.h"

using namespace tressette;

Giocata::Giocata() {
    _giocataCb = {NULL, NULL};
    _giocataStatus = WAIT_NEW_GIOCATA;
    _numGiocata = 0;
}

LPErrInApp Giocata::NextAction(bool& hasAction) {
    hasAction = false;
    if (_deqNextAction.empty()) {
        return NULL;
    }
    hasAction = true;

    ActionItemGio action = _deqNextAction.front();
    _deqNextAction.pop_front();

    switch (action.nextAction) {
        case GIOC_STARTED:
            _giocataCb.tc->ActionExecuted(_giocataCb.self, "Started",
                                          action.index);
            _giocataCb.tc->GiocataStarted(_giocataCb.self, action.index);
            break;

        case GIOC_WITHWIN_ENDED:
            _giocataCb.tc->ActionExecuted(_giocataCb.self, "EndedWithWinner",
                                          action.index);
            _giocataCb.tc->GiocataEndedWinner(_giocataCb.self, action.index);
            break;

        default:
            SDL_assert(0);
            break;
    }
    return NULL;
}

void Giocata::Reset() {
    _giocataStatus = WAIT_NEW_GIOCATA;
    _deqNextAction.clear();
    _numGiocata = 0;
}

void Giocata::PlayerGiocataWins(Uint8 teamWinnerIx) {
    TRACE_DEBUG("[Giocata] PlayerGiocataWins team %d\n", teamWinnerIx);
    SDL_assert(_giocataStatus == GIOCATA_ONGOING);
    SDL_assert(teamWinnerIx < NUM_TEAMS);

    _deqNextAction.push_back({GIOC_WITHWIN_ENDED, teamWinnerIx});
    _giocataStatus = WAIT_NEW_GIOCATA;
}

LPErrInApp Giocata::NewGiocata(Uint8 playerIx) {
    if (_giocataStatus != WAIT_NEW_GIOCATA) {
        return ERR_UTIL::ErrorCreate("Giocata state is not correct %d",
                                     _giocataStatus);
    }
    _numGiocata++;
    TRACE_DEBUG("[Giocata] NewGiocata(%d), player start: %d\n", _numGiocata,
                playerIx);
    _giocataStatus = GIOCATA_ONGOING;
    _deqNextAction.push_back({GIOC_STARTED, playerIx});
    return NULL;
}
