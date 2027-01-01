#include "HiddenHands.h"

#include <algorithm>

using namespace tressette;

static const int NUM_OWNER_SETS = 1 << NUM_PLAYERS;

HiddenHands::HiddenHands() : _myIndex(NOT_VALID_INDEX) {
    std::fill(_vctOwners, _vctOwners + NUM_CARDS, 0);
    std::fill(_vctNumCards, _vctNumCards + NUM_PLAYERS, 0);
}

void HiddenHands::NewGiocata(Uint8 myIndex, const VCT_CARDSPEC& vctMyCards) {
    SDL_assert(myIndex < NUM_PLAYERS);
    _myIndex = myIndex;
    const Uint8 others =
        static_cast<Uint8>((NUM_OWNER_SETS - 1) & ~(1 << myIndex));
    std::fill(_vctOwners, _vctOwners + NUM_CARDS, others);
    std::fill(_vctNumCards, _vctNumCards + NUM_PLAYERS,
              static_cast<int>(NUM_CARDS_HAND));
    for (const CardSpec& card : vctMyCards) {
        _vctOwners[card.GetCardIndex()] = 0;
    }
}

void HiddenHands::CardPlayed(Uint8 playerIx, const CardSpec& card,
                             eSUIT suitLed) {
    SDL_assert(playerIx < NUM_PLAYERS);
    _vctOwners[card.GetCardIndex()] = 0;
    _vctNumCards[playerIx]--;
    if (card.GetSuit() != suitLed) {
        for (int i = 0; i < NUM_CARDS_SUIT; i++) {
            setNotOwner(suitLed * NUM_CARDS_SUIT + i, playerIx);
        }
    }
}

void HiddenHands::setOwner(int cardIx, Uint8 playerIx) {
    _vctOwners[cardIx] &= static_cast<Uint8>(1 << playerIx);
}

void HiddenHands::setNotOwner(int cardIx, Uint8 playerIx) {
    _vctOwners[cardIx] &= static_cast<Uint8>(~(1 << playerIx));
}

void HiddenHands::GoodGameDeclared(Uint8 playerIx, eDeclGoodGame goodGame,
                                   Uint8 suitIx) {
    if (playerIx == _myIndex) {
        return;
    }
    // Index in the suit: 0 is the asso, 1 the 2, 2 the 3
    int indexInSuit = 0;
    switch (goodGame) {
        case NAPOLETANA:
            for (int i = 0; i < 3; i++) {
                setOwner(suitIx * NUM_CARDS_SUIT + i, playerIx);
            }
            return;
        case TRE_ASSI:
        case QUATTRO_ASSI:
            indexInSuit = 0;
            break;
        case TRE_DUE:
        case QUATTRO_DUE:
            indexInSuit = 1;
            break;
        case TRE_TRE:
        case QUATTRO_TRE:
            indexInSuit = 2;
            break;
    }
    for (int suit = 0; suit < NUM_SUITS; suit++) {
        const int cardIx = suit * NUM_CARDS_SUIT + indexInSuit;
        if (suit == suitIx) {
            setNotOwner(cardIx, playerIx);
        } else {
            setOwner(cardIx, playerIx);
        }
    }
}

bool HiddenHands::CanHave(Uint8 playerIx, const CardSpec& card) const {
    return (_vctOwners[card.GetCardIndex()] & (1 << playerIx)) != 0;
}

bool HiddenHands::CanBeat(Uint8 playerIx, const CardSpec& card) const {
    for (Uint8 i = 0; i < NUM_CARDS_SUIT; i++) {
        CardSpec other;
        other.SetCardIndex(
            static_cast<Uint8>(card.GetSuit() * NUM_CARDS_SUIT + i));
        if (other.GetRank() > card.GetRank() && CanHave(playerIx, other)) {
            return true;
        }
    }
    return false;
}

// Is there a way to give the cards that are left? vctNumCards has the cards
// still missing in each hand, vctCount the number of cards for each set of
// possible owners. It is enough to check that no group of players must take
// more cards than it has room for.
static bool isPossible(const int (&vctNumCards)[NUM_PLAYERS],
                       const int (&vctCount)[NUM_OWNER_SETS]) {
    for (int group = 1; group < NUM_OWNER_SETS; group++) {
        int room = 0;
        for (int player = 0; player < NUM_PLAYERS; player++) {
            room += (group & (1 << player)) != 0 ? vctNumCards[player] : 0;
        }
        for (int owners = 1; owners <= group; owners++) {
            room -= (owners & ~group) == 0 ? vctCount[owners] : 0;
        }
        if (room < 0) {
            return false;
        }
    }
    return true;
}

void HiddenHands::Deal(VCT_CARDSPEC (&vctHands)[NUM_PLAYERS]) const {
    int vctNumCards[NUM_PLAYERS];
    int vctCount[NUM_OWNER_SETS] = {};
    for (int player = 0; player < NUM_PLAYERS; player++) {
        vctHands[player].clear();
        vctNumCards[player] = player == _myIndex ? 0 : _vctNumCards[player];
    }
    for (int i = 0; i < NUM_CARDS; i++) {
        vctCount[_vctOwners[i]]++;
    }
    SDL_assert(isPossible(vctNumCards, vctCount));

    for (int i = 0; i < NUM_CARDS; i++) {
        const int owners = _vctOwners[i];
        if (owners == 0) {
            continue;
        }
        vctCount[owners]--;

        // A player with more missing cards has more chances
        int chosen = NOT_VALID_INDEX;
        int totalRoom = 0;
        for (int player = 0; player < NUM_PLAYERS; player++) {
            const int room = vctNumCards[player];
            if ((owners & (1 << player)) == 0 || room == 0) {
                continue;
            }
            vctNumCards[player]--;
            const bool isAdmitted = isPossible(vctNumCards, vctCount);
            vctNumCards[player]++;
            if (!isAdmitted) {
                continue;
            }
            totalRoom += room;
            if (SDL_rand(totalRoom) < room) {
                chosen = player;
            }
        }
        SDL_assert(chosen != NOT_VALID_INDEX);
        if (chosen == NOT_VALID_INDEX) {
            continue;
        }
        vctNumCards[chosen]--;
        CardSpec card;
        card.SetCardIndex(static_cast<Uint8>(i));
        vctHands[chosen].push_back(card);
    }
}
