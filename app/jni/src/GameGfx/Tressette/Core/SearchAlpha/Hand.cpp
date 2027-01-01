#include "Hand.h"

#include "../TressetteCoreDef.h"

using namespace tressette;

static const int MIN_RANK = 4;

// From the 4 to the 3: 4, 5, 6, 7, fante, cavallo, re, asso, 2, 3
static const int g_PointsTable[NUM_CARDS_SUIT] = {0, 0, 0, 0, 1, 1, 1, 3, 1, 1};
static const Uint8 g_IndexInSuitTable[NUM_CARDS_SUIT] = {3, 4, 5, 6, 7,
                                                         8, 9, 0, 1, 2};

int Hand::PosOfCard(const CardSpec& card) {
    return card.GetSuit() * NUM_CARDS_SUIT + card.GetRank() - MIN_RANK;
}

CardSpec Hand::CardOfPos(int pos) {
    CardSpec card;
    card.SetCardIndex(
        static_cast<Uint8>(SuitOfPos(pos) * NUM_CARDS_SUIT +
                           g_IndexInSuitTable[pos % NUM_CARDS_SUIT]));
    return card;
}

int Hand::SuitOfPos(int pos) { return pos / NUM_CARDS_SUIT; }

int Hand::PointsOfPos(int pos) { return g_PointsTable[pos % NUM_CARDS_SUIT]; }

bool Hand::HasSuit(int suit) const {
    const Uint64 suitMask = bit(NUM_CARDS_SUIT) - 1;
    return ((_cards >> (suit * NUM_CARDS_SUIT)) & suitMask) != 0;
}

Hand Hand::operator|(const Hand& r) const {
    Hand result;
    result._cards = _cards | r._cards;
    return result;
}
