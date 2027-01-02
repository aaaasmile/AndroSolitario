#include <algorithm>
#include <cassert>
#include <iostream>

#include "../Core/Mazzo.h"
#include "../Core/SignalRules.h"

using namespace tressette;

static CardSpec cardOf(eSUIT suit, int number) {
    CardSpec card;
    card.SetCardIndex(static_cast<Uint8>(suit * NUM_CARDS_SUIT + number - 1));
    return card;
}

// The numbers are cards of coppe, the card to play is the first one. The other
// cards are the 4 of the other suits
static VCT_COMMANDS signalsOf(eVariant variant, const std::vector<int>& numbers,
                              const CardSpec* pFirstCard = NULL) {
    VCT_CARDSPEC vctHand = {cardOf(BASTONI, 4), cardOf(DENARI, 4),
                            cardOf(SPADE, 4)};
    for (int number : numbers) {
        vctHand.push_back(cardOf(COPPE, number));
    }
    VCT_COMMANDS vctSignals;
    SignalRules::GetSignals(variant, vctHand, cardOf(COPPE, numbers[0]),
                            pFirstCard, vctSignals);
    return vctSignals;
}

static void testBreda() {
    const CardSpec otherSuit = cardOf(SPADE, 1);
    assert(signalsOf(VR_BREDA, {4}).size() == 8);
    assert(signalsOf(VR_BREDA, {3, 2, 1}).size() == 8);
    assert(signalsOf(VR_BREDA, {4}, &otherSuit).size() == 8);
}

static void testNeutra() {
    const CardSpec sameSuit = cardOf(COPPE, 9);
    const CardSpec otherSuit = cardOf(SPADE, 1);
    const eSayPlayer busso = SP_BUSSO_LAMIGLIORE;
    const eSayPlayer liscio = SP_LISCIO_NEHOANCORAPIUBASSE;

    assert(signalsOf(VR_NEUTRA, {7}) == VCT_COMMANDS({busso, SP_VOLO}));
    assert(signalsOf(VR_NEUTRA, {7, 5}) == VCT_COMMANDS({busso, liscio}));
    assert(signalsOf(VR_NEUTRA, {3, 5}) == VCT_COMMANDS({busso, liscio}));
    // The other card is higher, or it is lower but not a low card
    assert(signalsOf(VR_NEUTRA, {5, 7}) == VCT_COMMANDS({busso}));
    assert(signalsOf(VR_NEUTRA, {3, 1}) == VCT_COMMANDS({busso}));

    // Not the first of the trick
    assert(signalsOf(VR_NEUTRA, {7}, &sameSuit) == VCT_COMMANDS({SP_VOLO}));
    assert(signalsOf(VR_NEUTRA, {7, 5}, &sameSuit) == VCT_COMMANDS({liscio}));
    assert(signalsOf(VR_NEUTRA, {5, 7}, &sameSuit).empty());
    assert(signalsOf(VR_NEUTRA, {7}, &otherSuit).empty());
    assert(signalsOf(VR_NEUTRA, {7, 5}, &otherSuit).empty());
}

static void testChitarella() {
    const CardSpec sameSuit = cardOf(COPPE, 9);
    const eSayPlayer busso = SP_BUSSO_LAMIGLIORE;
    const eSayPlayer lungo = SP_STRISCIO_NEHOTANTE;
    const eSayPlayer striscio = SP_LISCIO_NEHOANCORAPIUBASSE;

    assert(signalsOf(VR_CHITARELLA, {7}) == VCT_COMMANDS({SP_PIOMBO}));
    assert(signalsOf(VR_CHITARELLA, {5, 7}) == VCT_COMMANDS({busso}));
    assert(signalsOf(VR_CHITARELLA, {7, 5}) == VCT_COMMANDS({busso, striscio}));
    assert(signalsOf(VR_CHITARELLA, {4, 5, 7}) == VCT_COMMANDS({busso, lungo}));
    assert(signalsOf(VR_CHITARELLA, {7, 5, 4}) ==
           VCT_COMMANDS({busso, lungo, striscio}));
    assert(signalsOf(VR_CHITARELLA, {7}, &sameSuit).empty());
    assert(signalsOf(VR_CHITARELLA, {7, 5, 4}, &sameSuit).empty());
}

// Without signal: the expected list is empty
static void checkRomana(const std::vector<int>& numbers,
                        const VCT_COMMANDS& vctExpected) {
    assert(signalsOf(VR_ROMANA, numbers) == vctExpected);
    const CardSpec sameSuit = cardOf(COPPE, 9);
    assert(signalsOf(VR_ROMANA, numbers, &sameSuit).empty());
}

static void testRomanaSuit() {
    // 8 is the fante, 9 the cavallo, 10 the re
    checkRomana({5, 1, 3, 4}, {SP_LAMIGLIORE});
    checkRomana({5, 1, 2, 4}, {SP_LAMIGLIORE});
    checkRomana({5, 1, 3}, {});
    checkRomana({5, 1, 2, 3, 4}, {});
    checkRomana({3, 1, 4, 5}, {});

    checkRomana({7, 1, 4, 5}, {SP_VOGLIO_ILVENTICINQUE});
    checkRomana({7, 1, 4}, {});
    checkRomana({10, 1, 4}, {SP_VOGLIO_ILVENTICINQUE});
    checkRomana({4, 1, 10}, {});
    checkRomana({10, 1}, {});
    checkRomana({1, 4, 5, 6}, {SP_ALTRE_TRE});

    checkRomana({3, 2, 4, 5}, {SP_HO_ILVENTICINQUE});
    checkRomana({3, 2, 4}, {});
    checkRomana({2, 3, 4, 5}, {});
    checkRomana({4, 3, 2, 5}, {});

    checkRomana({7, 3, 4, 5}, {SP_BUSSO_ILTRE});
    checkRomana({7, 3, 4}, {});
    checkRomana({7, 2, 4, 5}, {SP_RIBUSSO_ILDUE});
    checkRomana({7, 2, 4}, {});

    checkRomana({4}, {SP_VOLO});
    checkRomana({1}, {SP_VOLO});
    checkRomana({7, 4}, {SP_ALTRA_CARTA});
    checkRomana({3, 4}, {SP_ALTRA_CARTA});
    checkRomana({3, 2}, {});
    checkRomana({7, 4, 5}, {SP_ALTRE_DUE});
    checkRomana({7, 4, 5, 6}, {SP_ALTRE_TRE});
    checkRomana({3, 4, 5, 6}, {SP_ALTRE_TRE});
    checkRomana({7, 4, 5, 6, 8}, {SP_ALTRE_LUNGO});
    checkRomana({7, 4, 5, 6, 8, 9}, {SP_ALTRE_LUNGO});

    // Napoletana: no signal until one of the three cards is played
    checkRomana({3, 1, 2, 4, 5}, {});
}

static void testRomanaPiombo() {
    const CardSpec played = cardOf(COPPE, 3);
    VCT_CARDSPEC vctHand = {played, cardOf(COPPE, 2), cardOf(BASTONI, 4),
                            cardOf(DENARI, 4)};
    VCT_COMMANDS vctSignals;
    const eSayPlayer vctPiombo[] = {SP_PIOMBO_UNPALO, SP_PIOMBO_DUEPALI,
                                    SP_PIOMBO_TREPALI};
    for (eSayPlayer piombo : vctPiombo) {
        SignalRules::GetSignals(VR_ROMANA, vctHand, played, NULL, vctSignals);
        assert(vctSignals == VCT_COMMANDS({piombo}));
        vctHand.pop_back();
    }
    // The last card of the suit and the missing suits together
    SignalRules::GetSignals(VR_ROMANA, {played}, played, NULL, vctSignals);
    assert(vctSignals == VCT_COMMANDS({SP_VOLO, SP_PIOMBO_TREPALI}));

    assert(SignalRules::GetSuitIxOfSignal(SP_PIOMBO_UNPALO, played) ==
           NOT_VALID_INDEX);
    assert(SignalRules::GetSuitIxOfSignal(SP_VOLO, played) == COPPE);
}

static void testMaxSignals() {
    const size_t vctMax[NUM_VARIANTS] = {8, 2, 3, 2};
    for (int seed = 1; seed <= 300; seed++) {
        Mazzo mazzo;
        mazzo.Init();
        mazzo.SetRandomSeed(seed);
        mazzo.Shuffle();
        VCT_CARDSPEC vctHand;
        CardSpec card;
        while (vctHand.size() < static_cast<size_t>(1 + seed % 10) &&
               mazzo.PickNextCard(&card)) {
            vctHand.push_back(card);
        }
        for (int variant = 0; variant < NUM_VARIANTS; variant++) {
            for (const CardSpec& toPlay : vctHand) {
                VCT_COMMANDS vctSignals;
                SignalRules::GetSignals(static_cast<eVariant>(variant), vctHand,
                                        toPlay, NULL, vctSignals);
                assert(vctSignals.size() <= vctMax[variant]);
            }
        }
    }
}

void testSignalRules() {
    std::cout << "Running SignalRules tests..." << std::endl;
    testBreda();
    testNeutra();
    testChitarella();
    testRomanaSuit();
    testRomanaPiombo();
    testMaxSignals();
    std::cout << "SignalRules tests PASSED" << std::endl;
}
