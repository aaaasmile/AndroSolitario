#include "SignalRules.h"

using namespace tressette;

static bool isLowCard(const CardSpec& card) {
    return card.GetRank() < RANK_ASSO;
}

namespace {
// The cards of one suit in the hand, with the card to play
struct SuitInfo {
    SuitInfo(const VCT_CARDSPEC& vctHand, const CardSpec& cardToPlay) {
        for (const CardSpec& card : vctHand) {
            if (card.GetSuit() != cardToPlay.GetSuit()) {
                continue;
            }
            length++;
            hasTre = hasTre || card.GetRank() == RANK_TRE;
            hasDue = hasDue || card.GetRank() == RANK_DUE;
            hasAsso = hasAsso || card.GetRank() == RANK_ASSO;
            if (isLowCard(card)) {
                numLow++;
                hasLower = hasLower || card.GetRank() < cardToPlay.GetRank();
            }
        }
    }
    int length = 0;
    int numLow = 0;
    bool hasTre = false;
    bool hasDue = false;
    bool hasAsso = false;
    // a low card that is lower than the card to play
    bool hasLower = false;
};
}  // namespace

static int countMissingSuits(const VCT_CARDSPEC& vctHand) {
    bool hasSuit[NUM_SUITS] = {};
    for (const CardSpec& card : vctHand) {
        hasSuit[card.GetSuit()] = true;
    }
    int numMissing = 0;
    for (bool isPresent : hasSuit) {
        numMissing += isPresent ? 0 : 1;
    }
    return numMissing;
}

static void getNeutraSignals(const SuitInfo& suit, const CardSpec& cardToPlay,
                             const CardSpec* pFirstCard,
                             VCT_COMMANDS& vctSignals) {
    if (pFirstCard == NULL) {
        vctSignals.push_back(SP_BUSSO_LAMIGLIORE);
    } else if (pFirstCard->GetSuit() != cardToPlay.GetSuit()) {
        return;
    }
    if (suit.length == 1) {
        vctSignals.push_back(SP_VOLO);
    }
    if (suit.hasLower) {
        vctSignals.push_back(SP_LISCIO_NEHOANCORAPIUBASSE);
    }
}

static void getChitarellaSignals(const SuitInfo& suit,
                                 VCT_COMMANDS& vctSignals) {
    if (suit.length == 1) {
        vctSignals.push_back(SP_PIOMBO);
        return;
    }
    vctSignals.push_back(SP_BUSSO_LAMIGLIORE);
    if (suit.length >= 3) {
        vctSignals.push_back(SP_STRISCIO_NEHOTANTE);
    }
    if (suit.hasLower) {
        vctSignals.push_back(SP_LISCIO_NEHOANCORAPIUBASSE);
    }
}

// The signals of the suit exclude each other
static bool getRomanaSuitSignal(const SuitInfo& suit,
                                const VCT_CARDSPEC& vctHand,
                                const CardSpec& cardToPlay, eSayPlayer& eSay) {
    const bool isLow = isLowCard(cardToPlay);
    if (SignalRules::IsLaMeglio(vctHand, cardToPlay)) {
        eSay = SP_LAMIGLIORE;
        return true;
    }
    const bool isOnlyAsso = suit.hasAsso && !suit.hasTre && !suit.hasDue;
    if (isOnlyAsso && isLow &&
        (suit.numLow >= 3 ||
         (suit.numLow == 2 && cardToPlay.GetRank() == RANK_RE))) {
        eSay = SP_VOGLIO_ILVENTICINQUE;
        return true;
    }
    if (suit.hasTre && suit.hasDue && !suit.hasAsso && suit.numLow >= 2 &&
        cardToPlay.GetRank() == RANK_TRE) {
        eSay = SP_HO_ILVENTICINQUE;
        return true;
    }
    if (isLow && suit.numLow >= 3 && !suit.hasAsso &&
        suit.hasTre != suit.hasDue) {
        eSay = suit.hasTre ? SP_BUSSO_ILTRE : SP_RIBUSSO_ILDUE;
        return true;
    }
    if (suit.length == 1) {
        eSay = SP_VOLO;
        return true;
    }

    const int numLeft = suit.length - 1;
    const int numLowLeft = suit.numLow - (isLow ? 1 : 0);
    if (numLowLeft != numLeft) {
        return false;
    }
    switch (numLeft) {
        case 1:
            eSay = SP_ALTRA_CARTA;
            break;
        case 2:
            eSay = SP_ALTRE_DUE;
            break;
        case 3:
            eSay = SP_ALTRE_TRE;
            break;
        default:
            eSay = SP_ALTRE_LUNGO;
            break;
    }
    return true;
}

static void getRomanaSignals(const SuitInfo& suit, const VCT_CARDSPEC& vctHand,
                             const CardSpec& cardToPlay,
                             VCT_COMMANDS& vctSignals) {
    eSayPlayer eSay = SP_LAMIGLIORE;
    if (getRomanaSuitSignal(suit, vctHand, cardToPlay, eSay)) {
        vctSignals.push_back(eSay);
    }
    switch (countMissingSuits(vctHand)) {
        case 1:
            vctSignals.push_back(SP_PIOMBO_UNPALO);
            break;
        case 2:
            vctSignals.push_back(SP_PIOMBO_DUEPALI);
            break;
        case 3:
            vctSignals.push_back(SP_PIOMBO_TREPALI);
            break;
        default:
            break;
    }
}

void SignalRules::GetSignals(eVariant variant, const VCT_CARDSPEC& vctHand,
                             const CardSpec& cardToPlay,
                             const CardSpec* pFirstCard,
                             VCT_COMMANDS& vctSignals) {
    vctSignals.clear();
    const SuitInfo suit(vctHand, cardToPlay);
    switch (variant) {
        case VR_BREDA:
            vctSignals = {SP_BUSSO_LAMIGLIORE,   SP_VOLO,
                          SP_STRISCIO_NEHOTANTE, SP_PUNTO_ANCORAUNA,
                          SP_VIA_DAQUESTOGIOCO,  SP_HO_ILTRE,
                          SP_HO_ILDUE,           SP_HO_ASSO};
            break;
        case VR_NEUTRA:
            getNeutraSignals(suit, cardToPlay, pFirstCard, vctSignals);
            break;
        case VR_CHITARELLA:
            if (pFirstCard == NULL) {
                getChitarellaSignals(suit, vctSignals);
            }
            break;
        case VR_ROMANA:
            if (pFirstCard == NULL) {
                getRomanaSignals(suit, vctHand, cardToPlay, vctSignals);
            }
            break;
    }
}

bool SignalRules::IsLaMeglio(const VCT_CARDSPEC& vctHand,
                             const CardSpec& cardToPlay) {
    const SuitInfo suit(vctHand, cardToPlay);
    return isLowCard(cardToPlay) && suit.hasAsso &&
           suit.hasTre != suit.hasDue && suit.numLow >= 2;
}

Uint8 SignalRules::GetSuitIxOfSignal(eSayPlayer eSay,
                                     const CardSpec& cardToPlay) {
    switch (eSay) {
        case SP_PIOMBO_UNPALO:
        case SP_PIOMBO_DUEPALI:
        case SP_PIOMBO_TREPALI:
            return NOT_VALID_INDEX;
        default:
            return static_cast<Uint8>(cardToPlay.GetSuit());
    }
}
