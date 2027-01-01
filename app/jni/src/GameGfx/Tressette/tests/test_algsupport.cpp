#include <algorithm>
#include <cassert>
#include <iostream>

#include "../Core/AlgSupport.h"

using namespace tressette;

static VCT_GOODGAMEDETAIL goodGamesOf(const std::vector<int>& cardIndices) {
    VCT_CARDSPEC vctCards;
    for (int index : cardIndices) {
        CardSpec card;
        card.SetCardIndex(static_cast<Uint8>(index));
        vctCards.push_back(card);
    }
    // An old entry must not survive
    VCT_GOODGAMEDETAIL vctGoodGames(1, {NAPOLETANA, NOT_VALID_INDEX});
    AlgSupport::GetAvailbDeclGoodGames(vctCards, vctGoodGames);
    return vctGoodGames;
}

static bool contains(const VCT_GOODGAMEDETAIL& vctGoodGames,
                     eDeclGoodGame goodGame, Uint8 suitIx) {
    GoodGameDetail detail = {goodGame, suitIx};
    return std::find(vctGoodGames.begin(), vctGoodGames.end(), detail) !=
           vctGoodGames.end();
}

static void testSameKind() {
    const eDeclGoodGame three[] = {TRE_ASSI, TRE_DUE, TRE_TRE};
    const eDeclGoodGame four[] = {QUATTRO_ASSI, QUATTRO_DUE, QUATTRO_TRE};

    for (int kind = 0; kind < 3; kind++) {
        VCT_GOODGAMEDETAIL found =
            goodGamesOf({kind, 10 + kind, 20 + kind, 30 + kind});
        assert(found.size() == 1);
        assert(contains(found, four[kind], NOT_VALID_INDEX));

        for (Uint8 missing = 0; missing < NUM_SUITS; missing++) {
            std::vector<int> cards;
            for (int suit = 0; suit < NUM_SUITS; suit++) {
                if (suit != missing) {
                    cards.push_back(suit * NUM_CARDS_SUIT + kind);
                }
            }
            found = goodGamesOf(cards);
            assert(found.size() == 1);
            assert(contains(found, three[kind], missing));
        }
    }
}

static void testNapoletana() {
    for (Uint8 suit = 0; suit < NUM_SUITS; suit++) {
        int first = suit * NUM_CARDS_SUIT;
        VCT_GOODGAMEDETAIL found = goodGamesOf({first + 2, first, first + 1});
        assert(found.size() == 1);
        assert(contains(found, NAPOLETANA, suit));
    }
}

static void testSeveralGoodGames() {
    // 4 assi, 3 due without spade, napoletana of bastoni and of coppe
    VCT_GOODGAMEDETAIL found =
        goodGamesOf({0, 10, 20, 30, 1, 11, 21, 2, 12, 39});
    assert(found.size() == 4);
    assert(contains(found, QUATTRO_ASSI, NOT_VALID_INDEX));
    assert(contains(found, TRE_DUE, eSUIT::SPADE));
    assert(contains(found, NAPOLETANA, eSUIT::BASTONI));
    assert(contains(found, NAPOLETANA, eSUIT::COPPE));
}

static void testNoGoodGames() {
    assert(goodGamesOf({}).empty());
    // Two of each kind, without a complete napoletana
    assert(goodGamesOf({0, 10, 1, 21, 12, 22, 3, 4, 5, 6}).empty());
    // Four of a kind does not count for the other cards
    assert(goodGamesOf({9, 19, 29, 39, 3, 13, 23, 33, 7, 8}).empty());
}

void testAlgSupport() {
    std::cout << "Running AlgSupport tests..." << std::endl;
    testSameKind();
    testNapoletana();
    testSeveralGoodGames();
    testNoGoodGames();
    std::cout << "AlgSupport tests PASSED" << std::endl;
}
