#ifndef TRESSETTE_GAME_ACTION_REPLAYER_H
#define TRESSETTE_GAME_ACTION_REPLAYER_H

#include <cstddef>
#include <string>
#include <vector>

#include "../../../Lib/Json/Json.h"
#include "CardSpec.h"
#include "ErrorInfo.h"
#include "TressetteCoreDef.h"

namespace tressette {

// Reads a file of GameActionRecorder. The core takes from it the first player,
// the goal, the variant and the decks, AlgPlayerAuto the actions of the
// players.
class GameActionReplayer {
   public:
    struct PlayerAction {
        enum class Type { Say, PlayCard, DeclareGoodGame };

        Type type;
        Uint8 playerIx;
        // eSayPlayer, card index or eDeclGoodGame
        int value;
        // Only for DeclareGoodGame
        Uint8 suitIx;
        // Position in the recording
        size_t sequence;
    };

    struct GiocataData {
        Uint8 playerStartIx;
        std::vector<Uint8> deckOrder;
    };

    struct MatchData {
        Uint8 playerStartIx;
        int scoreGoal;
        // Breda in the old recordings, that do not have it
        eVariant variant;
    };

    GameActionReplayer();

    LPErrInApp LoadFile(const std::string& filePath);
    size_t GetPlayerCount() const { return _vctPlayerNames.size(); }
    LPErrInApp GetPlayerName(Uint8 playerIx, std::string& name) const;
    LPErrInApp GetMatchData(MatchData& matchData) const;
    LPErrInApp GetNextGiocataData(GiocataData& giocataData);
    // Error if the next action is missing or belongs to another player. The
    // action stays the next one until ConsumePlayerAction
    LPErrInApp PeekPlayerAction(Uint8 playerIx, PlayerAction& action) const;
    // The next card of the player: a recorded signal does not have its card
    LPErrInApp PeekNextCard(Uint8 playerIx, CardSpec& card) const;
    void ConsumePlayerAction();
    // All the decks and all the actions have been used
    bool IsComplete() const;

   private:
    void reset();
    LPErrInApp loadJson(const std::string& json);
    LPErrInApp loadPlayers(const invjson::Value& document);
    LPErrInApp loadActions(const invjson::Value& document);
    LPErrInApp loadDeck(const invjson::Value& entry, Uint8 playerStartIx);
    LPErrInApp loadPlayerAction(const invjson::Value& entry,
                                const std::string& actionName, size_t sequence);

   private:
    bool _isLoaded;
    MatchData _matchData;
    std::vector<std::string> _vctPlayerNames;
    std::vector<GiocataData> _vctGiocateData;
    std::vector<PlayerAction> _vctPlayerActions;
    size_t _nextGiocataIx;
    size_t _nextActionIx;
};

}  // namespace tressette

#endif
