#include <algorithm>
#include <cassert>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "../Core/AlgPlayer.h"
#include "../Core/AlgSupport.h"
#include "../Core/GameActionReplayer.h"
#include "../Core/Mazzo.h"
#include "../Core/SignalRules.h"
#include "../Core/TressetteCore.h"

using namespace tressette;

static const int MAX_NUM_ACTIONS = 20000;

// Like a human player: it never plays by itself, the test plays for it. It
// also counts the notifications.
class ManualPlayer : public AlgPlayer {
   public:
    ManualPlayer()
        : isManual(true),
          isAbandoning(false),
          isOnTurn(false),
          playerStartIx(NOT_VALID_INDEX),
          numSaid(0),
          lastSaidIx(NOT_VALID_INDEX),
          lastSay(SP_VOLO),
          numDeclared(0),
          numGiocataEnd(0),
          numMatchEnd(0),
          _p_Core(NULL),
          _playerIx(NOT_VALID_INDEX) {}

    virtual void ALG_SetCoreInterface(I_CORE_Game* pCore) {
        AlgPlayer::ALG_SetCoreInterface(pCore);
        _p_Core = pCore;
    }
    virtual void ALG_SetPlayerIndex(Uint8 playerIx) {
        AlgPlayer::ALG_SetPlayerIndex(playerIx);
        _playerIx = playerIx;
    }
    virtual void ALG_NewGiocata(const VCT_CARDSPEC& vctCards, Uint8 startIx) {
        AlgPlayer::ALG_NewGiocata(vctCards, startIx);
        vctHand = vctCards;
        playerStartIx = startIx;
    }
    virtual void ALG_PlayerHasPlayed(Uint8 playerIx, const CardSpec& card) {
        AlgPlayer::ALG_PlayerHasPlayed(playerIx, card);
        if (playerIx == _playerIx) {
            isOnTurn = false;
            vctHand.erase(std::remove(vctHand.begin(), vctHand.end(), card),
                          vctHand.end());
        }
    }
    virtual void ALG_PLayerDeclareGoodGame(Uint8, eDeclGoodGame, Uint8) {
        numDeclared++;
    }
    virtual void ALG_PlayerHasSaid(Uint8 playerIx, eSayPlayer eSay) {
        numSaid++;
        lastSaidIx = playerIx;
        lastSay = eSay;
    }
    virtual void ALG_GiocataEnd(I_MatchScore*) {
        numGiocataEnd++;
        if (isAbandoning) {
            _p_Core->AbandonGame(_playerIx);
        }
    }
    virtual void ALG_MatchEnd(I_MatchScore*) { numMatchEnd++; }
    virtual LPErrInApp ALG_HaveToPlay() {
        isOnTurn = true;
        return isManual ? NULL : AlgPlayer::ALG_HaveToPlay();
    }

    bool isManual;
    bool isAbandoning;
    bool isOnTurn;
    VCT_CARDSPEC vctHand;
    Uint8 playerStartIx;
    int numSaid;
    Uint8 lastSaidIx;
    eSayPlayer lastSay;
    int numDeclared;
    int numGiocataEnd;
    int numMatchEnd;

   private:
    I_CORE_Game* _p_Core;
    Uint8 _playerIx;
};

// Four manual players at the table
struct TestTable {
    TestTable(int seed, bool isManual, eVariant variant = VR_BREDA) {
        mazzo.Init();
        mazzo.SetRandomSeed(seed);
        const char* names[NUM_PLAYERS] = {"Guido", "Rensu", "Ernesto",
                                          "Silvio"};
        for (Uint8 i = 0; i < NUM_PLAYERS; i++) {
            players[i].isManual = isManual;
            Player player;
            player.Init(&players[i], PT_MACHINE, names[i], i);
            player.SetLevel(DUMMY);
            table.AddPlayer(player);
        }
        core.Init(&table, &mazzo);
        core.SetVariant(variant);
        LPErrInApp error = core.NewMatch();
        assert(error == NULL);
    }

    bool next() {
        bool hasAction = false;
        LPErrInApp error = core.NextAction(hasAction);
        if (error != NULL) {
            throw std::runtime_error(error->ErrorText);
        }
        return hasAction;
    }

    // Runs the core until it waits for a player
    Uint8 waitTurn() {
        for (int i = 0; i < MAX_NUM_ACTIONS; i++) {
            for (Uint8 k = 0; k < NUM_PLAYERS; k++) {
                if (players[k].isOnTurn) {
                    return k;
                }
            }
            bool hasAction = next();
            assert(hasAction);
        }
        throw std::runtime_error("No player is on turn");
    }

    void playAll() {
        for (int i = 0; i < MAX_NUM_ACTIONS; i++) {
            if (!core.IsMatchOnGoing()) {
                return;
            }
            if (!next()) {
                throw std::runtime_error("Match stalled: no action was taken");
            }
        }
        throw std::runtime_error("Match does not end");
    }

    MatchStateWithScore& score() {
        return *core.GetMatchStateWithScoreInstance();
    }

    VCT_CARDSPEC admittedCards(Uint8 playerIx) {
        const VCT_CARDSPEC& hand = players[playerIx].vctHand;
        const VCT_CARDPLAYED& onTrick = score().GetCardsOnTrick();
        VCT_CARDSPEC admitted;
        for (const CardSpec& card : hand) {
            if (!onTrick.empty() &&
                card.GetSuit() == onTrick.front().cardSpec.GetSuit()) {
                admitted.push_back(card);
            }
        }
        return admitted.empty() ? hand : admitted;
    }

    // Keeps asso, 2 and 3 as long as possible
    CardSpec lowCard(Uint8 playerIx) {
        VCT_CARDSPEC admitted = admittedCards(playerIx);
        CardSpec lowest = admitted[0];
        for (const CardSpec& card : admitted) {
            if (card.GetRank() < lowest.GetRank()) {
                lowest = card;
            }
        }
        return lowest;
    }
    void playLowCard(Uint8 playerIx) {
        bool played = core.PlayCard(playerIx, lowCard(playerIx));
        assert(played);
    }

    ManualPlayer players[NUM_PLAYERS];
    PlayersOnTable table;
    Mazzo mazzo;
    TressetteCore core;
};

static void checkFinalScore(MatchStateWithScore& score) {
    assert(score.IsMatchEnd());
    assert(!score.IsGameAbandoned());
    const int winner = score.GetMatchWinner();
    assert(winner == 0 || winner == 1);
    assert(score.GetPointsPlayer(winner) >= score.GetScoreGoal());
    assert(score.GetPointsPlayer(winner) > score.GetPointsPlayer(1 - winner));

    int totals[NUM_TEAMS] = {0, 0};
    assert(score.GetNumGiocateInCurrMatch() > 0);
    for (size_t i = 0; i < score.GetNumGiocateInCurrMatch(); i++) {
        GiocataInfo info;
        bool isFound = score.GetGiocataInfo(i, info);
        assert(isFound);
        const int sum = info.points[0] + info.points[1];
        // In Romana the good games can end the match after the first trick
        const bool isEarlyEnd = score.GetVariant() == VR_ROMANA &&
                                i + 1 == score.GetNumGiocateInCurrMatch() &&
                                sum == 0;
        assert(sum == 11 || isEarlyEnd);
        for (int team = 0; team < NUM_TEAMS; team++) {
            totals[team] += info.points[team] + info.goodGamePoints[team];
        }
    }
    assert(totals[0] == score.GetPointsPlayer(0));
    assert(totals[1] == score.GetPointsPlayer(1));
}

static void testSimpleMatch(eVariant variant) {
    std::cout << "Running simple match test, variant " << variant << "..."
              << std::endl;

    PlayersOnTable table;
    const char* names[NUM_PLAYERS] = {"Guido", "Rensu", "Ernesto", "Silvio"};
    for (Uint8 i = 0; i < NUM_PLAYERS; i++) {
        Player player;
        player.Init(NULL, PT_MACHINE, names[i], i);
        player.SetLevel(DUMMY);
        table.AddPlayer(player);
    }
    Mazzo mazzo;
    mazzo.Init();
    mazzo.SetRandomSeed(1500);

    TressetteCore core;
    // Only Breda is saved: its recording is the one of testReplayMatch
    if (variant == VR_BREDA) {
        core.SetRecordingLocation("matches", "Tressette");
    }
    core.SetVariant(variant);
    core.Init(&table, &mazzo);
    LPErrInApp error = core.NewMatch();
    assert(error == NULL);

    int numActions = 0;
    while (core.IsMatchOnGoing()) {
        bool hasAction = false;
        error = core.NextAction(hasAction);
        if (error != NULL) {
            throw std::runtime_error(error->ErrorText);
        }
        if (!hasAction) {
            throw std::runtime_error("Match stalled: no game action was taken");
        }
        if (++numActions > MAX_NUM_ACTIONS) {
            throw std::runtime_error("Match does not end");
        }
    }

    MatchStateWithScore& score = *core.GetMatchStateWithScoreInstance();
    checkFinalScore(score);
    std::cout << "Simple match PASSED: " << score.GetPointsPlayer(0) << ":"
              << score.GetPointsPlayer(1) << " in "
              << score.GetNumGiocateInCurrMatch() << " giocate, " << numActions
              << " actions" << std::endl;
}

static std::string readFile(const std::string& path) {
    size_t dataSize = 0;
    void* pData = SDL_LoadFile(path.c_str(), &dataSize);
    assert(pData != NULL);
    const std::string text((const char*)pData, dataSize);
    SDL_free(pData);
    return text;
}

// Plays the match with a recorder and returns the path of the recording. The
// directory must be empty
static std::string playRecorded(TressetteCore& core, PlayersOnTable& table,
                                Mazzo& mazzo, const char* directory) {
    core.SetRecordingLocation(directory, "Tressette");
    core.Init(&table, &mazzo);
    LPErrInApp error = core.NewMatch();
    assert(error == NULL);
    for (int i = 0; core.IsMatchOnGoing(); i++) {
        bool hasAction = false;
        error = core.NextAction(hasAction);
        if (error != NULL) {
            throw std::runtime_error(error->ErrorText);
        }
        if (!hasAction || i > MAX_NUM_ACTIONS) {
            throw std::runtime_error("Recorded match does not end");
        }
    }

    int count = 0;
    char** files = SDL_GlobDirectory(directory, "*.json", 0, &count);
    assert(files != NULL && count == 1);
    const std::string path = std::string(directory) + "/" + files[0];
    SDL_free(files);
    return path;
}

static void removeRecording(const std::string& path, const char* directory) {
    bool isRemoved = SDL_RemovePath(path.c_str());
    assert(isRemoved);
    isRemoved = SDL_RemovePath(directory);
    assert(isRemoved);
}

// The replay writes its own recording, that must be equal to the first one:
// same cards, signals, good games, tricks and final score
static void checkReplay(const std::string& path, int points0, int points1,
                        bool isSameFormat = true) {
    GameActionReplayer replayer;
    LPErrInApp error = replayer.LoadFile(path);
    if (error != NULL) {
        throw std::runtime_error(error->ErrorText);
    }
    PlayersOnTable table;
    for (Uint8 i = 0; i < NUM_PLAYERS; i++) {
        Player player;
        error = player.InitFromActionPlayer(replayer, i);
        assert(error == NULL);
        table.AddPlayer(player);
    }
    Mazzo mazzo;
    TressetteCore core;
    core.SetGameActionReplayer(replayer);
    const char* directory = "TressetteReplayTest";
    const std::string replayPath = playRecorded(core, table, mazzo, directory);

    MatchStateWithScore& score = *core.GetMatchStateWithScoreInstance();
    checkFinalScore(score);
    assert(score.GetPointsPlayer(0) == points0);
    assert(score.GetPointsPlayer(1) == points1);
    assert(replayer.IsComplete());

    // Parsed, because git can change the line ends of the file in matches
    const invjson::ParseResult first = invjson::Parse(readFile(path));
    const invjson::ParseResult second = invjson::Parse(readFile(replayPath));
    assert(first.success && second.success);
    if (isSameFormat) {
        assert(invjson::Stringify(first.value) ==
               invjson::Stringify(second.value));
    }
    removeRecording(replayPath, directory);

    // The recording is used only once: a second match has no deck
    error = core.NewMatch();
    assert(error == NULL);
    bool hasAction = false;
    for (int i = 0; i < 5 && error == NULL; i++) {
        error = core.NextAction(hasAction);
    }
    assert(error != NULL);
}

static void testReplayMatch() {
    std::cout << "Running replay match test..." << std::endl;
    checkReplay(TRESSETTE_TEST_MATCH_FIXTURE, 33, 34);

    // The same match without the variant, as in the old recordings
    invjson::ParseResult old =
        invjson::Parse(readFile(TRESSETTE_TEST_MATCH_FIXTURE));
    assert(old.success);
    bool isRemoved = false;
    for (invjson::Value& action : old.value["Actions"].AsArray()) {
        isRemoved = action.AsObject().erase("Variant") > 0 || isRemoved;
    }
    assert(isRemoved);
    const std::string oldText = invjson::Stringify(old.value);
    const char* oldPath = "TressetteOldRecording.json";
    bool isSaved = SDL_SaveFile(oldPath, oldText.data(), oldText.size());
    assert(isSaved);
    checkReplay(oldPath, 33, 34, false);
    isRemoved = SDL_RemovePath(oldPath);
    assert(isRemoved);

    // Other matches, also with a goal that is not the default one. The first
    // of each variant is of the strong players
    for (int i = 0; i < 6 * NUM_VARIANTS; i++) {
        const eVariant variant = static_cast<eVariant>(i / 6);
        const int seed = 1 + i % 6;
        PlayersOnTable table;
        for (Uint8 i = 0; i < NUM_PLAYERS; i++) {
            Player player;
            player.Init(NULL, PT_MACHINE, "Guido", i);
            player.SetLevel(seed == 1 ? STANDARD : DUMMY);
            table.AddPlayer(player);
        }
        Mazzo mazzo;
        mazzo.SetRandomSeed(seed);
        TressetteCore core;
        MatchStateWithScore& score = *core.GetMatchStateWithScoreInstance();
        score.SetScoreGoal(seed % 2 == 0 ? 11 : 51);
        core.SetVariant(variant);
        const char* directory = "TressetteRecordTest";
        const std::string path = playRecorded(core, table, mazzo, directory);
        checkReplay(path, score.GetPointsPlayer(0), score.GetPointsPlayer(1));
        removeRecording(path, directory);
    }
    std::cout << "Replay match PASSED" << std::endl;
}

// Each pair of matches has the same seed, with the strong team on the other
// side
static void testStrongAgainstRandom() {
    const int numMatches = 10;
    int numWon = 0;
    Uint64 maxTime = 0;
    for (int i = 0; i < numMatches; i++) {
        const int strongTeam = i % NUM_TEAMS;
        PlayersOnTable table;
        for (Uint8 k = 0; k < NUM_PLAYERS; k++) {
            Player player;
            player.Init(NULL, PT_MACHINE, "Guido", k);
            player.SetLevel(k % NUM_TEAMS == strongTeam ? STANDARD : DUMMY);
            table.AddPlayer(player);
        }
        Mazzo mazzo;
        mazzo.SetRandomSeed(100 + i / 2);
        TressetteCore core;
        core.Init(&table, &mazzo);
        LPErrInApp error = core.NewMatch();
        assert(error == NULL);
        for (int k = 0; core.IsMatchOnGoing(); k++) {
            bool hasAction = false;
            const Uint64 startTime = SDL_GetTicksNS();
            error = core.NextAction(hasAction);
            maxTime = std::max(maxTime, SDL_GetTicksNS() - startTime);
            if (error != NULL) {
                throw std::runtime_error(error->ErrorText);
            }
            if (!hasAction || k > MAX_NUM_ACTIONS) {
                throw std::runtime_error("Strong match does not end");
            }
        }
        MatchStateWithScore& score = *core.GetMatchStateWithScoreInstance();
        checkFinalScore(score);
        numWon += score.GetMatchWinner() == strongTeam ? 1 : 0;
    }
    std::cout << "Strong players won " << numWon << " of " << numMatches
              << " matches, the longest move took " << maxTime / 1000000
              << " ms" << std::endl;
    assert(numWon >= 8);
}

static void testManyMatches() {
    int numDeclared = 0;
    for (int seed = 1; seed <= 50; seed++) {
        TestTable t(seed, false);
        while (t.core.IsMatchOnGoing()) {
            int giocataEnd = t.players[0].numGiocataEnd;
            int matchEnd = t.players[0].numMatchEnd;
            bool hasAction = t.next();
            assert(hasAction);
            // The two ends never arrive together
            assert((t.players[0].numGiocataEnd - giocataEnd) +
                       (t.players[0].numMatchEnd - matchEnd) <=
                   1);
        }
        checkFinalScore(t.score());
        for (const ManualPlayer& player : t.players) {
            assert(player.numMatchEnd == 1);
            assert(player.numGiocataEnd ==
                   (int)t.score().GetNumGiocateInCurrMatch());
        }
        numDeclared += t.players[0].numDeclared;
        bool hasAction = t.next();
        assert(!hasAction);
    }
    assert(numDeclared > 0);
}

static void testSameSeed() {
    TestTable first(77, false);
    first.playAll();
    TestTable second(77, false);
    second.playAll();
    assert(first.score().GetPointsPlayer(0) ==
           second.score().GetPointsPlayer(0));
    assert(first.score().GetPointsPlayer(1) ==
           second.score().GetPointsPlayer(1));
    assert(first.score().GetNumGiocateInCurrMatch() ==
           second.score().GetNumGiocateInCurrMatch());
}

static void testStartPlayer() {
    TestTable t(5, true);
    Uint8 expectedIx = t.waitTurn();
    for (int giocata = 0; giocata < 3; giocata++) {
        assert(t.waitTurn() == expectedIx);
        for (const ManualPlayer& player : t.players) {
            assert(player.playerStartIx == expectedIx);
            assert(player.vctHand.size() == NUM_CARDS_HAND);
        }
        for (int i = 0; i < NUM_CARDS; i++) {
            t.playLowCard(t.waitTurn());
        }
        if (giocata < 2) {
            t.waitTurn();
        }
        expectedIx = (expectedIx + 1) % NUM_PLAYERS;
    }
}

static void testFollowSuit() {
    TestTable t(11, true);
    int numRefused = 0;
    int numDiscarded = 0;
    for (int i = 0; i < NUM_CARDS; i++) {
        Uint8 ix = t.waitTurn();
        VCT_CARDSPEC hand = t.players[ix].vctHand;
        VCT_CARDSPEC admitted = t.admittedCards(ix);

        // Out of turn, and a card of another player
        Uint8 otherIx = (ix + 1) % NUM_PLAYERS;
        if (!t.players[otherIx].vctHand.empty()) {
            CardSpec otherCard = t.players[otherIx].vctHand[0];
            bool played = t.core.PlayCard(otherIx, otherCard);
            assert(!played);
            played = t.core.PlayCard(ix, otherCard);
            assert(!played);
        }
        for (const CardSpec& card : hand) {
            const bool isAdmitted = std::find(admitted.begin(), admitted.end(),
                                              card) != admitted.end();
            assert(t.core.IsCardAdmitted(ix, card) == isAdmitted);
            if (!isAdmitted) {
                bool played = t.core.PlayCard(ix, card);
                assert(!played);
                numRefused++;
            }
        }
        assert(t.players[ix].vctHand.size() == hand.size());

        const VCT_CARDPLAYED onTrick = t.score().GetCardsOnTrick();
        bool isDiscard =
            !onTrick.empty() &&
            admitted[0].GetSuit() != onTrick.front().cardSpec.GetSuit();
        bool played = t.core.PlayCard(ix, admitted[0]);
        assert(played);
        numDiscarded += isDiscard ? 1 : 0;
        assert(t.players[ix].vctHand.size() == hand.size() - 1);
    }
    assert(numRefused > 0);
    assert(numDiscarded > 0);
}

static void testGoodGames() {
    int numDeclared = 0;
    int numLate = 0;
    for (int seed = 1; seed <= 60; seed++) {
        TestTable t(seed, true);
        VCT_GOODGAMEDETAIL notDeclared[NUM_PLAYERS];

        for (int i = 0; i < NUM_PLAYERS; i++) {
            Uint8 ix = t.waitTurn();
            Uint8 nextIx = (ix + 1) % NUM_PLAYERS;
            VCT_GOODGAMEDETAIL goodGames;
            AlgSupport::GetAvailbDeclGoodGames(t.players[nextIx].vctHand,
                                               goodGames);
            for (const GoodGameDetail& gg : goodGames) {
                bool declared =
                    t.core.DeclareGoodGame(nextIx, gg.goodGame, gg.suitIx);
                assert(!declared);
            }

            AlgSupport::GetAvailbDeclGoodGames(t.players[ix].vctHand,
                                               goodGames);
            // Everything that is not in the hand is refused
            for (int kind = TRE_TRE; kind <= NAPOLETANA; kind++) {
                for (Uint8 suitIx : {0, 1, 2, 3, (int)NOT_VALID_INDEX}) {
                    GoodGameDetail gg = {(eDeclGoodGame)kind, suitIx};
                    if (std::find(goodGames.begin(), goodGames.end(), gg) ==
                        goodGames.end()) {
                        bool declared =
                            t.core.DeclareGoodGame(ix, gg.goodGame, suitIx);
                        assert(!declared);
                    }
                }
            }

            if (seed % 2 == 0) {
                notDeclared[ix] = goodGames;
            } else {
                for (const GoodGameDetail& gg : goodGames) {
                    int before = t.score().GetPointsPlayer(ix);
                    bool declared =
                        t.core.DeclareGoodGame(ix, gg.goodGame, gg.suitIx);
                    assert(declared);
                    numDeclared++;
                    // The score changes only at the end of the giocata
                    assert(t.score().GetPointsPlayer(ix) == before);
                    declared =
                        t.core.DeclareGoodGame(ix, gg.goodGame, gg.suitIx);
                    assert(!declared);
                    assert(t.score().GetPointsPlayer(ix) == before);
                }
            }
            t.playLowCard(ix);
        }

        // Second trick: too late, also if the cards are still in the hand
        for (int i = 0; i < NUM_PLAYERS; i++) {
            Uint8 ix = t.waitTurn();
            VCT_GOODGAMEDETAIL goodGames;
            AlgSupport::GetAvailbDeclGoodGames(t.players[ix].vctHand,
                                               goodGames);
            for (const GoodGameDetail& gg : notDeclared[ix]) {
                if (std::find(goodGames.begin(), goodGames.end(), gg) !=
                    goodGames.end()) {
                    bool declared =
                        t.core.DeclareGoodGame(ix, gg.goodGame, gg.suitIx);
                    assert(!declared);
                    numLate++;
                }
            }
            t.playLowCard(ix);
        }
    }
    assert(numDeclared > 0);
    assert(numLate > 0);

    for (int seed = 1; seed <= 20; seed++) {
        TestTable t(seed, false);
        t.core.SetGoodGamesEnabled(false);
        t.playAll();
        assert(t.players[0].numDeclared == 0);
        checkFinalScore(t.score());
    }
}

static void testSignals() {
    TestTable t(21, true);
    VCT_COMMANDS commands;
    int numSaid = 0;
    int numRefused = 0;
    for (int trick = 0; trick < NUM_HANDS; trick++) {
        for (int i = 0; i < NUM_PLAYERS; i++) {
            Uint8 ix = t.waitTurn();
            Uint8 otherIx = (ix + 2) % NUM_PLAYERS;
            t.core.GetAdmittedCommands(commands, otherIx,
                                       t.players[otherIx].vctHand.empty()
                                           ? CardSpec()
                                           : t.players[otherIx].vctHand[0]);
            assert(commands.empty());
            bool said = t.core.Say(otherIx, SP_VOLO, CardSpec());
            assert(!said);

            const CardSpec card = t.lowCard(ix);
            t.core.GetAdmittedCommands(commands, ix, card);
            if (trick == NUM_HANDS - 1) {
                assert(commands.empty());
                said = t.core.Say(ix, SP_VOLO, card);
                assert(!said);
            } else {
                assert(commands.size() == 8);
                int points[] = {t.score().GetPointsPlayer(0),
                                t.score().GetPointsPlayer(1)};
                eSayPlayer eSay = commands[numSaid % commands.size()];
                said = t.core.Say(ix, eSay, card);
                assert(said);
                numSaid++;
                for (const ManualPlayer& player : t.players) {
                    assert(player.numSaid == numSaid);
                    assert(player.lastSaidIx == ix);
                    assert(player.lastSay == eSay);
                }
                // Turn and score do not change, no action is queued
                assert(t.core.GetPlayerInPlaying()->GetIndex() == ix);
                assert(points[0] == t.score().GetPointsPlayer(0));
                assert(points[1] == t.score().GetPointsPlayer(1));
                bool hasAction = t.next();
                assert(!hasAction);

                t.core.GetAdmittedCommands(commands, ix, card);
                assert(commands.empty());
                said = t.core.Say(ix, SP_VOLO, card);
                assert(!said);
                // Only the card of the signal
                for (const CardSpec& other : t.admittedCards(ix)) {
                    if (other != card) {
                        bool played = t.core.PlayCard(ix, other);
                        assert(!played);
                        numRefused++;
                    }
                }
            }
            t.playLowCard(ix);
            said = t.core.Say(ix, SP_VOLO, card);
            assert(!said);
        }
    }
    assert(t.players[0].numSaid == numSaid);
    assert(numRefused > 0);
}

// A card that is not admitted has no signals, also in Breda
static void testSignalsOfWrongCard() {
    TestTable t(11, true);
    int numWrong = 0;
    for (int i = 0; i < NUM_CARDS; i++) {
        const Uint8 ix = t.waitTurn();
        for (const CardSpec& card : t.players[ix].vctHand) {
            if (!t.core.IsCardAdmitted(ix, card)) {
                VCT_COMMANDS commands;
                t.core.GetAdmittedCommands(commands, ix, card);
                assert(commands.empty());
                bool said = t.core.Say(ix, SP_VOLO, card);
                assert(!said);
                numWrong++;
            }
        }
        t.playLowCard(ix);
    }
    assert(numWrong > 0);
}

// Every signal that is not in the list is refused
static void testSignalsOfVariants() {
    for (int i = 0; i < 20 * NUM_VARIANTS; i++) {
        const eVariant variant = static_cast<eVariant>(i % NUM_VARIANTS);
        TestTable t(1 + i, true, variant);
        int numRefused = 0;
        int numSaid = 0;
        for (int k = 0; k < NUM_CARDS - NUM_PLAYERS; k++) {
            const Uint8 ix = t.waitTurn();
            const CardSpec card = t.lowCard(ix);
            VCT_COMMANDS commands;
            t.core.GetAdmittedCommands(commands, ix, card);
            if (variant == VR_BREDA) {
                assert(commands.size() == 8);
            } else if (variant != VR_NEUTRA &&
                       !t.score().GetCardsOnTrick().empty()) {
                assert(commands.empty());
            }
            for (int say = SP_VOLO; say <= SP_PIOMBO_TREPALI; say++) {
                const eSayPlayer eSay = static_cast<eSayPlayer>(say);
                if (std::find(commands.begin(), commands.end(), eSay) ==
                    commands.end()) {
                    bool said = t.core.Say(ix, eSay, card);
                    assert(!said);
                    numRefused++;
                }
            }
            if (!commands.empty()) {
                bool said = t.core.Say(ix, commands.back(), card);
                assert(said);
                numSaid++;
            }
            t.playLowCard(ix);
        }
        assert(numRefused > 0 && numSaid > 0);
        assert(t.players[0].numSaid == numSaid);
    }
}

// In Romana a player says a signal only once in the same suit of a giocata.
// In the next giocata it is admitted again
static void testRepeatedSignal() {
    int numRepeated = 0;
    int numAgain = 0;
    for (int seed = 1; seed <= 40; seed++) {
        TestTable t(seed, true, VR_ROMANA);
        t.score().SetScoreGoal(1000);
        std::vector<std::pair<eSayPlayer, Uint8>> vctSaid[NUM_PLAYERS];
        // Said again in the second giocata
        int numSaidAgain = 0;
        for (int giocata = 0; giocata < 2; giocata++) {
            std::vector<std::pair<eSayPlayer, Uint8>> vctNow[NUM_PLAYERS];
            for (int k = 0; k < NUM_CARDS; k++) {
                const Uint8 ix = t.waitTurn();
                const CardSpec card = t.lowCard(ix);
                const bool isFirst = t.score().GetCardsOnTrick().empty();
                VCT_COMMANDS expected;
                SignalRules::GetSignals(
                    VR_ROMANA, t.players[ix].vctHand, card,
                    isFirst ? NULL
                            : &t.score().GetCardsOnTrick().front().cardSpec,
                    expected);
                VCT_COMMANDS commands;
                t.core.GetAdmittedCommands(commands, ix, card);
                if (t.score().GetManoRound() == NUM_HANDS - 1) {
                    assert(commands.empty());
                    expected.clear();
                }
                for (eSayPlayer eSay : expected) {
                    const std::pair<eSayPlayer, Uint8> said(
                        eSay, SignalRules::GetSuitIxOfSignal(eSay, card));
                    const bool isRepeated =
                        std::find(vctNow[ix].begin(), vctNow[ix].end(), said) !=
                        vctNow[ix].end();
                    const bool isAdmitted =
                        std::find(commands.begin(), commands.end(), eSay) !=
                        commands.end();
                    assert(isAdmitted == !isRepeated);
                    if (isRepeated) {
                        bool isSaid = t.core.Say(ix, eSay, card);
                        assert(!isSaid);
                        numRepeated++;
                    }
                }
                if (!commands.empty()) {
                    const eSayPlayer eSay = commands.front();
                    bool isSaid = t.core.Say(ix, eSay, card);
                    assert(isSaid);
                    const std::pair<eSayPlayer, Uint8> said(
                        eSay, SignalRules::GetSuitIxOfSignal(eSay, card));
                    vctNow[ix].push_back(said);
                    numSaidAgain +=
                        std::find(vctSaid[ix].begin(), vctSaid[ix].end(),
                                  said) != vctSaid[ix].end()
                            ? 1
                            : 0;
                }
                t.playLowCard(ix);
            }
            for (int i = 0; i < NUM_PLAYERS; i++) {
                vctSaid[i] = vctNow[i];
            }
        }
        numAgain += numSaidAgain;
    }
    assert(numRepeated > 0);
    assert(numAgain > 0);
}

// Seeds of whole matches: some of them end with the good games
static void testEarlyEndOfMatch() {
    int numEarly = 0;
    for (int seed = 1; seed <= 200; seed++) {
        TestTable t(seed, false, VR_ROMANA);
        t.score().SetScoreGoal(11);
        int numCalls = 0;
        while (t.core.IsMatchOnGoing()) {
            const int giocataEnd = t.players[0].numGiocataEnd;
            const int matchEnd = t.players[0].numMatchEnd;
            bool hasAction = t.next();
            assert(hasAction);
            assert((t.players[0].numGiocataEnd - giocataEnd) +
                       (t.players[0].numMatchEnd - matchEnd) <=
                   1);
            numCalls++;
            assert(numCalls < MAX_NUM_ACTIONS);
        }
        checkFinalScore(t.score());
        assert(t.players[0].numMatchEnd == 1);
        if (!t.players[0].vctHand.empty()) {
            assert(t.score().GetManoRound() == 1);
            assert(t.players[0].vctHand.size() == NUM_CARDS_HAND - 1);
            assert(t.score().GetMatchWinner() == t.score().GetGiocataWinner());
            numEarly++;
        }
    }
    assert(numEarly > 0);
}

static void testAbandonGame() {
    for (Uint8 ix = 0; ix < NUM_PLAYERS; ix++) {
        TestTable t(31, true);
        Uint8 turnIx = t.waitTurn();
        CardSpec card = t.players[turnIx].vctHand[0];
        t.core.AbandonGame(ix);
        // The second call does nothing
        t.core.AbandonGame((ix + 1) % NUM_PLAYERS);

        assert(!t.core.IsMatchOnGoing());
        assert(t.score().IsGameAbandoned());
        assert(t.score().GetMatchWinner() == (ix + 1) % NUM_TEAMS);
        for (const ManualPlayer& player : t.players) {
            assert(player.numMatchEnd == 1);
        }
        bool played = t.core.PlayCard(turnIx, card);
        assert(!played);
        bool hasAction = t.next();
        assert(!hasAction);

        LPErrInApp error = t.core.NewMatch();
        assert(error == NULL);
        assert(t.core.IsMatchOnGoing());
        assert(!t.score().IsGameAbandoned());
        error = t.core.NewMatch();
        assert(error != NULL);
    }

    // Inside a notification: no other giocata starts
    TestTable t(31, false);
    t.players[2].isAbandoning = true;
    t.playAll();
    assert(t.score().IsGameAbandoned());
    assert(t.score().GetMatchWinner() == 1);
    bool hasAction = t.next();
    assert(!hasAction);
    assert(t.players[0].numGiocataEnd == 1);
    assert(t.players[0].numMatchEnd == 1);
}

static void testNewMatchErrors() {
    TressetteCore core;
    LPErrInApp error = core.NewMatch();
    assert(error != NULL);

    PlayersOnTable table;
    for (Uint8 i = 0; i < 2; i++) {
        Player player;
        player.Init(NULL, PT_MACHINE, "Guido", i);
        table.AddPlayer(player);
    }
    Mazzo mazzo;
    core.Init(&table, &mazzo);
    error = core.NewMatch();
    assert(error != NULL);
    assert(!core.IsMatchOnGoing());
}

void testMatch() {
    std::cout << "Running Match tests..." << std::endl;
    for (int variant = 0; variant < NUM_VARIANTS; variant++) {
        testSimpleMatch(static_cast<eVariant>(variant));
    }
    testReplayMatch();
    testStrongAgainstRandom();
    testManyMatches();
    testSameSeed();
    testStartPlayer();
    testFollowSuit();
    testGoodGames();
    testSignals();
    testSignalsOfWrongCard();
    testSignalsOfVariants();
    testRepeatedSignal();
    testEarlyEndOfMatch();
    testAbandonGame();
    testNewMatchErrors();
    std::cout << "Match tests PASSED" << std::endl;
}
