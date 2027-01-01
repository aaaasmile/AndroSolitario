#include <cassert>
#include <iostream>

#include "../Core/AlgPlayer.h"

using namespace tressette;

// Accepts everything and keeps the last card
class TableCore : public I_CORE_Game {
   public:
    virtual bool PlayCard(Uint8, const CardSpec& card) {
        cardPlayed = card;
        return true;
    }
    virtual bool DeclareGoodGame(Uint8, eDeclGoodGame, Uint8) { return true; }
    virtual bool Say(Uint8, eSayPlayer) { return true; }
    virtual void GetAdmittedCommands(VCT_COMMANDS& vctCommands, Uint8) {
        vctCommands.clear();
    }
    virtual void AbandonGame(Uint8) {}

    CardSpec cardPlayed;
};

static CardSpec cardOf(eSUIT suit, int number) {
    CardSpec card;
    card.SetCardIndex(static_cast<Uint8>(suit * NUM_CARDS_SUIT + number - 1));
    return card;
}

// The player 0, the partner is 2
struct PlayerAtTable {
    explicit PlayerAtTable(const VCT_CARDSPEC& vctCards) {
        assert(vctCards.size() == NUM_CARDS_HAND);
        player.ALG_SetCoreInterface(&core);
        player.ALG_SetPlayerIndex(0);
        player.ALG_SetLevel(STANDARD);
        player.ALG_NewMatch(NUM_PLAYERS);
        player.ALG_NewGiocata(vctCards, 0);
    }
    bool isPlaying(const CardSpec& expected) {
        LPErrInApp error = player.ALG_HaveToPlay();
        assert(error == NULL);
        return core.cardPlayed == expected;
    }
    TableCore core;
    AlgPlayer player;
};

// 10 is the re
static void testOpening() {
    // Napoletana, also if it is not the longest suit
    PlayerAtTable napola({cardOf(COPPE, 1), cardOf(COPPE, 2), cardOf(COPPE, 3),
                          cardOf(SPADE, 4), cardOf(SPADE, 5), cardOf(SPADE, 6),
                          cardOf(SPADE, 7), cardOf(SPADE, 8),
                          cardOf(BASTONI, 4), cardOf(DENARI, 4)});
    assert(napola.isPlaying(cardOf(COPPE, 3)));

    // 5-2-2-1, asso alone in the long suit: it stays in the hand
    PlayerAtTable onlyAsso(
        {cardOf(SPADE, 1), cardOf(SPADE, 4), cardOf(SPADE, 5), cardOf(SPADE, 6),
         cardOf(SPADE, 9), cardOf(COPPE, 3), cardOf(COPPE, 4),
         cardOf(BASTONI, 3), cardOf(BASTONI, 4), cardOf(DENARI, 4)});
    assert(onlyAsso.isPlaying(cardOf(SPADE, 9)));

    // 4-3-2-1 with 2 and 3
    PlayerAtTable venticinque({cardOf(DENARI, 2), cardOf(DENARI, 3),
                               cardOf(DENARI, 5), cardOf(DENARI, 6),
                               cardOf(COPPE, 1), cardOf(COPPE, 4),
                               cardOf(COPPE, 10), cardOf(SPADE, 4),
                               cardOf(SPADE, 5), cardOf(BASTONI, 10)});
    assert(venticinque.isPlaying(cardOf(DENARI, 3)));

    // The same with asso and 3: the best scartino
    PlayerAtTable ventinove({cardOf(DENARI, 1), cardOf(DENARI, 3),
                             cardOf(DENARI, 5), cardOf(DENARI, 6),
                             cardOf(COPPE, 1), cardOf(COPPE, 4),
                             cardOf(COPPE, 10), cardOf(SPADE, 4),
                             cardOf(SPADE, 5), cardOf(BASTONI, 10)});
    assert(ventinove.isPlaying(cardOf(DENARI, 6)));

    // 3-3-2-2: the two long suits have the asso, so a suit without it
    PlayerAtTable weak({cardOf(DENARI, 1), cardOf(DENARI, 5), cardOf(DENARI, 6),
                        cardOf(COPPE, 1), cardOf(COPPE, 4), cardOf(COPPE, 10),
                        cardOf(SPADE, 1), cardOf(SPADE, 5), cardOf(BASTONI, 4),
                        cardOf(BASTONI, 8)});
    assert(weak.isPlaying(cardOf(BASTONI, 8)));

    // 3-3-2-2 with an asso in each suit: back to the first choice
    PlayerAtTable fourAssi({cardOf(DENARI, 1), cardOf(DENARI, 5),
                            cardOf(DENARI, 6), cardOf(COPPE, 1),
                            cardOf(COPPE, 2), cardOf(COPPE, 10),
                            cardOf(SPADE, 1), cardOf(SPADE, 5),
                            cardOf(BASTONI, 1), cardOf(BASTONI, 8)});
    assert(fourAssi.isPlaying(cardOf(COPPE, 10)));
}

static const VCT_CARDSPEC g_MixedHand = {
    cardOf(COPPE, 1),   cardOf(COPPE, 2),   cardOf(COPPE, 4),
    cardOf(COPPE, 5),   cardOf(SPADE, 1),   cardOf(SPADE, 5),
    cardOf(BASTONI, 4), cardOf(BASTONI, 8), cardOf(BASTONI, 9),
    cardOf(BASTONI, 10)};

static void testAnswerToBusso() {
    PlayerAtTable t(g_MixedHand);
    t.player.ALG_PlayerHasSaid(2, SP_BUSSO_LAMIGLIORE);
    t.player.ALG_PlayerHasPlayed(2, cardOf(COPPE, 6));
    t.player.ALG_PlayerHasPlayed(3, cardOf(COPPE, 3));
    assert(t.isPlaying(cardOf(COPPE, 2)));

    // Only the partner: here the trick is lost and the 2 stays in the hand
    PlayerAtTable other(g_MixedHand);
    other.player.ALG_PlayerHasSaid(3, SP_BUSSO_LAMIGLIORE);
    other.player.ALG_PlayerHasPlayed(1, cardOf(COPPE, 3));
    other.player.ALG_PlayerHasPlayed(2, cardOf(COPPE, 6));
    other.player.ALG_PlayerHasPlayed(3, cardOf(COPPE, 7));
    LPErrInApp error = other.player.ALG_HaveToPlay();
    assert(error == NULL);
    assert(other.core.cardPlayed.GetPoints() == 0);
}

static void testAssoToPartner() {
    // Last to play, the partner takes
    PlayerAtTable last(g_MixedHand);
    last.player.ALG_PlayerHasPlayed(1, cardOf(COPPE, 6));
    last.player.ALG_PlayerHasPlayed(2, cardOf(COPPE, 10));
    last.player.ALG_PlayerHasPlayed(3, cardOf(COPPE, 7));
    assert(last.isPlaying(cardOf(COPPE, 1)));

    // An opponent still has to play, but nobody has a better card than the 3
    PlayerAtTable third(g_MixedHand);
    third.player.ALG_PlayerHasPlayed(2, cardOf(COPPE, 3));
    third.player.ALG_PlayerHasPlayed(3, cardOf(COPPE, 7));
    assert(third.isPlaying(cardOf(COPPE, 1)));

    // Without the suit, the asso of another suit
    PlayerAtTable discard(g_MixedHand);
    discard.player.ALG_PlayerHasPlayed(2, cardOf(DENARI, 3));
    discard.player.ALG_PlayerHasPlayed(3, cardOf(DENARI, 7));
    LPErrInApp error = discard.player.ALG_HaveToPlay();
    assert(error == NULL);
    assert(discard.core.cardPlayed.GetRank() == RANK_ASSO);
}

static void testNothingToPlay() {
    AlgPlayer player;
    LPErrInApp error = player.ALG_HaveToPlay();
    assert(error != NULL);
}

void testAlgPlayer() {
    std::cout << "Running AlgPlayer tests..." << std::endl;
    testOpening();
    testAnswerToBusso();
    testAssoToPartner();
    testNothingToPlay();
    std::cout << "AlgPlayer tests PASSED" << std::endl;
}
