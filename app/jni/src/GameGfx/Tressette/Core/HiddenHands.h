#ifndef TRESSETTE_HIDDEN_HANDS_H
#define TRESSETTE_HIDDEN_HANDS_H

#include "CardSpec.h"
#include "TressetteCoreDef.h"

namespace tressette {

// What a player knows about the cards of the others: the cards already played,
// who could not follow a suit and the declared good games
class HiddenHands {
   public:
    HiddenHands();

    void NewGiocata(Uint8 myIndex, const VCT_CARDSPEC& vctMyCards);
    void CardPlayed(Uint8 playerIx, const CardSpec& card, eSUIT suitLed);
    void GoodGameDeclared(Uint8 playerIx, eDeclGoodGame goodGame, Uint8 suitIx);

    bool CanHave(Uint8 playerIx, const CardSpec& card) const;
    // Can the player have a stronger card of the same suit?
    bool CanBeat(Uint8 playerIx, const CardSpec& card) const;
    // Gives the hidden cards to the other players at random, in a way that
    // agrees with everything known. The hand of the player itself stays empty
    void Deal(VCT_CARDSPEC (&vctHands)[NUM_PLAYERS]) const;

   private:
    void setOwner(int cardIx, Uint8 playerIx);
    void setNotOwner(int cardIx, Uint8 playerIx);

   private:
    Uint8 _myIndex;
    // One bit for each player that can have the card. 0: the card was played,
    // or it is of the player itself
    Uint8 _vctOwners[NUM_CARDS];
    int _vctNumCards[NUM_PLAYERS];
};

}  // namespace tressette

#endif
