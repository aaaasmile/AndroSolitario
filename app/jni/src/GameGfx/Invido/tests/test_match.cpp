#include <iostream>
#include <stdexcept>
#include <cassert>

#include "../Core/InvidoCore.h"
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
    assert(player1.GetName() == "Guido");
    assert(player1.GetIndex() == 0);
    assert(player2.GetName() == "Rensu");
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

// Replays matches/Invido-match-issue_score.json_ref. The recording stops right
// after the fifth giocata has been dealt, so the replay ends with an error when
// the engine asks a player for an action that is not recorded. At that point
// the score must be 12 (Virginio) to 15 (Regina Invidu):
//  - giocata 1: Virginio wins after 2 mani (won + pata), score 3
//  - giocata 2: Regina wins at 12; giocata 3: Virginio "vado via" at 3
//  - giocata 4: a monte; giocata 5: Virginio wins after 2 mani, score 9
// The original game showed 0 to 15 because points of a giocata decided
// before the third mano were never assigned.
void testReplayMatchScore() {
    std::cout << "Running Match replay score tests..." << std::endl;

    invido::PlayersOnTable playersOnTable;
    invido::Player player1;
    invido::Player player2;
    invido::InvidoCore invidoCore;
    invido::Mazzo mazzo;
    invido::GameActionReplayer replayer;

    mazzo.Init();

    const std::string path = INVIDO_TEST_SCORE_FIXTURE;
    LPErrInApp error = replayer.LoadFile(path);
    if (error != NULL) {
        throw std::runtime_error(error->ErrorText);
    }
    assert(replayer.GetPlayerCount() == 2);

    player1.InitFromActionPlayer(replayer, 0);
    player2.InitFromActionPlayer(replayer, 1);
    assert(player1.GetName() == "Virginio");
    assert(player2.GetName() == "Regina Invidu");

    playersOnTable.AddPlayer(player1);
    playersOnTable.AddPlayer(player2);
    invidoCore.SetGameActionReplayer(replayer);

    std::string jsonDir = "matches";
    invidoCore.SetRecordingLocation(jsonDir, "InvidoR");
    invidoCore.Init(&playersOnTable, &mazzo);
    invidoCore.NewMatch();
    while (invidoCore.IsMatchOnGoing()) {
        bool hasAction = false;
        error = invidoCore.NextAction(hasAction);
        if (error != NULL) {
            if (!replayer.IsComplete()) {
                // a real replay mismatch, not the end of the recording
                throw std::runtime_error(error->ErrorText);
            }
            break;
        }
        if (!hasAction) {
            throw std::runtime_error("Match stalled: no game action was taken");
        }
    }
    assert(replayer.IsComplete());

    invido::MatchStateWithScore* pScore =
        invidoCore.GetMatchStateWithScoreInstance();
    const int pointsPlayer0 = pScore->GetPointsPlayer(0);
    const int pointsPlayer1 = pScore->GetPointsPlayer(1);
    std::cout << "Replay score: " << pointsPlayer0 << " to " << pointsPlayer1
              << std::endl;
    assert(pointsPlayer0 == 12);
    assert(pointsPlayer1 == 15);

    std::cout << "Match replay score tests PASSED" << std::endl;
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

void testMatch() {
    testMatchStateWithScoreDefaults();
    testReplayMatch();
    testReplayMatchScore();
    testSimpleMatch();
    testSayPlayerToString();
}