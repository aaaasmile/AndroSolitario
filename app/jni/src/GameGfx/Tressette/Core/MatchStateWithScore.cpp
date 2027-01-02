#include "MatchStateWithScore.h"

using namespace tressette;

static const int THIRDS_IN_POINT = 3;

// The thirds left in the cards of a team are lost
static int calculatePoints(const VCT_CARDSPEC& vctCards) {
    int thirds = 0;
    for (const CardSpec& card : vctCards) {
        thirds += card.GetPoints();
    }
    return thirds / THIRDS_IN_POINT;
}

static int getGoodGamePoints(eDeclGoodGame goodGame) {
    switch (goodGame) {
        case TRE_TRE:
        case TRE_DUE:
        case TRE_ASSI:
        case NAPOLETANA:
            return 3;
        case QUATTRO_TRE:
        case QUATTRO_DUE:
        case QUATTRO_ASSI:
            return 4;
    }
    SDL_assert(0);
    return 0;
}

MatchStateWithScore::MatchStateWithScore() {
    _scoreGoal = SCORE_GOAL;
    _variant = VR_BREDA;
    MatchStart();
}

MatchStateWithScore::~MatchStateWithScore() {}

void MatchStateWithScore::MatchStart() {
    for (int& points : _vctTeamPoints) {
        points = 0;
    }
    _vctGiocataInfo.clear();
    _teamMatchWinIx = NOT_VALID_INDEX;
    _isGameAbandoned = false;
    GiocataStart();
}

void MatchStateWithScore::GiocataStart() {
    _vctCardPlayed.clear();
    for (VCT_CARDSPEC& vctCards : _vctCardTaken) {
        vctCards.clear();
    }
    _currGiocataInfo = {{0, 0}, {0, 0}, NOT_VALID_INDEX};
    _manoRound = 0;
    _playerManoWinIx = NOT_VALID_INDEX;
    _teamGiocataWinIx = NOT_VALID_INDEX;
}

void MatchStateWithScore::PlayerPlay(Uint8 playerIx, const CardSpec& cardSpec) {
    SDL_assert(playerIx < NUM_PLAYERS);
    SDL_assert(_vctCardPlayed.size() < NUM_CARDS_PLAYED);
    _vctCardPlayed.push_back({cardSpec, playerIx});
}

void MatchStateWithScore::DeclareGoodGame(Uint8 playerIx,
                                          eDeclGoodGame goodGame) {
    const Uint8 teamIx = GetTeamOfPlayer(playerIx);
    _currGiocataInfo.goodGamePoints[teamIx] += getGoodGamePoints(goodGame);
}

void MatchStateWithScore::ManoEnd() {
    SDL_assert(_vctCardPlayed.size() == NUM_CARDS_PLAYED);
    SDL_assert(_manoRound < NUM_HANDS);

    const CardPlayed* pWinner = &_vctCardPlayed.front();
    for (const CardPlayed& played : _vctCardPlayed) {
        if (played.cardSpec.GetSuit() == pWinner->cardSpec.GetSuit() &&
            played.cardSpec.GetRank() > pWinner->cardSpec.GetRank()) {
            pWinner = &played;
        }
    }
    _playerManoWinIx = pWinner->playerIx;

    VCT_CARDSPEC& vctTaken = _vctCardTaken[GetTeamOfPlayer(_playerManoWinIx)];
    for (const CardPlayed& played : _vctCardPlayed) {
        vctTaken.push_back(played.cardSpec);
    }
    _vctCardPlayed.clear();

    _manoRound++;
    if (_manoRound == NUM_HANDS) {
        giocataEnd();
    } else if (_manoRound == 1 && _variant == VR_ROMANA) {
        checkMatchEndWithGoodGames();
    }
}

void MatchStateWithScore::giocataEnd() {
    int* points = _currGiocataInfo.points;
    for (int team = 0; team < NUM_TEAMS; team++) {
        points[team] = calculatePoints(_vctCardTaken[team]);
    }
    points[GetTeamOfPlayer(_playerManoWinIx)]++;

    // The points are 11 in total, so the teams can not have the same
    closeGiocata(points[0] > points[1] ? 0 : 1);
}

// The points of the giocata, still without the cards, can be enough
void MatchStateWithScore::checkMatchEndWithGoodGames() {
    int vctTotal[NUM_TEAMS];
    for (int team = 0; team < NUM_TEAMS; team++) {
        vctTotal[team] =
            _vctTeamPoints[team] + _currGiocataInfo.goodGamePoints[team];
    }
    const Uint8 teamWinnerIx = teamAtGoal(vctTotal);
    if (teamWinnerIx != NOT_VALID_INDEX) {
        closeGiocata(teamWinnerIx);
    }
}

void MatchStateWithScore::closeGiocata(Uint8 teamWinnerIx) {
    _teamGiocataWinIx = teamWinnerIx;
    _currGiocataInfo.teamWinnerIx = teamWinnerIx;
    _vctGiocataInfo.push_back(_currGiocataInfo);
    for (int team = 0; team < NUM_TEAMS; team++) {
        _vctTeamPoints[team] += _currGiocataInfo.points[team] +
                                _currGiocataInfo.goodGamePoints[team];
    }
    _teamMatchWinIx = teamAtGoal(_vctTeamPoints);
}

// With equal points above the goal the match goes on
Uint8 MatchStateWithScore::teamAtGoal(const int (&vctPoints)[NUM_TEAMS]) const {
    if (vctPoints[0] == vctPoints[1]) {
        return NOT_VALID_INDEX;
    }
    const Uint8 teamAheadIx = vctPoints[0] > vctPoints[1] ? 0 : 1;
    return vctPoints[teamAheadIx] >= _scoreGoal
               ? teamAheadIx
               : static_cast<Uint8>(NOT_VALID_INDEX);
}

bool MatchStateWithScore::GetGiocataInfo(size_t giocataIx,
                                         GiocataInfo& giocataInfo) const {
    if (giocataIx >= _vctGiocataInfo.size()) {
        return false;
    }
    giocataInfo = _vctGiocataInfo[giocataIx];
    return true;
}

void MatchStateWithScore::SetTheWinnerBecauseAbandon(Uint8 teamIx) {
    SDL_assert(teamIx < NUM_TEAMS);
    _teamMatchWinIx = teamIx;
    _isGameAbandoned = true;
}
