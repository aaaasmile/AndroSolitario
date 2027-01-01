#include <cassert>
#include <iostream>
#include <set>

#include "../Core/Mazzo.h"

using namespace tressette;

static std::vector<Uint8> shuffledOrder(int seed) {
    Mazzo mazzo;
    mazzo.Init();
    mazzo.SetRandomSeed(seed);
    mazzo.Shuffle();
    return mazzo.GetCardIndexOrder();
}

static void testMazzoAllCards() {
    Mazzo mazzo;
    mazzo.Init();
    mazzo.SetRandomSeed(42);
    mazzo.Shuffle();

    // The second round checks that Reset gives back the picked cards
    for (int round = 0; round < 2; round++) {
        std::set<int> picked;
        CardSpec card;
        while (mazzo.PickNextCard(&card)) {
            picked.insert(card.GetCardIndex());
            assert(picked.size() + mazzo.GetCardIndexOrder().size() ==
                   NUM_CARDS);
        }
        assert(picked.size() == NUM_CARDS);
        assert(*picked.begin() == 0);
        assert(*picked.rbegin() == NUM_CARDS - 1);
        mazzo.Reset();
    }
}

static void testMazzoSeed() {
    assert(shuffledOrder(42) == shuffledOrder(42));
    assert(shuffledOrder(42) != shuffledOrder(43));
}

static void testMazzoSetOrder() {
    Mazzo mazzo;
    mazzo.Init();
    std::vector<Uint8> order = shuffledOrder(7);
    assert(mazzo.SetCardIndexOrder(order) == NULL);
    assert(mazzo.GetCardIndexOrder() == order);

    std::vector<Uint8> repeated = order;
    repeated[0] = repeated[1];
    assert(mazzo.SetCardIndexOrder(repeated) != NULL);

    std::vector<Uint8> tooShort = order;
    tooShort.pop_back();
    assert(mazzo.SetCardIndexOrder(tooShort) != NULL);

    std::vector<Uint8> outOfRange = order;
    outOfRange[0] = NUM_CARDS;
    assert(mazzo.SetCardIndexOrder(outOfRange) != NULL);

    assert(mazzo.GetCardIndexOrder() == order);
}

void testMazzo() {
    std::cout << "Running Mazzo tests..." << std::endl;
    testMazzoAllCards();
    testMazzoSeed();
    testMazzoSetOrder();
    std::cout << "Mazzo tests PASSED" << std::endl;
}
