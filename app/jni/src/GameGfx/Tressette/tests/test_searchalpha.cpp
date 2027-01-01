#include <algorithm>
#include <cassert>
#include <iostream>
#include <random>

#include "../Core/HiddenHands.h"
#include "../Core/SearchAlpha/AlgABSolver.h"

using namespace tressette;

static CardSpec cardOf(int index) {
    CardSpec card;
    card.SetCardIndex(static_cast<Uint8>(index));
    return card;
}

static bool contains(const VCT_CARDSPEC& vctCards, const CardSpec& card) {
    return std::find(vctCards.begin(), vctCards.end(), card) != vctCards.end();
}

static void testHand() {
    Hand hand;
    assert(hand.IsEmpty());
    for (int i = 0; i < NUM_CARDS; i++) {
        const CardSpec card = cardOf(i);
        const int pos = Hand::PosOfCard(card);
        assert(Hand::CardOfPos(pos) == card);
        assert(Hand::SuitOfPos(pos) == card.GetSuit());
        assert(Hand::PointsOfPos(pos) == card.GetPoints());
        assert(!hand.Has(pos));
        hand.Add(pos);
        assert(hand.Has(pos));
    }
    for (int i = 0; i < NUM_CARDS_SUIT; i++) {
        assert(hand.HasSuit(COPPE));
        hand.Remove(Hand::PosOfCard(cardOf(NUM_CARDS_SUIT + i)));
    }
    assert(!hand.HasSuit(COPPE));
    assert(hand.HasSuit(BASTONI) && hand.HasSuit(DENARI) &&
           hand.HasSuit(SPADE));
}

// The rules written again in the simplest way, without any pruning
struct SimpleState {
    VCT_CARDSPEC vctHands[NUM_PLAYERS];
    VCT_CARDSPEC vctTrick;
    int startIx;
};

static VCT_CARDSPEC simpleAdmitted(const SimpleState& state, int playerIx) {
    const VCT_CARDSPEC& hand = state.vctHands[playerIx];
    VCT_CARDSPEC vctSuit;
    for (const CardSpec& card : hand) {
        if (!state.vctTrick.empty() &&
            card.GetSuit() == state.vctTrick[0].GetSuit()) {
            vctSuit.push_back(card);
        }
    }
    return vctSuit.empty() ? hand : vctSuit;
}

// Thirds of team 0 less thirds of team 1, if everyone plays the best card
static int simpleSolve(const SimpleState& state);

static int simplePlay(SimpleState state, int playerIx, const CardSpec& card) {
    VCT_CARDSPEC& hand = state.vctHands[playerIx];
    hand.erase(std::find(hand.begin(), hand.end(), card));
    state.vctTrick.push_back(card);
    if (state.vctTrick.size() < NUM_PLAYERS) {
        return simpleSolve(state);
    }
    int winner = 0;
    int thirds = hand.empty() ? 3 : 0;
    for (int i = 0; i < NUM_PLAYERS; i++) {
        const CardSpec& played = state.vctTrick[i];
        thirds += played.GetPoints();
        if (played.GetSuit() == state.vctTrick[winner].GetSuit() &&
            played.GetRank() > state.vctTrick[winner].GetRank()) {
            winner = i;
        }
    }
    state.startIx = (state.startIx + winner) % NUM_PLAYERS;
    state.vctTrick.clear();
    const int diff = state.startIx % NUM_TEAMS == 0 ? thirds : -thirds;
    return hand.empty() ? diff : diff + simpleSolve(state);
}

static int simpleSolve(const SimpleState& state) {
    const int playerIx =
        (state.startIx + static_cast<int>(state.vctTrick.size())) % NUM_PLAYERS;
    const bool isMax = playerIx % NUM_TEAMS == 0;
    int best = isMax ? -99 : 99;
    for (const CardSpec& card : simpleAdmitted(state, playerIx)) {
        const int score = simplePlay(state, playerIx, card);
        best = isMax ? std::max(best, score) : std::min(best, score);
    }
    return best;
}

static void testSolverIsExact() {
    std::mt19937 generator(7);
    AlgABSolver solver(1000000);
    for (int i = 0; i < 120; i++) {
        std::vector<int> vctDeck;
        for (int k = 0; k < NUM_CARDS; k++) {
            vctDeck.push_back(k);
        }
        std::shuffle(vctDeck.begin(), vctDeck.end(), generator);

        // From 2 to 4 cards in the hand, from 0 to 3 already on the table
        const int numCards = 2 + i % 3;
        const int numOnTrick = (i / 3) % NUM_PLAYERS;
        SimpleState simple;
        simple.startIx = (i / 12) % NUM_PLAYERS;
        for (int player = 0; player < NUM_PLAYERS; player++) {
            for (int k = 0; k < numCards; k++) {
                simple.vctHands[player].push_back(cardOf(vctDeck.back()));
                vctDeck.pop_back();
            }
        }
        for (int k = 0; k < numOnTrick; k++) {
            const int player = (simple.startIx + k) % NUM_PLAYERS;
            const CardSpec card = simpleAdmitted(simple, player)[0];
            VCT_CARDSPEC& hand = simple.vctHands[player];
            hand.erase(std::find(hand.begin(), hand.end(), card));
            simple.vctTrick.push_back(card);
        }

        StateAB state(static_cast<Uint8>(simple.startIx));
        for (Uint8 player = 0; player < NUM_PLAYERS; player++) {
            for (const CardSpec& card : simple.vctHands[player]) {
                state.AddCardToHand(player, card);
            }
        }
        for (const CardSpec& card : simple.vctTrick) {
            state.AddCardOnTrick(card);
        }

        const int playerIx = (simple.startIx + numOnTrick) % NUM_PLAYERS;
        assert(state.GetPlayerOnTurn() == playerIx);
        VCT_MOVESCORE vctScores;
        solver.Solve(state, vctScores);
        const VCT_CARDSPEC vctAdmitted = simpleAdmitted(simple, playerIx);
        assert(vctScores.size() == vctAdmitted.size());
        for (const MoveScore& move : vctScores) {
            assert(contains(vctAdmitted, move.card));
            const int expected = simplePlay(simple, playerIx, move.card);
            assert(move.score ==
                   (playerIx % NUM_TEAMS == 0 ? expected : -expected));
        }
    }
}

static void testSolverLimit() {
    // A whole giocata is too big: the result is the one of the last complete
    // step, and it is always the same
    StateAB state(0);
    for (int i = 0; i < NUM_CARDS; i++) {
        state.AddCardToHand(static_cast<Uint8>(i % NUM_PLAYERS), cardOf(i));
    }
    const int maxPositions = 5000;
    AlgABSolver first(maxPositions);
    AlgABSolver second(maxPositions);
    VCT_MOVESCORE vctFirst;
    VCT_MOVESCORE vctSecond;
    first.Solve(state, vctFirst);
    second.Solve(state, vctSecond);
    assert(first.GetNumPositions() == maxPositions + 1);
    assert(vctFirst.size() == NUM_CARDS_HAND);
    for (size_t i = 0; i < vctFirst.size(); i++) {
        assert(vctFirst[i].card == vctSecond[i].card);
        assert(vctFirst[i].score == vctSecond[i].score);
    }

    // Also without positions there is a score for each card
    AlgABSolver empty(0);
    empty.Solve(state, vctFirst);
    assert(vctFirst.size() == NUM_CARDS_HAND);
}

static void testHiddenHands() {
    // Player 0 has the first 10 cards: all bastoni
    VCT_CARDSPEC vctMyCards;
    for (int i = 0; i < NUM_CARDS_HAND; i++) {
        vctMyCards.push_back(cardOf(i));
    }
    HiddenHands hidden;
    hidden.NewGiocata(0, vctMyCards);
    assert(!hidden.CanHave(1, cardOf(0)));
    assert(hidden.CanHave(1, cardOf(10)));
    assert(!hidden.CanHave(0, cardOf(10)));

    // Player 1 has the napoletana di coppe. Player 3 has three 2, all but the
    // one di coppe: the 2 di bastoni cannot be true, but it changes nothing
    hidden.GoodGameDeclared(1, NAPOLETANA, COPPE);
    hidden.GoodGameDeclared(3, TRE_DUE, COPPE);
    assert(hidden.CanHave(1, cardOf(10)) && !hidden.CanHave(2, cardOf(10)));
    assert(hidden.CanHave(3, cardOf(21)) && !hidden.CanHave(1, cardOf(21)));
    assert(!hidden.CanHave(3, cardOf(11)));

    // The 3 di denari is out: only the 2 of player 3 is stronger than the asso
    hidden.CardPlayed(0, cardOf(0), BASTONI);
    hidden.CardPlayed(1, cardOf(22), BASTONI);
    assert(!hidden.CanHave(1, cardOf(22)));
    assert(!hidden.CanBeat(2, cardOf(20)));
    assert(hidden.CanBeat(3, cardOf(20)));
    assert(!hidden.CanBeat(3, cardOf(21)));
    assert(hidden.CanBeat(2, cardOf(29)));

    // Player 2 has no denari, player 3 no coppe
    hidden.CardPlayed(2, cardOf(39), DENARI);
    hidden.CardPlayed(3, cardOf(38), COPPE);

    bool isDifferent = false;
    VCT_CARDSPEC vctPrevious;
    for (int i = 0; i < 200; i++) {
        VCT_CARDSPEC vctHands[NUM_PLAYERS];
        hidden.Deal(vctHands);
        assert(vctHands[0].empty());
        std::vector<int> vctSeen(NUM_CARDS, 0);
        for (int player = 1; player < NUM_PLAYERS; player++) {
            assert(vctHands[player].size() == NUM_CARDS_HAND - 1);
            for (const CardSpec& card : vctHands[player]) {
                assert(card.GetSuit() != BASTONI);
                assert(player != 2 || card.GetSuit() != DENARI);
                assert(player != 3 || card.GetSuit() != COPPE);
                vctSeen[card.GetCardIndex()]++;
            }
        }
        assert(*std::max_element(vctSeen.begin(), vctSeen.end()) == 1);
        assert(contains(vctHands[1], cardOf(10)));
        assert(contains(vctHands[1], cardOf(11)));
        assert(contains(vctHands[1], cardOf(12)));
        assert(contains(vctHands[3], cardOf(21)));
        assert(contains(vctHands[3], cardOf(31)));
        isDifferent = isDifferent || (i > 0 && vctHands[1] != vctPrevious);
        vctPrevious = vctHands[1];
    }
    assert(isDifferent);
}

void testSearchAlpha() {
    std::cout << "Running SearchAlpha tests..." << std::endl;
    testHand();
    testSolverIsExact();
    testSolverLimit();
    testHiddenHands();
    std::cout << "SearchAlpha tests PASSED" << std::endl;
}
