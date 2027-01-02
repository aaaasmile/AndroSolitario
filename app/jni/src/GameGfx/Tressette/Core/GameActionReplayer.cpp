#include "GameActionReplayer.h"

#include <SDL3/SDL.h>

#include <limits>

using namespace tressette;

namespace {

const int SUPPORTED_FORMAT_VERSION = 1;

LPErrInApp invalidRecording(const char* reason) {
    return ERR_UTIL::ErrorCreate("Invalid recording: %s", reason);
}

LPErrInApp invalidAction(const char* reason, size_t sequence) {
    char errorMessage[256];
    snprintf(errorMessage, sizeof(errorMessage), "%s (action %d)", reason,
             static_cast<int>(sequence));
    return invalidRecording(errorMessage);
}

// Accepts integers from 0 to limit - 1
bool readInteger(const invjson::Value* value, int limit, int& result) {
    if (value == NULL || value->GetType() != invjson::Value::Type::Number) {
        return false;
    }
    const double number = value->AsNumber();
    if (!(number >= 0 && number < limit) ||
        number != static_cast<int>(number)) {
        return false;
    }
    result = static_cast<int>(number);
    return true;
}

bool readString(const invjson::Value* value, std::string& result) {
    if (value == NULL || value->GetType() != invjson::Value::Type::String) {
        return false;
    }
    result = value->AsString();
    return true;
}

bool isArray(const invjson::Value* value) {
    return value != NULL && value->GetType() == invjson::Value::Type::Array;
}

}  // namespace

GameActionReplayer::GameActionReplayer() { reset(); }

void GameActionReplayer::reset() {
    _isLoaded = false;
    _matchData = {NOT_VALID_INDEX, 0, VR_BREDA};
    _vctPlayerNames.clear();
    _vctGiocateData.clear();
    _vctPlayerActions.clear();
    _nextGiocataIx = 0;
    _nextActionIx = 0;
}

LPErrInApp GameActionReplayer::LoadFile(const std::string& filePath) {
    reset();
    size_t dataSize = 0;
    void* pData = SDL_LoadFile(filePath.c_str(), &dataSize);
    if (pData == NULL) {
        return ERR_UTIL::ErrorCreate("Unable to read the replay file %s: %s",
                                     filePath.c_str(), SDL_GetError());
    }
    const std::string json(static_cast<const char*>(pData), dataSize);
    SDL_free(pData);

    LPErrInApp error = loadJson(json);
    if (error != NULL) {
        reset();
        return error;
    }
    _isLoaded = true;
    return NULL;
}

LPErrInApp GameActionReplayer::loadJson(const std::string& json) {
    const invjson::ParseResult parsed = invjson::Parse(json);
    if (!parsed.success) {
        char errorMessage[256];
        snprintf(errorMessage, sizeof(errorMessage),
                 "parse error at byte %llu: %s",
                 static_cast<unsigned long long>(parsed.errorOffset),
                 parsed.errorMessage.c_str());
        return invalidRecording(errorMessage);
    }

    int formatVersion = 0;
    if (!readInteger(parsed.value.Find("FormatVersion"),
                     std::numeric_limits<int>::max(), formatVersion) ||
        formatVersion != SUPPORTED_FORMAT_VERSION) {
        return invalidRecording("unsupported or missing FormatVersion");
    }
    LPErrInApp error = loadPlayers(parsed.value);
    if (error != NULL) {
        return error;
    }
    return loadActions(parsed.value);
}

LPErrInApp GameActionReplayer::loadPlayers(const invjson::Value& document) {
    const invjson::Value* players = document.Find("Players");
    if (!isArray(players) || players->AsArray().size() != NUM_PLAYERS) {
        return invalidRecording("Players must be an array of 4 players");
    }
    for (const invjson::Value& entry : players->AsArray()) {
        std::string name;
        int playerIx = 0;
        if (!readString(entry.Find("Name"), name) ||
            !readInteger(entry.Find("Ix"), NUM_PLAYERS, playerIx) ||
            playerIx != static_cast<int>(_vctPlayerNames.size())) {
            return invalidRecording("a player has a wrong Name or Ix");
        }
        _vctPlayerNames.push_back(name);
    }
    return NULL;
}

LPErrInApp GameActionReplayer::loadActions(const invjson::Value& document) {
    const invjson::Value* actions = document.Find("Actions");
    if (!isArray(actions)) {
        return invalidRecording("Actions must be an array");
    }

    // First player of a giocata that has not its deck yet
    Uint8 pendingStartIx = NOT_VALID_INDEX;
    const invjson::Value::Array& entries = actions->AsArray();
    for (size_t i = 0; i < entries.size(); i++) {
        const invjson::Value& entry = entries[i];
        std::string source;
        std::string actionName;
        if (!readString(entry.Find("Source"), source) ||
            !readString(entry.Find("Action"), actionName)) {
            return invalidAction("Source or Action is missing", i);
        }

        int playerIx = 0;
        if (source == "Engine" && actionName == "MatchStarted") {
            int scoreGoal = 0;
            int variant = VR_BREDA;
            const invjson::Value* pVariant = entry.Find("Variant");
            if (_matchData.playerStartIx != NOT_VALID_INDEX ||
                !readInteger(entry.Find("Player"), NUM_PLAYERS, playerIx) ||
                !readInteger(entry.Find("ScoreGoal"),
                             std::numeric_limits<int>::max(), scoreGoal) ||
                (pVariant != NULL &&
                 !readInteger(pVariant, NUM_VARIANTS, variant))) {
                return invalidAction("MatchStarted is not valid", i);
            }
            _matchData.playerStartIx = static_cast<Uint8>(playerIx);
            _matchData.scoreGoal = scoreGoal;
            _matchData.variant = static_cast<eVariant>(variant);
        } else if (source == "Giocata" && actionName == "Started") {
            if (pendingStartIx != NOT_VALID_INDEX ||
                !readInteger(entry.Find("Player"), NUM_PLAYERS, playerIx)) {
                return invalidAction("Giocata Started is not valid", i);
            }
            pendingStartIx = static_cast<Uint8>(playerIx);
        } else if (source == "Engine" && actionName == "ShuffledDeck") {
            if (pendingStartIx == NOT_VALID_INDEX) {
                return invalidAction("ShuffledDeck without Giocata Started", i);
            }
            LPErrInApp error = loadDeck(entry, pendingStartIx);
            if (error != NULL) {
                return error;
            }
            pendingStartIx = NOT_VALID_INDEX;
        } else if (source == "Player") {
            LPErrInApp error = loadPlayerAction(entry, actionName, i);
            if (error != NULL) {
                return error;
            }
        }
    }

    if (_matchData.playerStartIx == NOT_VALID_INDEX) {
        return invalidRecording("MatchStarted is missing");
    }
    if (pendingStartIx != NOT_VALID_INDEX) {
        return invalidRecording("the last giocata has no ShuffledDeck");
    }
    return NULL;
}

LPErrInApp GameActionReplayer::loadDeck(const invjson::Value& entry,
                                        Uint8 playerStartIx) {
    const invjson::Value* deck = entry.Find("Mazzo");
    if (!isArray(deck) || deck->AsArray().size() != NUM_CARDS) {
        return invalidRecording("Mazzo must be an array of 40 cards");
    }
    GiocataData giocataData;
    giocataData.playerStartIx = playerStartIx;
    for (const invjson::Value& card : deck->AsArray()) {
        int cardIx = 0;
        if (!readInteger(&card, NUM_CARDS, cardIx)) {
            return invalidRecording("Mazzo has a wrong card index");
        }
        giocataData.deckOrder.push_back(static_cast<Uint8>(cardIx));
    }
    _vctGiocateData.push_back(giocataData);
    return NULL;
}

LPErrInApp GameActionReplayer::loadPlayerAction(const invjson::Value& entry,
                                                const std::string& actionName,
                                                size_t sequence) {
    PlayerAction action;
    const char* valueKey = "";
    int valueLimit = 0;
    if (actionName == "Say") {
        action.type = PlayerAction::Type::Say;
        valueKey = "Say";
        valueLimit = SP_PIOMBO_TREPALI + 1;
    } else if (actionName == "PlayCard") {
        action.type = PlayerAction::Type::PlayCard;
        valueKey = "Card";
        valueLimit = NUM_CARDS;
    } else if (actionName == "DeclareGoodGame") {
        action.type = PlayerAction::Type::DeclareGoodGame;
        valueKey = "GoodGame";
        valueLimit = NAPOLETANA + 1;
    } else {
        // Abandon: the replay stops there, because no other action follows
        return NULL;
    }

    int playerIx = 0;
    if (!readInteger(entry.Find("Player"), NUM_PLAYERS, playerIx) ||
        !readInteger(entry.Find(valueKey), valueLimit, action.value)) {
        return invalidAction("wrong player action", sequence);
    }
    int suitIx = NOT_VALID_INDEX;
    if (action.type == PlayerAction::Type::DeclareGoodGame &&
        (!readInteger(entry.Find("Suit"), NOT_VALID_INDEX + 1, suitIx) ||
         (suitIx >= NUM_SUITS && suitIx != NOT_VALID_INDEX))) {
        return invalidAction("wrong suit of a good game", sequence);
    }
    action.playerIx = static_cast<Uint8>(playerIx);
    action.suitIx = static_cast<Uint8>(suitIx);
    action.sequence = sequence;
    _vctPlayerActions.push_back(action);
    return NULL;
}

LPErrInApp GameActionReplayer::GetPlayerName(Uint8 playerIx,
                                             std::string& name) const {
    if (playerIx >= _vctPlayerNames.size()) {
        return ERR_UTIL::ErrorCreate("The replay has no player %d", playerIx);
    }
    name = _vctPlayerNames[playerIx];
    return NULL;
}

LPErrInApp GameActionReplayer::GetMatchData(MatchData& matchData) const {
    if (!_isLoaded) {
        return ERR_UTIL::ErrorCreate("The replay is not loaded");
    }
    matchData = _matchData;
    return NULL;
}

LPErrInApp GameActionReplayer::GetNextGiocataData(GiocataData& giocataData) {
    if (_nextGiocataIx >= _vctGiocateData.size()) {
        return ERR_UTIL::ErrorCreate("The replay has no other deck");
    }
    giocataData = _vctGiocateData[_nextGiocataIx];
    _nextGiocataIx++;
    return NULL;
}

LPErrInApp GameActionReplayer::PeekPlayerAction(Uint8 playerIx,
                                                PlayerAction& action) const {
    if (_nextActionIx >= _vctPlayerActions.size()) {
        return ERR_UTIL::ErrorCreate(
            "The replay has no other action for player %d", playerIx);
    }
    const PlayerAction& nextAction = _vctPlayerActions[_nextActionIx];
    if (nextAction.playerIx != playerIx) {
        char errorMessage[128];
        snprintf(errorMessage, sizeof(errorMessage),
                 "Replay action %d is of player %d, not of player %d",
                 static_cast<int>(nextAction.sequence), nextAction.playerIx,
                 playerIx);
        return ERR_UTIL::ErrorCreate(errorMessage);
    }
    action = nextAction;
    return NULL;
}

LPErrInApp GameActionReplayer::PeekNextCard(Uint8 playerIx,
                                            CardSpec& card) const {
    for (size_t i = _nextActionIx; i < _vctPlayerActions.size(); i++) {
        const PlayerAction& action = _vctPlayerActions[i];
        if (action.playerIx != playerIx) {
            break;
        }
        if (action.type == PlayerAction::Type::PlayCard) {
            card.SetCardIndex(static_cast<Uint8>(action.value));
            return NULL;
        }
    }
    return ERR_UTIL::ErrorCreate("The replay has no next card for player %d",
                                 playerIx);
}

void GameActionReplayer::ConsumePlayerAction() {
    SDL_assert(_nextActionIx < _vctPlayerActions.size());
    _nextActionIx++;
}

bool GameActionReplayer::IsComplete() const {
    return _isLoaded && _nextGiocataIx >= _vctGiocateData.size() &&
           _nextActionIx >= _vctPlayerActions.size();
}
