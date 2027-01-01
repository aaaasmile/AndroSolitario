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
    const int points = getGoodGamePoints(goodGame);
    _currGiocataInfo.goodGamePoints[teamIx] += points;
    _vctTeamPoints[teamIx] += points;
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
    }
}

void MatchStateWithScore::giocataEnd() {
    int* points = _currGiocataInfo.points;
    for (int team = 0; team < NUM_TEAMS; team++) {
        points[team] = calculatePoints(_vctCardTaken[team]);
    }
    points[GetTeamOfPlayer(_playerManoWinIx)]++;

    // The points are 11 in total, so the teams can not have the same
    _teamGiocataWinIx = points[0] > points[1] ? 0 : 1;
    _currGiocataInfo.teamWinnerIx = _teamGiocataWinIx;
    _vctGiocataInfo.push_back(_currGiocataInfo);

    for (int team = 0; team < NUM_TEAMS; team++) {
        _vctTeamPoints[team] += points[team];
    }

    // With equal points above the goal another giocata is played
    if (_vctTeamPoints[0] != _vctTeamPoints[1]) {
        const Uint8 teamAheadIx = _vctTeamPoints[0] > _vctTeamPoints[1] ? 0 : 1;
        if (_vctTeamPoints[teamAheadIx] >= _scoreGoal) {
            _teamMatchWinIx = teamAheadIx;
        }
    }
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
