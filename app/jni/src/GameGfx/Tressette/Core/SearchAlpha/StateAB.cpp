#include "StateAB.h"

using namespace tressette;

static const int THIRDS_LAST_TRICK = 3;

StateAB::StateAB(Uint8 playerIx)
    : _thirdsDiff(0),
      _playerIx(playerIx),
      _numOnTrick(0),
      _winnerIx(playerIx),
      _winPos(0),
      _suitLed(0),
      _thirdsOnTrick(0) {}

void StateAB::AddCardToHand(Uint8 playerIx, const CardSpec& card) {
    SDL_assert(playerIx < NUM_PLAYERS);
    _vctHands[playerIx].Add(Hand::PosOfCard(card));
}

int StateAB::Evaluate() const {
    return GetTeamOnTurn() == 0 ? _thirdsDiff : -_thirdsDiff;
}

void StateAB::MakeMove(int pos) {
    SDL_assert(_vctHands[_playerIx].Has(pos));
    _vctHands[_playerIx].Remove(pos);
    playPos(pos);
}

bool StateAB::isBeating(int pos) const {
    return Hand::SuitOfPos(pos) == _suitLed && pos > _winPos;
}

void StateAB::playPos(int pos) {
    if (_numOnTrick == 0) {
        _suitLed = static_cast<Uint8>(Hand::SuitOfPos(pos));
    }
    if (_numOnTrick == 0 || isBeating(pos)) {
        _winPos = static_cast<Uint8>(pos);
        _winnerIx = _playerIx;
    }
    _trick.Add(pos);
    _thirdsOnTrick += static_cast<Uint8>(Hand::PointsOfPos(pos));
    _numOnTrick++;
    _playerIx = (_playerIx + 1) % NUM_PLAYERS;
    if (_numOnTrick == NUM_PLAYERS) {
        endTrick();
    }
}

void StateAB::endTrick() {
    // The last player has just played: the other hands are empty too
    int thirds = _thirdsOnTrick;
    if (_vctHands[0].IsEmpty()) {
        thirds += THIRDS_LAST_TRICK;
    }
    _thirdsDiff += _winnerIx % NUM_TEAMS == 0 ? thirds : -thirds;
    _playerIx = _winnerIx;
    _trick = Hand();
    _numOnTrick = 0;
    _thirdsOnTrick = 0;
}

void StateAB::GenerateAdmitted(MoveList& moves) const {
    const Hand& hand = _vctHands[_playerIx];
    const bool isFollowing = !IsTrickStart() && hand.HasSuit(_suitLed);
    moves.count = 0;
    for (int strength = 0; strength < NUM_CARDS_SUIT; strength++) {
        for (int suit = 0; suit < NUM_SUITS; suit++) {
            const int pos = suit * NUM_CARDS_SUIT + strength;
            if (hand.Has(pos) && (!isFollowing || suit == _suitLed)) {
                moves.vctPos[moves.count++] = static_cast<Uint8>(pos);
            }
        }
    }
}

// The smallest is tried first
int StateAB::orderOfMove(int pos) const {
    const int strength = pos % NUM_CARDS_SUIT;
    if (IsTrickStart()) {
        return -strength;
    }
    const int cost = Hand::PointsOfPos(pos) * NUM_CARDS_SUIT + strength;
    const bool isPartnerWinning =
        _winnerIx % NUM_TEAMS == _playerIx % NUM_TEAMS;
    if (isPartnerWinning && _numOnTrick == NUM_PLAYERS - 1) {
        return -cost;
    }
    const int costOfLosing = 100;
    return !isPartnerWinning && !isBeating(pos) ? cost + costOfLosing : cost;
}

void StateAB::GenerateMoves(MoveList& moves) const {
    const Hand& hand = _vctHands[_playerIx];
    Hand inGame = _trick;
    for (const Hand& other : _vctHands) {
        inGame = inGame | other;
    }

    const bool isFollowing = !IsTrickStart() && hand.HasSuit(_suitLed);
    int vctOrder[NUM_CARDS_HAND];
    moves.count = 0;
    for (int suit = 0; suit < NUM_SUITS; suit++) {
        if (isFollowing && suit != _suitLed) {
            continue;
        }
        // Two cards of the hand with the same value and nothing in game between
        // them are the same move
        int thirdsOfPrevious = -1;
        for (int strength = 0; strength < NUM_CARDS_SUIT; strength++) {
            const int pos = suit * NUM_CARDS_SUIT + strength;
            if (!inGame.Has(pos)) {
                continue;
            }
            if (!hand.Has(pos)) {
                thirdsOfPrevious = -1;
                continue;
            }
            const int thirds = Hand::PointsOfPos(pos);
            if (thirds == thirdsOfPrevious) {
                continue;
            }
            thirdsOfPrevious = thirds;

            const int order = orderOfMove(pos);
            int i = moves.count++;
            for (; i > 0 && vctOrder[i - 1] > order; i--) {
                vctOrder[i] = vctOrder[i - 1];
                moves.vctPos[i] = moves.vctPos[i - 1];
            }
            vctOrder[i] = order;
            moves.vctPos[i] = static_cast<Uint8>(pos);
        }
    }
}
