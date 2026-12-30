#include <iostream>
#include <stdexcept>
#include <cassert>

#include "../Core/InvidoCore.h"
#include "../Core/Mano.h"
#include "../Core/Mazzo.h"
#include "../Core/Player.h"
#include "../Core/PlayersOnTable.h"
#include "../Core/GameActionReplayer.h"
#include "../Core/MatchStateWithScore.h"

void testSayPlayerToString() {
    struct SayPlayerName {
        invido::eSayPlayer value;
        const char* name;
    };
    const SayPlayerName sayPlayerNames[] = {
        {invido::SP_AMONTE, "SP_AMONTE"},
        {invido::SP_INVIDO, "SP_INVIDO"},
        {invido::SP_TRASMAS, "SP_TRASMAS"},
        {invido::SP_TRASMASNOEF, "SP_TRASMASNOEF"},
        {invido::SP_FUERAJEUQ, "SP_FUERAJEUQ"},
        {invido::SP_PARTIDA, "SP_PARTIDA"},
        {invido::SP_VABENE, "SP_VABENE"},
        {invido::SP_VADOVIA, "SP_VADOVIA"},
        {invido::SP_CHIAMADIPIU, "SP_CHIAMADIPIU"},
        {invido::SP_NO, "SP_NO"},
        {invido::SP_VADODENTRO, "SP_VADODENTRO"},
        {invido::SP_GIOCA, "SP_GIOCA"},
        {invido::SP_CHIAMA_BORTOLO, "SP_CHIAMA_BORTOLO"},
        {invido::SP_NOTHING, "SP_NOTHING"},
    };

    for (const SayPlayerName& sayPlayerName : sayPlayerNames) {
        assert(invido::GeteSayPlayerToString(sayPlayerName.value) ==
               std::string(sayPlayerName.name));
    }
}

void testSimpleMatch() {
    std::cout << "Running Match tests..." << std::endl;

    invido::PlayersOnTable playersOnTable;
    invido::Player player1;
    invido::Player player2;
    invido::InvidoCore invidoCore;
    invido::Mazzo mazzo;

    mazzo.Init();
    mazzo.SetRandomSeed(1500);

    player1.Init(NULL, invido::PT_MACHINE, "Guido", 0);
    player2.Init(NULL, invido::PT_MACHINE, "Rensu", 1);
    playersOnTable.AddPlayer(player1);
    playersOnTable.AddPlayer(player2);

    std::string jsonDir = "matches";
    invidoCore.SetRecordingLocation(jsonDir, "Invido");

    invidoCore.Init(&playersOnTable, &mazzo);
    invidoCore.NewMatch();
    while (invidoCore.IsMatchOnGoing()) {
        bool hasAction = false;
        LPErrInApp error = invidoCore.NextAction(hasAction);
        if (error != NULL) {
            throw std::runtime_error(error->ErrorText);
        }
        if (!hasAction) {
            throw std::runtime_error("Match stalled: no game action was taken");
        }
    }

    std::cout << "Match tests PASSED" << std::endl;
}


void testReplayMatch() {
    std::cout << "Running Match replay tests..." << std::endl;

    invido::PlayersOnTable playersOnTable;
    invido::Player player1;
    invido::Player player2;
    invido::InvidoCore invidoCore;
    invido::Mazzo mazzo;
    invido::GameActionReplayer replayer;

    mazzo.Init();

    const std::string path = INVIDO_TEST_MATCH_FIXTURE;

    LPErrInApp error = replayer.LoadFile(path);
    if (error != NULL) {
        throw std::runtime_error(error->ErrorText);
    }
    assert(replayer.GetPlayerCount() == 2);

    player1.InitFromActionPlayer(replayer, 0);
    player2.InitFromActionPlayer(replayer, 1);
    assert(player1.GetName() == "Virginio");
    assert(player1.GetIndex() == 0);
    assert(player2.GetName() == "Regina Invidu");
    assert(player2.GetIndex() == 1);

    playersOnTable.AddPlayer(player1);
    playersOnTable.AddPlayer(player2);
    invidoCore.SetGameActionReplayer(replayer);

    std::string jsonDir = "matches";
    invidoCore.SetRecordingLocation(jsonDir, "InvidoR");
    invidoCore.Init(&playersOnTable, &mazzo);
    invidoCore.NewMatch();
    while (invidoCore.IsMatchOnGoing()) {
        bool hasAction = false;
        LPErrInApp error = invidoCore.NextAction(hasAction);
        if (error != NULL) {
            throw std::runtime_error(error->ErrorText);
        }
        if (!hasAction) {
            throw std::runtime_error("Match stalled: no game action was taken");
        }
    }

    std::cout << "Match replay tests PASSED" << std::endl;
}

void testMatchStateWithScoreDefaults() {
    invido::MatchStateWithScore matchState;
    Uint8 playerIndex;
    bool isPlayed;
    bool isPata;

    matchState.GetManoInfo(0, &playerIndex, &isPlayed, &isPata);
    assert(playerIndex == invido::NOT_VALID_INDEX);
    assert(!isPlayed);
    assert(!isPata);

    matchState.GiocataStart();
    matchState.GiocataPatada();
    matchState.GetManoInfo(0, &playerIndex, &isPlayed, &isPata);
    assert(playerIndex == invido::NOT_VALID_INDEX);
    assert(!isPlayed);
    assert(!isPata);
}

namespace {
// Minimal owner of Mano: records the notifications.
struct ManoOwner {
    int numToPlay;
    int numToRespond;
    int lastToPlay;
    invido::eGiocataScoreState lastScore;
};

void manoEnd(void*) {}
LPErrInApp manoToPlay(void* self, Uint8 playerIx) {
    ((ManoOwner*)self)->numToPlay++;
    ((ManoOwner*)self)->lastToPlay = playerIx;
    return NULL;
}
LPErrInApp manoToRespond(void* self, Uint8 playerIx) {
    ((ManoOwner*)self)->numToRespond++;
    return NULL;
}
void manoPlayerIgnored(void*, Uint8) {}
void manoChangeScore(void* self, invido::eGiocataScoreState newScore) {
    ((ManoOwner*)self)->lastScore = newScore;
}
void manoAMonte(void*) {}
void manoActionExecuted(void*, const char*, int) {}

const invido::VManoCb manoCbTable = {
    manoEnd,         manoToPlay,        manoToRespond, manoPlayerIgnored,
    manoChangeScore, manoPlayerIgnored, manoAMonte,    manoActionExecuted};

void drainMano(invido::Mano& mano) {
    bool hasAction = true;
    while (hasAction) {
        LPErrInApp error = mano.NextAction(hasAction);
        assert(error == NULL);
    }
}
}  // namespace

// A card played instead of the response accepts the pending score call, but
// only when the player is on turn.
void testPlayCardOnPendingScoreCall(bool respondNotified) {
    ManoOwner owner = {0, 0, -1, invido::SC_PATTA};
    invido::ManoCb manoCb = {&manoCbTable, &owner};
    invido::MatchStateWithScore score;
    score.GiocataStart();

    invido::Mano mano;
    mano.Init(2);
    mano.SetManoCB(manoCb);
    mano.SetScore(&score);
    mano.GiocataStart();
    LPErrInApp error = mano.NewMano(0);
    assert(error == NULL);
    drainMano(mano);

    // player 0 is on turn and calls: player 1 can't play a card
    mano.Player_Say(0, invido::SP_INVIDO);
    drainMano(mano);
    bool callAccepted = false;
    bool played = mano.Player_PlayACard(1, false, &callAccepted);
    assert(!played);
    assert(!callAccepted);
    assert(mano.GetState() == invido::MNST_WAIT_RESP_PLAYER_2);
    assert(score.GetCurrScore() == invido::SC_CANELA);

    // player 1 raises, player 0 accepts by playing a card
    mano.Player_Say(1, invido::SP_TRASMAS);
    if (respondNotified) {
        drainMano(mano);
    }
    owner.numToPlay = 0;
    owner.numToRespond = 0;
    played = mano.Player_PlayACard(0, false, &callAccepted);
    assert(played);
    assert(callAccepted);
    assert(mano.GetState() == invido::MNST_WAIT_PLAY_PLAYER_2);
    assert(score.GetCurrScore() == invido::SC_TRASMAS);
    drainMano(mano);
    assert(owner.lastScore == invido::SC_TRASMAS);
    assert(owner.numToRespond == 0);
    assert(owner.numToPlay == 1);
    assert(owner.lastToPlay == 1);
}

void testMatch() {
    testPlayCardOnPendingScoreCall(true);
    testPlayCardOnPendingScoreCall(false);
    testMatchStateWithScoreDefaults();
    testReplayMatch();
    testSimpleMatch();
    testSayPlayerToString();
}