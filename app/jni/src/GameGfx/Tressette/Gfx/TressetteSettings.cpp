#include "TressetteSettings.h"

#include "GameSettings.h"

namespace tressette {
namespace TressetteSettings {

static const char* const g_GoodGamesKey = "GoodGames";
static const char* const g_ScoreGoalKey = "ScoreGoal";
static const char* const g_VariantKey = "Variant";
static const char* const g_PlayerNameKeys[NUM_PLAYERS] = {
    "", "PlayerName2", "PlayerName3", "PlayerName4"};
static const char* const g_DefaultNames[NUM_PLAYERS] = {"Virginio", "Bombolo",
                                                        "Socio", "Cucciolo"};
static const int g_ScoreGoals[] = {11, 21, SCORE_GOAL, 41, 51};

static std::string getOption(const char* key) {
    const std::map<std::string, std::string>& options =
        GameSettings::GetSettings()->GameOptions;
    std::map<std::string, std::string>::const_iterator option =
        options.find(key);
    return option == options.end() ? "" : option->second;
}

static void setOption(const char* key, const std::string& value) {
    GameSettings::GetSettings()->GameOptions[key] = value;
}

int GetNumScoreGoals() {
    return static_cast<int>(sizeof(g_ScoreGoals) / sizeof(g_ScoreGoals[0]));
}

int GetScoreGoalOnIndex(int index) {
    if (index < 0 || index >= GetNumScoreGoals()) {
        return SCORE_GOAL;
    }
    return g_ScoreGoals[index];
}

int GetIndexOfScoreGoal(int scoreGoal) {
    for (int i = 0; i < GetNumScoreGoals(); i++) {
        if (g_ScoreGoals[i] == scoreGoal) {
            return i;
        }
    }
    return GetIndexOfScoreGoal(SCORE_GOAL);
}

std::string GetPlayerName(Uint8 playerIx) {
    SDL_assert(playerIx < NUM_PLAYERS);
    const std::string name = playerIx == PLAYER1
                                 ? GameSettings::GetSettings()->PlayerName
                                 : getOption(g_PlayerNameKeys[playerIx]);
    return name.empty() ? g_DefaultNames[playerIx] : name;
}

void SetPlayerName(Uint8 playerIx, const std::string& name) {
    SDL_assert(playerIx < NUM_PLAYERS);
    const std::string newName = name.empty() ? g_DefaultNames[playerIx] : name;
    if (playerIx == PLAYER1) {
        GameSettings::GetSettings()->PlayerName = newName;
    } else {
        setOption(g_PlayerNameKeys[playerIx], newName);
    }
}

int GetScoreGoal() {
    const int scoreGoal = SDL_atoi(getOption(g_ScoreGoalKey).c_str());
    return GetScoreGoalOnIndex(GetIndexOfScoreGoal(scoreGoal));
}

void SetScoreGoal(int scoreGoal) {
    setOption(g_ScoreGoalKey, std::to_string(scoreGoal));
}

// Breda if the option is missing, as in an old settings file
eVariant GetVariant() {
    const int variant = SDL_atoi(getOption(g_VariantKey).c_str());
    return variant >= 0 && variant < NUM_VARIANTS
               ? static_cast<eVariant>(variant)
               : VR_BREDA;
}

void SetVariant(eVariant variant) {
    setOption(g_VariantKey, std::to_string(static_cast<int>(variant)));
}

bool IsGoodGamesEnabled() { return getOption(g_GoodGamesKey) != "0"; }

void SetGoodGamesEnabled(bool isEnabled) {
    setOption(g_GoodGamesKey, isEnabled ? "1" : "0");
}

void SetDefaults() {
    GameSettings* pSettings = GameSettings::GetSettings();
    pSettings->BackgroundType = BackgroundTypeEnum::Image;
    setOption(GAMESET::SceneBackgroundOptionKey, BackgroundName);
    for (Uint8 i = 0; i < NUM_PLAYERS; i++) {
        SetPlayerName(i, g_DefaultNames[i]);
    }
    SetScoreGoal(SCORE_GOAL);
    SetVariant(VR_BREDA);
    SetGoodGamesEnabled(true);
}

void Validate() {
    GameSettings* pSettings = GameSettings::GetSettings();
    if (pSettings->BackgroundType != BackgroundTypeEnum::Green) {
        pSettings->BackgroundType = BackgroundTypeEnum::Image;
    }
    setOption(GAMESET::SceneBackgroundOptionKey, BackgroundName);
    for (Uint8 i = 0; i < NUM_PLAYERS; i++) {
        SetPlayerName(i, GetPlayerName(i));
    }
    SetScoreGoal(GetScoreGoal());
    SetVariant(GetVariant());
    SetGoodGamesEnabled(IsGoodGamesEnabled());
}

int GetCardIndexInDeck(int cardIx, DeckType& deckType) {
    if (deckType.GetType() != eDeckType::TAROCK_PIEMONT) {
        return cardIx;
    }
    // 14 cards for each suit: 8, 9, 10 and the queen are not used
    static const int vctTarockIx[NUM_CARDS_SUIT] = {0, 1, 2,  3,  4,
                                                    5, 6, 10, 11, 13};
    return cardIx / NUM_CARDS_SUIT * deckType.GetNumCardInSuit() +
           vctTarockIx[cardIx % NUM_CARDS_SUIT];
}

}  // namespace TressetteSettings
}  // namespace tressette
