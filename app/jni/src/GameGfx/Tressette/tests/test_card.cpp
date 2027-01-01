#include <cassert>
#include <iostream>

#include "../Core/CardSpec.h"
#include "../Core/TressetteCoreDef.h"

using namespace tressette;

static CardSpec makeCard(int index) {
    CardSpec card;
    card.SetCardIndex(static_cast<Uint8>(index));
    return card;
}

static void testCardSuit() {
    for (int i = 0; i < NUM_CARDS; i++) {
        assert(makeCard(i).GetCardIndex() == i);
    }
    assert(makeCard(0).GetSuit() == eSUIT::BASTONI);
    assert(makeCard(9).GetSuit() == eSUIT::BASTONI);
    assert(makeCard(10).GetSuit() == eSUIT::COPPE);
    assert(makeCard(20).GetSuit() == eSUIT::DENARI);
    assert(makeCard(30).GetSuit() == eSUIT::SPADE);
    assert(makeCard(39).GetSuit() == eSUIT::SPADE);
    assert(makeCard(0).GetName() == "Asso di bastoni");
    assert(makeCard(39).GetName() == "Re di spade");
}

static void testCardRank() {
    // 3, 2, asso, re, cavallo, fante, 7, 6, 5, 4
    const int highToLow[NUM_CARDS_SUIT] = {2, 1, 0, 9, 8, 7, 6, 5, 4, 3};
    for (int suit = 0; suit < NUM_SUITS; suit++) {
        int first = suit * NUM_CARDS_SUIT;
        for (int i = 1; i < NUM_CARDS_SUIT; i++) {
            assert(makeCard(first + highToLow[i - 1]).GetRank() >
                   makeCard(first + highToLow[i]).GetRank());
        }
    }
}

static void testCardPoints() {
    const int points[NUM_CARDS_SUIT] = {3, 1, 1, 0, 0, 0, 0, 1, 1, 1};
    int total = 0;
    for (int i = 0; i < NUM_CARDS; i++) {
        assert(makeCard(i).GetPoints() == points[i % NUM_CARDS_SUIT]);
        total += makeCard(i).GetPoints();
    }
    assert(total == 32);
}

void testCardSpec() {
    std::cout << "Running CardSpec tests..." << std::endl;
    testCardSuit();
    testCardRank();
    testCardPoints();
    std::cout << "CardSpec tests PASSED" << std::endl;
}
