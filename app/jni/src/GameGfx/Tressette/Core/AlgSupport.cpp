#include "AlgSupport.h"

using namespace tressette;

enum ePizzico { PIZZ_ASSO = 0, PIZZ_DUE = 1, PIZZ_TRE = 2, NUM_PIZZICHI = 3 };

static void addSameKind(const bool (&isInHand)[NUM_SUITS],
                        eDeclGoodGame threeOfKind, eDeclGoodGame fourOfKind,
                        VCT_GOODGAMEDETAIL& vctGoodGames) {
    int count = 0;
    Uint8 missingSuitIx = NOT_VALID_INDEX;
    for (Uint8 suitIx = 0; suitIx < NUM_SUITS; suitIx++) {
        if (isInHand[suitIx]) {
            count++;
        } else {
            missingSuitIx = suitIx;
        }
    }
    if (count == NUM_SUITS) {
        vctGoodGames.push_back({fourOfKind, NOT_VALID_INDEX});
    } else if (count == NUM_SUITS - 1) {
        vctGoodGames.push_back({threeOfKind, missingSuitIx});
    }
}

void AlgSupport::GetAvailbDeclGoodGames(const VCT_CARDSPEC& vctCardsInHand,
                                        VCT_GOODGAMEDETAIL& vctGoodGames) {
    vctGoodGames.clear();

    bool isInHand[NUM_PIZZICHI][NUM_SUITS] = {};
    for (const CardSpec& card : vctCardsInHand) {
        int pizzico = card.GetCardIndex() % NUM_CARDS_SUIT;
        if (pizzico < NUM_PIZZICHI) {
            isInHand[pizzico][card.GetSuit()] = true;
        }
    }

    addSameKind(isInHand[PIZZ_DUE], TRE_DUE, QUATTRO_DUE, vctGoodGames);
    addSameKind(isInHand[PIZZ_TRE], TRE_TRE, QUATTRO_TRE, vctGoodGames);
    addSameKind(isInHand[PIZZ_ASSO], TRE_ASSI, QUATTRO_ASSI, vctGoodGames);

    for (Uint8 suitIx = 0; suitIx < NUM_SUITS; suitIx++) {
        if (isInHand[PIZZ_ASSO][suitIx] && isInHand[PIZZ_DUE][suitIx] &&
            isInHand[PIZZ_TRE][suitIx]) {
            vctGoodGames.push_back({NAPOLETANA, suitIx});
        }
    }
}
