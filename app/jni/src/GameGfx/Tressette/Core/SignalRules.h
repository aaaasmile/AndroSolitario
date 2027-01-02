#ifndef TRESSETTE_SIGNAL_RULES_H
#define TRESSETTE_SIGNAL_RULES_H

#include "CardSpec.h"
#include "TressetteCoreDef.h"

namespace tressette {
// Which signals a variant offers with a card. The limits that are the same in
// all the variants (turn, one signal in a trick...) are in TressetteCore
namespace SignalRules {

// vctHand contains cardToPlay. pFirstCard is the first card of the trick, NULL
// if cardToPlay is the first one. Except in Breda, where every signal is
// admitted, the most important signal comes first
void GetSignals(eVariant variant, const VCT_CARDSPEC& vctHand,
                const CardSpec& cardToPlay, const CardSpec* pFirstCard,
                VCT_COMMANDS& vctSignals);

// A low card is played from asso with 2 or 3, not both, and at least 2 low
// cards: the partner should play the best card
bool IsLaMeglio(const VCT_CARDSPEC& vctHand, const CardSpec& cardToPlay);

// Suit that the signal is about, NOT_VALID_INDEX if it is about the whole hand
Uint8 GetSuitIxOfSignal(eSayPlayer eSay, const CardSpec& cardToPlay);

}  // namespace SignalRules
}  // namespace tressette

#endif
