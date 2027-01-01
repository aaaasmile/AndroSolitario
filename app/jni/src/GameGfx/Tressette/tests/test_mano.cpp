#include <cassert>
#include <iostream>
#include <vector>

#include "../Core/Mano.h"

using namespace tressette;

namespace {
// Minimal owner of Mano: records the notifications
struct ManoOwner {
    std::vector<int> toPlay;
    int numEnd;
    int numActionExecuted;
    LPErrInApp errorToReturn;
};

void manoEnd(void* self) { ((ManoOwner*)self)->numEnd++; }
LPErrInApp manoToPlay(void* self, Uint8 playerIx) {
    ((ManoOwner*)self)->toPlay.push_back(playerIx);
    return ((ManoOwner*)self)->errorToReturn;
}
void manoActionExecuted(void* self, const char*, int) {
    ((ManoOwner*)self)->numActionExecuted++;
}

const VManoCb manoCbTable = {manoEnd, manoToPlay, manoActionExecuted};

bool doNextAction(Mano& mano) {
    bool hasAction = false;
    LPErrInApp error = mano.NextAction(hasAction);
    assert(error == NULL);
    return hasAction;
}

void startMano(Mano& mano, ManoOwner& owner, Uint8 playerIx) {
    ManoCb manoCb = {&manoCbTable, &owner};
    mano.Init(NUM_PLAYERS);
    mano.SetManoCB(manoCb);
    LPErrInApp error = mano.NewMano(playerIx);
    assert(error == NULL);
}
}  // namespace

static void testFourCardsThenEnd() {
    for (Uint8 start = 0; start < NUM_PLAYERS; start++) {
        ManoOwner owner = {};
        Mano mano;
        startMano(mano, owner, start);

        for (int i = 0; i < NUM_PLAYERS; i++) {
            Uint8 playerIx = (start + i) % NUM_PLAYERS;
            assert(mano.GetState() == MNST_WAIT_PLAY_PLAYER_1 + playerIx);
            // The turn is not announced yet
            bool played = mano.Player_PlayACard(playerIx);
            assert(!played);

            bool hasAction = doNextAction(mano);
            assert(hasAction);
            assert(owner.toPlay.back() == playerIx);
            hasAction = doNextAction(mano);
            assert(!hasAction);

            for (Uint8 other = 0; other < NUM_PLAYERS; other++) {
                if (other != playerIx) {
                    played = mano.Player_PlayACard(other);
                    assert(!played);
                }
            }
            played = mano.Player_PlayACard(NOT_VALID_INDEX);
            assert(!played);
            assert(mano.GetState() == MNST_WAIT_PLAY_PLAYER_1 + playerIx);

            played = mano.Player_PlayACard(playerIx);
            assert(played);
            played = mano.Player_PlayACard(playerIx);
            assert(!played);
        }

        assert(mano.GetState() == MNST_MANO_END);
        assert(owner.numEnd == 0);
        bool hasAction = doNextAction(mano);
        assert(hasAction);
        assert(owner.numEnd == 1);
        hasAction = doNextAction(mano);
        assert(!hasAction);
        assert(owner.toPlay.size() == NUM_PLAYERS);
        assert(owner.numActionExecuted == NUM_PLAYERS + 1);

        // The next trick can start
        LPErrInApp error = mano.NewMano(start);
        assert(error == NULL);
    }
}

static void testSay() {
    ManoOwner owner = {};
    Mano mano;
    assert(!mano.IsSayAdmitted(0));
    startMano(mano, owner, 2);
    assert(!mano.IsSayAdmitted(2));
    doNextAction(mano);

    bool said = mano.Player_Say(3);
    assert(!said);
    said = mano.Player_Say(0);
    assert(!said);

    assert(mano.IsSayAdmitted(2));
    said = mano.Player_Say(2);
    assert(said);
    assert(!mano.IsSayAdmitted(2));
    said = mano.Player_Say(2);
    assert(!said);

    // No action in the queue, and the same player must still play
    bool hasAction = doNextAction(mano);
    assert(!hasAction);
    assert(mano.GetState() == MNST_WAIT_PLAY_PLAYER_3);
    bool played = mano.Player_PlayACard(2);
    assert(played);
    said = mano.Player_Say(2);
    assert(!said);

    // The next player has an own signal
    doNextAction(mano);
    said = mano.Player_Say(3);
    assert(said);
}

static void testManoErrors() {
    ManoOwner owner = {};
    Mano mano;
    startMano(mano, owner, 0);
    LPErrInApp error = mano.NewMano(1);
    assert(error != NULL);

    mano.Reset();
    assert(mano.GetState() == MNST_WAIT_NEW_MANO);
    bool hasAction = doNextAction(mano);
    assert(!hasAction);
    error = mano.NewMano(NUM_PLAYERS);
    assert(error != NULL);

    // The error of the player comes out of NextAction
    error = mano.NewMano(1);
    assert(error == NULL);
    owner.errorToReturn = ERR_UTIL::ErrorCreate("player error");
    error = mano.NextAction(hasAction);
    assert(error == owner.errorToReturn);
}

void testMano() {
    std::cout << "Running Mano tests..." << std::endl;
    testFourCardsThenEnd();
    testSay();
    testManoErrors();
    std::cout << "Mano tests PASSED" << std::endl;
}
