#ifndef TRESSETTE_SETTINGS_H__
#define TRESSETTE_SETTINGS_H__

#include <SDL3/SDL.h>

#include <string>

#include "../Core/TressetteCoreDef.h"
#include "DeckType.h"

namespace tressette {
// Options of Tressette stored in GameSettings::GameOptions. The name of the
// first player is GameSettings::PlayerName, as in the other games.
namespace TressetteSettings {

static const char* const BackgroundName = "Im000740";

void SetDefaults();
// Replaces the values that are missing or not valid
void Validate();

std::string GetPlayerName(Uint8 playerIx);
// With an empty name the default one is used
void SetPlayerName(Uint8 playerIx, const std::string& name);
int GetScoreGoal();
void SetScoreGoal(int scoreGoal);
eVariant GetVariant();
void SetVariant(eVariant variant);
bool IsGoodGamesEnabled();
void SetGoodGamesEnabled(bool isEnabled);

int GetNumScoreGoals();
int GetScoreGoalOnIndex(int index);
int GetIndexOfScoreGoal(int scoreGoal);

// From the index of a card in the game (0 to 39) to its image in the deck
int GetCardIndexInDeck(int cardIx, DeckType& deckType);

}  // namespace TressetteSettings
}  // namespace tressette

#endif
