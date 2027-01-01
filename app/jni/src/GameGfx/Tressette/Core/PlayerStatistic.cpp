#include "PlayerStatistic.h"

#include "TressetteCoreDef.h"

using namespace tressette;

PlayerStatistic::PlayerStatistic() { Reset(); }

void PlayerStatistic::Reset() {
    _score = 0;
    _numHand = 0;
    _lastPlayedSuitIx = NOT_VALID_INDEX;
    _pointsHad = 0;
}

void PlayerStatistic::Clone(PlayerStatistic* pNew) const {
    SDL_assert(pNew);
    *pNew = *this;
}
