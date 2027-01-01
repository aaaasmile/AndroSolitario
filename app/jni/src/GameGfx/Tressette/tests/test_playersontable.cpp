#include <cassert>
#include <iostream>

#include "../Core/AlgPlayer.h"
#include "../Core/PlayersOnTable.h"

using namespace tressette;

static void addFourPlayers(PlayersOnTable& playersOnTable) {
    const char* names[NUM_PLAYERS] = {"Guido", "Spatasa", "Ernesto", "Silvio"};
    for (Uint8 i = 0; i < NUM_PLAYERS; i++) {
        Player player;
        player.Init(NULL, i == PLAYER_ME ? PT_LOCAL : PT_MACHINE, names[i], i);
        playersOnTable.AddPlayer(player);
    }
}

static void testPlayerAlgorithm() {
    AlgPlayer alg;
    Player player;
    assert(player.GetIndex() == NOT_VALID_INDEX);
    assert(player.GetAlg() == NULL);

    player.Init(&alg, PT_LOCAL, "Guido", 0);
    assert(player.GetAlg() == &alg);

    player.Init(NULL, PT_MACHINE, "Spatasa", 1);
    assert(player.GetAlg() != NULL && player.GetAlg() != &alg);
    assert(player.GetName() == "Spatasa");
    assert(player.GetType() == PT_MACHINE);

    // The algorithm must survive the cleanup of the original
    Player copy = player;
    player.CleanUp();
    assert(player.GetAlg() == NULL);
    // Without a core there is nothing to play
    assert(copy.GetAlg()->ALG_HaveToPlay() != NULL);
}

static void testOrderFromEachStart() {
    PlayersOnTable playersOnTable;
    addFourPlayers(playersOnTable);
    assert(playersOnTable.GetNumOfPlayers() == NUM_PLAYERS);

    for (int start = 0; start < NUM_PLAYERS; start++) {
        playersOnTable.SetCurrentAndFirstOnTrick(static_cast<Uint8>(start));

        int indices[NUM_PLAYERS];
        playersOnTable.CalcCircleIndex(indices, NUM_PLAYERS);
        for (int i = 0; i < NUM_PLAYERS; i++) {
            int expected = (start + i) % NUM_PLAYERS;
            assert(indices[i] == expected);
            assert(playersOnTable.CalcDistance(start, expected) == i);
            assert(playersOnTable.GetPlayerToPlay()->GetIndex() == expected);
            assert(playersOnTable.SwitchToNextPlayer()->GetIndex() == expected);
            assert(playersOnTable.PeekNextPlayerToIx(expected)->GetIndex() ==
                   (expected + 1) % NUM_PLAYERS);
        }
        assert(playersOnTable.GetPlayerToPlay()->GetIndex() == start);
    }
}

static void testFirstPlayers() {
    PlayersOnTable playersOnTable;
    addFourPlayers(playersOnTable);

    playersOnTable.SetFirstOnMatch(1);
    assert(playersOnTable.GetFirstOnMatch() == 1);
    assert(playersOnTable.GetFirstOnGiocata() == 1);
    assert(playersOnTable.GetFirstOnTrick() == 1);

    playersOnTable.SetFirstOnGiocata(2);
    assert(playersOnTable.GetFirstOnMatch() == 1);
    assert(playersOnTable.GetFirstOnGiocata() == 2);
    assert(playersOnTable.GetFirstOnTrick() == 2);

    playersOnTable.SetCurrentAndFirstOnTrick(3);
    assert(playersOnTable.GetFirstOnMatch() == 1);
    assert(playersOnTable.GetFirstOnGiocata() == 2);
    assert(playersOnTable.GetFirstOnTrick() == 3);
    assert(playersOnTable.GetPlayerToPlay()->GetIndex() == 3);
}

void testPlayersOnTable() {
    std::cout << "Running PlayersOnTable tests..." << std::endl;
    testPlayerAlgorithm();
    testOrderFromEachStart();
    testFirstPlayers();
    std::cout << "PlayersOnTable tests PASSED" << std::endl;
}
