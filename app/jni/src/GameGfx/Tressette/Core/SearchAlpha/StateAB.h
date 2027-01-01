#ifndef TRESSETTE_STATE_AB_H
#define TRESSETTE_STATE_AB_H

#include <SDL3/SDL.h>

#include "../TressetteCoreDef.h"
#include "Hand.h"

namespace tressette {

struct MoveList {
    Uint8 vctPos[NUM_CARDS_HAND];
    int count;
};

// The cards of the four players, the trick on the table and the points taken
// from the initial position on
class StateAB {
   public:
    // playerIx is the next to play, at the start of a trick
    explicit StateAB(Uint8 playerIx);

    void AddCardToHand(Uint8 playerIx, const CardSpec& card);
    // For the cards that are already on the table: they are not in the hands
    void AddCardOnTrick(const CardSpec& card) {
        playPos(Hand::PosOfCard(card));
    }

    Uint8 GetPlayerOnTurn() const { return _playerIx; }
    int GetTeamOnTurn() const { return _playerIx % NUM_TEAMS; }
    bool IsTrickStart() const { return _numOnTrick == 0; }
    bool IsEnd() const { return IsTrickStart() && _vctHands[0].IsEmpty(); }
    // Thirds taken by the team on turn, less the thirds of the other team. All
    // the thirds count, also the ones of an incomplete group
    int Evaluate() const;

    // All the admitted cards, weakest first
    void GenerateAdmitted(MoveList& moves) const;
    // The admitted cards with a different result, the best ones to try first
    void GenerateMoves(MoveList& moves) const;
    void MakeMove(int pos);

   private:
    void playPos(int pos);
    void endTrick();
    bool isBeating(int pos) const;
    int orderOfMove(int pos) const;

   private:
    Hand _vctHands[NUM_PLAYERS];
    Hand _trick;
    int _thirdsDiff;
    Uint8 _playerIx;
    Uint8 _numOnTrick;
    Uint8 _winnerIx;
    Uint8 _winPos;
    Uint8 _suitLed;
    Uint8 _thirdsOnTrick;
};

}  // namespace tressette

#endif
