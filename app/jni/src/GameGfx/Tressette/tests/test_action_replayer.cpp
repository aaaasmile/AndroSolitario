#include <SDL3/SDL.h>

#include <cassert>
#include <iostream>
#include <string>
#include <vector>

#include "../../../Lib/Json/Json.h"
#include "../Core/AlgPlayerAuto.h"
#include "../Core/GameActionReplayer.h"
#include "../Core/Player.h"

using namespace tressette;

typedef GameActionReplayer::PlayerAction PlayerAction;

namespace {

struct CoreCommand {
    std::string name;
    int playerIx;
    int value;
    int suitIx;
    bool operator==(const CoreCommand& r) const {
        return name == r.name && playerIx == r.playerIx && value == r.value &&
               suitIx == r.suitIx;
    }
};

class FakeCore : public I_CORE_Game {
   public:
    explicit FakeCore(bool isAccepting) : _isAccepting(isAccepting) {}

    virtual bool PlayCard(Uint8 playerIx, const CardSpec& card) {
        vctCommands.push_back({"PlayCard", playerIx, card.GetCardIndex(), -1});
        return _isAccepting;
    }
    virtual bool DeclareGoodGame(Uint8 playerIx, eDeclGoodGame goodGame,
                                 Uint8 suitIx) {
        vctCommands.push_back({"GoodGame", playerIx, goodGame, suitIx});
        return _isAccepting;
    }
    // The card of the signal is in the place of the suit
    virtual bool Say(Uint8 playerIx, eSayPlayer eSay, const CardSpec& card) {
        vctCommands.push_back({"Say", playerIx, eSay, card.GetCardIndex()});
        return _isAccepting;
    }
    virtual void GetAdmittedCommands(VCT_COMMANDS&, Uint8, const CardSpec&) {}
    virtual void AbandonGame(Uint8) {}

    std::vector<CoreCommand> vctCommands;

   private:
    bool _isAccepting;
};

invjson::Value makeAction(const char* source, const char* action, int player,
                          const char* valueKey = NULL, int value = 0) {
    invjson::Value entry = invjson::Value::MakeObject();
    entry["Source"] = invjson::Value(source);
    entry["Action"] = invjson::Value(action);
    entry["Player"] = invjson::Value(player);
    if (valueKey != NULL) {
        entry[valueKey] = invjson::Value(value);
    }
    return entry;
}

invjson::Value makeDeck(int numCards) {
    invjson::Value entry = makeAction("Engine", "ShuffledDeck", 0);
    invjson::Value deck = invjson::Value::MakeArray();
    for (int i = 0; i < numCards; i++) {
        deck.PushBack(invjson::Value(numCards - 1 - i));
    }
    entry["Mazzo"] = deck;
    return entry;
}

invjson::Value makeGoodGame(int player, int goodGame, int suit) {
    invjson::Value entry =
        makeAction("Player", "DeclareGoodGame", player, "GoodGame", goodGame);
    entry["Suit"] = invjson::Value(suit);
    return entry;
}

invjson::Value makeRecording(const std::vector<invjson::Value>& playerActions) {
    invjson::Value recording = invjson::Value::MakeObject();
    recording["FormatVersion"] = invjson::Value(1);
    invjson::Value players = invjson::Value::MakeArray();
    const char* names[NUM_PLAYERS] = {"Guido \"Ace\"", "Rensu", "Ernesto",
                                      "Silvio"};
    for (int i = 0; i < NUM_PLAYERS; i++) {
        invjson::Value player = invjson::Value::MakeObject();
        player["Name"] = invjson::Value(names[i]);
        player["Ix"] = invjson::Value(i);
        players.PushBack(player);
    }
    recording["Players"] = players;

    invjson::Value actions = invjson::Value::MakeArray();
    actions.PushBack(makeAction("Engine", "MatchStarted", 2, "ScoreGoal", 21));
    actions.PushBack(makeAction("Giocata", "Started", 2));
    actions.PushBack(makeDeck(NUM_CARDS));
    for (const invjson::Value& action : playerActions) {
        actions.PushBack(action);
    }
    recording["Actions"] = actions;
    return recording;
}

LPErrInApp loadText(GameActionReplayer& replayer, const std::string& text) {
    const char* path = "GameActionReplayerTest.json";
    bool isSaved = SDL_SaveFile(path, text.data(), text.size());
    assert(isSaved);
    LPErrInApp error = replayer.LoadFile(path);
    bool isRemoved = SDL_RemovePath(path);
    assert(isRemoved);
    return error;
}

LPErrInApp load(GameActionReplayer& replayer, const invjson::Value& recording) {
    return loadText(replayer, invjson::Stringify(recording));
}

void checkRefused(const invjson::Value& recording) {
    GameActionReplayer replayer;
    LPErrInApp error = load(replayer, recording);
    assert(error != NULL);
    assert(replayer.GetPlayerCount() == 0);
    assert(!replayer.IsComplete());
}

}  // namespace

static void testLoad() {
    GameActionReplayer replayer;
    GameActionReplayer::MatchData matchData;
    LPErrInApp error = replayer.GetMatchData(matchData);
    assert(error != NULL);

    error = load(replayer, makeRecording({}));
    assert(error == NULL);
    assert(replayer.GetPlayerCount() == NUM_PLAYERS);
    std::string name;
    error = replayer.GetPlayerName(0, name);
    assert(error == NULL && name == "Guido \"Ace\"");
    error = replayer.GetPlayerName(NUM_PLAYERS, name);
    assert(error != NULL);

    error = replayer.GetMatchData(matchData);
    assert(error == NULL);
    assert(matchData.playerStartIx == 2 && matchData.scoreGoal == 21);
    // An old recording
    assert(matchData.variant == VR_BREDA);

    assert(!replayer.IsComplete());
    GameActionReplayer::GiocataData giocataData;
    error = replayer.GetNextGiocataData(giocataData);
    assert(error == NULL);
    assert(giocataData.playerStartIx == 2);
    assert(giocataData.deckOrder.size() == NUM_CARDS);
    assert(giocataData.deckOrder.front() == 39);
    assert(giocataData.deckOrder.back() == 0);
    assert(replayer.IsComplete());
    error = replayer.GetNextGiocataData(giocataData);
    assert(error != NULL);
}

static void testLoadErrors() {
    GameActionReplayer replayer;
    LPErrInApp error = replayer.LoadFile("does_not_exist.json");
    assert(error != NULL);
    error = loadText(replayer, "{ \"Actions\": [");
    assert(error != NULL);

    invjson::Value recording = makeRecording({});
    recording["FormatVersion"] = invjson::Value(99);
    checkRefused(recording);

    recording = makeRecording({});
    recording["Players"].AsArray().pop_back();
    checkRefused(recording);

    // Without MatchStarted
    recording = makeRecording({});
    recording["Actions"] = invjson::Value::MakeArray();
    checkRefused(recording);

    const std::vector<invjson::Value> wrongActions = {
        makeAction("Engine", "MatchStarted", 0, "ScoreGoal", 33),
        makeAction("Giocata", "Started", 0),
        makeDeck(NUM_CARDS),
        makeAction("Player", "PlayCard", 4, "Card", 0),
        makeAction("Player", "PlayCard", 0, "Card", NUM_CARDS),
        makeAction("Player", "PlayCard", 0),
        makeAction("Player", "Say", 0, "Say", SP_PIOMBO_TREPALI + 1),
        makeAction("Player", "Say", 0, "Say", -1),
        makeGoodGame(0, NAPOLETANA + 1, 0),
        makeGoodGame(0, NAPOLETANA, NUM_SUITS),
        makeAction("Player", "DeclareGoodGame", 0, "GoodGame", TRE_TRE),
    };
    for (const invjson::Value& action : wrongActions) {
        checkRefused(makeRecording({action}));
    }
    checkRefused(
        makeRecording({makeAction("Giocata", "Started", 0), makeDeck(32)}));
}

static void testVariant() {
    for (int variant = -1; variant <= NUM_VARIANTS; variant++) {
        invjson::Value recording = makeRecording({});
        recording["Actions"].AsArray()[0]["Variant"] = invjson::Value(variant);
        if (variant < 0 || variant == NUM_VARIANTS) {
            checkRefused(recording);
            continue;
        }
        GameActionReplayer replayer;
        LPErrInApp error = load(replayer, recording);
        assert(error == NULL);
        GameActionReplayer::MatchData matchData;
        error = replayer.GetMatchData(matchData);
        assert(error == NULL);
        assert(matchData.variant == variant);
    }
}

// The recording ends after the signal, or goes on with another player
static void testSignalWithoutCard() {
    const std::vector<invjson::Value> actions = {
        makeAction("Player", "Say", 2, "Say", SP_VOLO),
        makeAction("Player", "PlayCard", 3, "Card", 12)};
    for (size_t numActions = 1; numActions <= actions.size(); numActions++) {
        GameActionReplayer replayer;
        LPErrInApp error =
            load(replayer, makeRecording(std::vector<invjson::Value>(
                               actions.begin(), actions.begin() + numActions)));
        assert(error == NULL);
        FakeCore core(true);
        AlgPlayerAuto player(replayer, 2);
        player.ALG_SetCoreInterface(&core);
        error = player.ALG_HaveToPlay();
        assert(error != NULL);
        assert(core.vctCommands.empty());
    }
}

static void testAutoPlayer() {
    GameActionReplayer replayer;
    LPErrInApp error =
        load(replayer,
             makeRecording({makeGoodGame(2, QUATTRO_TRE, NOT_VALID_INDEX),
                            makeGoodGame(2, NAPOLETANA, 3),
                            makeAction("Player", "Say", 2, "Say", SP_HO_ILTRE),
                            makeAction("Player", "PlayCard", 2, "Card", 5),
                            makeAction("Player", "PlayCard", 3, "Card", 12)}));
    assert(error == NULL);

    Player players[NUM_PLAYERS];
    FakeCore core(true);
    for (Uint8 i = 0; i < NUM_PLAYERS; i++) {
        error = players[i].InitFromActionPlayer(replayer, i);
        assert(error == NULL);
        assert(players[i].GetIndex() == i);
        assert(players[i].GetType() == PT_AUTO);
        players[i].GetAlg()->ALG_SetCoreInterface(&core);
    }
    assert(players[1].GetName() == "Rensu");
    Player notRecorded;
    error = notRecorded.InitFromActionPlayer(replayer, NUM_PLAYERS);
    assert(error != NULL);
    assert(notRecorded.GetAlg() == NULL);

    // The next action is of another player
    error = players[3].GetAlg()->ALG_HaveToPlay();
    assert(error != NULL);
    assert(core.vctCommands.empty());

    // One call goes on until the card
    error = players[2].GetAlg()->ALG_HaveToPlay();
    assert(error == NULL);
    const std::vector<CoreCommand> expected = {
        {"GoodGame", 2, QUATTRO_TRE, NOT_VALID_INDEX},
        {"GoodGame", 2, NAPOLETANA, 3},
        {"Say", 2, SP_HO_ILTRE, 5},
        {"PlayCard", 2, 5, -1}};
    assert(core.vctCommands == expected);

    // A refused action is an error and is not consumed
    FakeCore refusingCore(false);
    players[3].GetAlg()->ALG_SetCoreInterface(&refusingCore);
    error = players[3].GetAlg()->ALG_HaveToPlay();
    assert(error != NULL);
    PlayerAction action;
    error = replayer.PeekPlayerAction(3, action);
    assert(error == NULL);
    assert(action.type == PlayerAction::Type::PlayCard && action.value == 12);

    players[3].GetAlg()->ALG_SetCoreInterface(&core);
    error = players[3].GetAlg()->ALG_HaveToPlay();
    assert(error == NULL);
    error = players[0].GetAlg()->ALG_HaveToPlay();
    assert(error != NULL);
}

void testGameActionReplayer() {
    std::cout << "Running GameActionReplayer tests..." << std::endl;
    testLoad();
    testLoadErrors();
    testVariant();
    testSignalWithoutCard();
    testAutoPlayer();
    std::cout << "GameActionReplayer tests PASSED" << std::endl;
}
