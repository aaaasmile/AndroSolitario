#include "CardSpec.h"

#include "TressetteCoreDef.h"
using namespace tressette;

static const char* const g_CardNames[NUM_CARDS_SUIT] = {
    "Asso", "Due",   "Tre",   "Quattro", "Cinque",
    "Sei",  "Sette", "Fante", "Cavallo", "Re"};

static const char* const g_SuitNames[NUM_SUITS] = {"bastoni", "coppe", "denari",
                                                   "spade"};

static const int g_RankTable[NUM_CARDS_SUIT] = {
    /*Asso*/ 11, /*Due*/ 12,  /*Tre*/ 13,  /*Quattro*/ 4, /*Cinque*/ 5,
    /*Sei*/ 6,   /*Sette*/ 7, /*Fante*/ 8, /*Cavallo*/ 9, /*Re*/ 10};

static const int g_PointsTable[NUM_CARDS_SUIT] = {
    /*Asso*/ 3, /*Due*/ 1,   /*Tre*/ 1,   /*Quattro*/ 0, /*Cinque*/ 0,
    /*Sei*/ 0,  /*Sette*/ 0, /*Fante*/ 1, /*Cavallo*/ 1, /*Re*/ 1};

CardSpec::CardSpec() { SetCardIndex(0); }

void CardSpec::SetCardIndex(Uint8 index) {
    SDL_assert(index < NUM_CARDS);
    if (index >= NUM_CARDS) {
        return;
    }
    _index = index;
    _suit = static_cast<eSUIT>(_index / NUM_CARDS_SUIT);
    _cardName = std::string(g_CardNames[_index % NUM_CARDS_SUIT]) + " di " +
                g_SuitNames[_suit];
}

int CardSpec::GetRank() const { return g_RankTable[_index % NUM_CARDS_SUIT]; }

int CardSpec::GetPoints() const {
    return g_PointsTable[_index % NUM_CARDS_SUIT];
}
