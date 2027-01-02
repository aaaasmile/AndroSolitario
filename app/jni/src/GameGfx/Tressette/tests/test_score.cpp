#include <cassert>
#include <iostream>
#include <vector>

#include "../Core/MatchStateWithScore.h"
#include "../Core/Mazzo.h"

using namespace tressette;

typedef std::vector<int> VCT_INDEX;

static CardSpec makeCard(int index) {
    CardSpec card;
    card.SetCardIndex(static_cast<Uint8>(index));
    return card;
}

static void playTrick(MatchStateWithScore& score, int startIx,
                      const VCT_INDEX& cards) {
    for (int i = 0; i < NUM_PLAYERS; i++) {
        score.PlayerPlay((startIx + i) % NUM_PLAYERS, makeCard(cards[i]));
    }
    score.ManoEnd();
}

// The card that takes must be the first one: the starting player wins
static void playTrickWonBy(MatchStateWithScore& score, int winnerIx,
                           const VCT_INDEX& cards) {
    playTrick(score, winnerIx, cards);
    assert(score.GetManoWinner() == winnerIx);
}

// Team 1 takes all the tricks except one, made of the cards "special", that
// goes to team 0. The first card of "special" must take the trick.
static void playGiocataWithOneTrick(MatchStateWithScore& score,
                                    const VCT_INDEX& special, bool isLast) {
    std::vector<VCT_INDEX> tricks;
    VCT_INDEX trick;
    // By rank, from the 3 to the 4, so that the first card always takes
    const int highToLow[NUM_CARDS_SUIT] = {2, 1, 0, 9, 8, 7, 6, 5, 4, 3};
    for (int rank : highToLow) {
        for (int suit = 0; suit < NUM_SUITS; suit++) {
            int index = suit * NUM_CARDS_SUIT + rank;
            bool isSpecial = false;
            for (int specialIndex : special) {
                isSpecial = isSpecial || specialIndex == index;
            }
            if (isSpecial) {
                continue;
            }
            trick.push_back(index);
            if (trick.size() == NUM_CARDS_PLAYED) {
                tricks.push_back(trick);
                trick.clear();
            }
        }
    }
    assert(tricks.size() == NUM_HANDS - 1);

    // After MatchStart the giocata is ready, maybe with good games declared
    if (score.IsGiocataEnd()) {
        score.GiocataStart();
    }
    if (!isLast) {
        playTrickWonBy(score, 2, special);
    }
    for (const VCT_INDEX& cards : tricks) {
        assert(!score.IsGiocataEnd());
        playTrickWonBy(score, 3, cards);
    }
    if (isLast) {
        playTrickWonBy(score, 2, special);
    }
    assert(score.IsGiocataEnd());
    assert(score.GetManoRound() == NUM_HANDS);
}

// 4 of each suit: no points
static const VCT_INDEX NO_POINTS = {3, 13, 23, 33};
static const VCT_INDEX TWO_PEZZE = {2, 1, 13, 23};
static const VCT_INDEX THREE_PEZZE = {2, 1, 9, 13};

static void assertPoints(MatchStateWithScore& score, int team0, int team1) {
    assert(score.GetPointsPlayer(0) == team0);
    assert(score.GetPointsPlayer(1) == team1);
    assert(score.GetPointsPlayer(2) == team0);
    assert(score.GetPointsPlayer(3) == team1);
}

static void testTrickWinner() {
    MatchStateWithScore score;
    score.MatchStart();
    assert(score.GetManoWinner() == NOT_VALID_INDEX);

    // re, 3, asso, 2 of bastoni: the 3 takes
    playTrick(score, 0, {9, 2, 0, 1});
    assert(score.GetManoWinner() == 1);
    // 4 of coppe first, the higher cards of other suits do not count
    playTrick(score, 1, {13, 2, 22, 32});
    assert(score.GetManoWinner() == 1);
    // 4 of coppe, 3 of spade, 7 of coppe, 2 of denari: the 7 takes
    playTrick(score, 3, {13, 32, 16, 21});
    assert(score.GetManoWinner() == 1);
    // the last card takes: 4, 5, 6, 7 of denari from player 0
    playTrick(score, 0, {23, 24, 25, 26});
    assert(score.GetManoWinner() == 3);
    // the first one takes
    playTrick(score, 2, {30, 39, 38, 37});
    assert(score.GetManoWinner() == 2);
    assert(score.GetManoRound() == 5);
    assert(!score.IsGiocataEnd());
}

static void testElevenPoints() {
    for (int seed = 1; seed <= 200; seed++) {
        Mazzo mazzo;
        mazzo.Init();
        mazzo.SetRandomSeed(seed);
        mazzo.Shuffle();

        MatchStateWithScore score;
        score.MatchStart();
        int startIx = seed % NUM_PLAYERS;
        for (int i = 0; i < NUM_HANDS; i++) {
            VCT_INDEX cards;
            CardSpec card;
            for (int k = 0; k < NUM_CARDS_PLAYED; k++) {
                bool isValid = mazzo.PickNextCard(&card);
                assert(isValid);
                cards.push_back(card.GetCardIndex());
            }
            playTrick(score, startIx, cards);
            startIx = score.GetManoWinner();
        }
        assert(score.IsGiocataEnd());
        assert(score.GetPointsPlayer(0) + score.GetPointsPlayer(1) == 11);
        int winner = score.GetGiocataWinner();
        assert(winner == 0 || winner == 1);
        assert(score.GetPointsPlayer(winner) >
               score.GetPointsPlayer(1 - winner));
    }
}

static void testGiocataPoints() {
    MatchStateWithScore score;

    // Two pezze are not enough for a point
    score.MatchStart();
    playGiocataWithOneTrick(score, TWO_PEZZE, false);
    assertPoints(score, 0, 11);
    assert(score.GetGiocataWinner() == 1);

    score.MatchStart();
    playGiocataWithOneTrick(score, THREE_PEZZE, false);
    assertPoints(score, 1, 10);

    // The asso is a point alone
    score.MatchStart();
    playGiocataWithOneTrick(score, {0, 3, 4, 5}, false);
    assertPoints(score, 1, 10);

    // The last trick gives one point, also without cards of value
    score.MatchStart();
    playGiocataWithOneTrick(score, NO_POINTS, true);
    assertPoints(score, 1, 10);

    GiocataInfo info;
    assert(score.GetNumGiocateInCurrMatch() == 1);
    assert(score.GetGiocataInfo(0, info));
    assert(info.points[0] == 1 && info.points[1] == 10);
    assert(info.teamWinnerIx == 1);
    assert(!score.GetGiocataInfo(1, info));
}

static void testGoodGamePoints() {
    MatchStateWithScore score;
    score.SetScoreGoal(4);
    score.MatchStart();
    score.DeclareGoodGame(2, TRE_ASSI);
    assertPoints(score, 0, 0);
    score.DeclareGoodGame(0, QUATTRO_DUE);
    score.DeclareGoodGame(3, NAPOLETANA);
    // The points count only at the end of the giocata
    assertPoints(score, 0, 0);
    assert(!score.IsMatchEnd());
    playGiocataWithOneTrick(score, NO_POINTS, true);
    assertPoints(score, 1 + 7, 10 + 3);
    GiocataInfo info;
    assert(score.GetGiocataInfo(0, info));
    assert(info.points[0] == 1 && info.points[1] == 10);
    assert(info.goodGamePoints[0] == 7 && info.goodGamePoints[1] == 3);
    assert(score.IsMatchEnd());
    assert(score.GetMatchWinner() == 1);

    // Good games are for the match, they do not change the giocata winner
    score.SetScoreGoal(SCORE_GOAL);
    score.MatchStart();
    assertPoints(score, 0, 0);
    playGiocataWithOneTrick(score, NO_POINTS, true);
    assert(score.GetGiocataWinner() == 1);
    score.GetGiocataInfo(0, info);
    assert(info.goodGamePoints[0] == 0 && info.goodGamePoints[1] == 0);
}

static void testScoreGoal() {
    MatchStateWithScore score;
    assert(score.GetScoreGoal() == 33);
    score.MatchStart();
    for (int giocata = 1; giocata <= 3; giocata++) {
        assert(!score.IsMatchEnd());
        playGiocataWithOneTrick(score, TWO_PEZZE, false);
        assertPoints(score, 0, 11 * giocata);
    }
    assert(score.IsMatchEnd());
    assert(score.GetMatchWinner() == 1);
    assert(!score.IsGameAbandoned());

    score.SetScoreGoal(11);
    for (int match = 0; match < 2; match++) {
        score.MatchStart();
        assert(score.GetScoreGoal() == 11);
        assert(!score.IsMatchEnd());
        playGiocataWithOneTrick(score, TWO_PEZZE, false);
        assert(score.IsMatchEnd());
    }
}

static void testDrawContinues() {
    MatchStateWithScore score;
    score.SetScoreGoal(10);
    score.MatchStart();

    // 9 points of good games and 1:10 in the giocata: both are at the goal
    score.DeclareGoodGame(0, TRE_TRE);
    score.DeclareGoodGame(0, TRE_DUE);
    score.DeclareGoodGame(2, TRE_ASSI);
    playGiocataWithOneTrick(score, NO_POINTS, true);
    assertPoints(score, 10, 10);
    assert(score.IsGiocataEnd());
    assert(!score.IsMatchEnd());
    assert(score.GetMatchWinner() == NOT_VALID_INDEX);

    playGiocataWithOneTrick(score, NO_POINTS, true);
    assertPoints(score, 11, 20);
    assert(score.IsMatchEnd());
    assert(score.GetMatchWinner() == 1);
}

// The first trick with the good games declared before it
static void playFirstTrick(MatchStateWithScore& score, eVariant variant,
                           int numGoodGames0, int numGoodGames1) {
    score.SetVariant(variant);
    score.SetScoreGoal(6);
    score.MatchStart();
    for (int i = 0; i < numGoodGames0; i++) {
        score.DeclareGoodGame(0, TRE_TRE);
    }
    for (int i = 0; i < numGoodGames1; i++) {
        score.DeclareGoodGame(3, TRE_DUE);
    }
    playTrickWonBy(score, 1, NO_POINTS);
}

static void testEndAfterFirstTrick() {
    MatchStateWithScore score;
    GiocataInfo info;

    playFirstTrick(score, VR_ROMANA, 2, 1);
    assert(score.IsGiocataEnd() && score.IsMatchEnd());
    assert(score.GetManoRound() == 1);
    assert(score.GetGiocataWinner() == 0);
    assert(score.GetMatchWinner() == 0);
    assertPoints(score, 6, 3);
    assert(score.GetNumGiocateInCurrMatch() == 1);
    assert(score.GetGiocataInfo(0, info));
    assert(info.points[0] == 0 && info.points[1] == 0);
    assert(info.goodGamePoints[0] == 6 && info.goodGamePoints[1] == 3);
    assert(info.teamWinnerIx == 0);

    // Both at the goal: who has more points
    playFirstTrick(score, VR_ROMANA, 2, 3);
    assert(score.IsMatchEnd());
    assert(score.GetMatchWinner() == 1);
    assertPoints(score, 6, 9);

    // Equal points, nobody at the goal, and another variant: it goes on
    playFirstTrick(score, VR_ROMANA, 2, 2);
    assert(!score.IsGiocataEnd() && !score.IsMatchEnd());
    assertPoints(score, 0, 0);
    playFirstTrick(score, VR_ROMANA, 1, 0);
    assert(!score.IsGiocataEnd() && !score.IsMatchEnd());
    for (eVariant variant : {VR_BREDA, VR_NEUTRA, VR_CHITARELLA}) {
        playFirstTrick(score, variant, 2, 1);
        assert(!score.IsGiocataEnd() && !score.IsMatchEnd());
        assertPoints(score, 0, 0);
    }

    // Only after the first trick, and the points of the match count too
    playFirstTrick(score, VR_ROMANA, 2, 2);
    playTrickWonBy(score, 1, NO_POINTS);
    assert(!score.IsGiocataEnd());

    score.SetScoreGoal(14);
    score.MatchStart();
    playGiocataWithOneTrick(score, TWO_PEZZE, false);
    assertPoints(score, 0, 11);
    assert(!score.IsMatchEnd());
    score.GiocataStart();
    score.DeclareGoodGame(1, NAPOLETANA);
    playTrickWonBy(score, 0, NO_POINTS);
    assert(score.IsMatchEnd());
    assert(score.GetMatchWinner() == 1);
    assertPoints(score, 0, 14);
}

static void testAbandon() {
    MatchStateWithScore score;
    score.MatchStart();
    score.SetTheWinnerBecauseAbandon(0);
    assert(score.IsMatchEnd());
    assert(score.IsGameAbandoned());
    assert(score.GetMatchWinner() == 0);
    score.MatchStart();
    assert(!score.IsMatchEnd());
    assert(!score.IsGameAbandoned());
}

void testScore() {
    std::cout << "Running Score tests..." << std::endl;
    testTrickWinner();
    testElevenPoints();
    testGiocataPoints();
    testGoodGamePoints();
    testScoreGoal();
    testDrawContinues();
    testEndAfterFirstTrick();
    testAbandon();
    std::cout << "Score tests PASSED" << std::endl;
}
