#ifndef TRESSETTE_HAND_H
#define TRESSETTE_HAND_H

#include <SDL3/SDL.h>

#include "../CardSpec.h"

namespace tressette {

// A set of cards in the form used by the solver: a position is suit * 10 +
// strength, with strength from 0 (the 4) to 9 (the 3), and it is one bit of the
// set. The solver copies the hands at each move, so they must be small.
class Hand {
   public:
    Hand() : _cards(0) {}

    static int PosOfCard(const CardSpec& card);
    static CardSpec CardOfPos(int pos);
    static int SuitOfPos(int pos);
    // Value in thirds of a point
    static int PointsOfPos(int pos);

    void Add(int pos) { _cards |= bit(pos); }
    void Remove(int pos) { _cards &= ~bit(pos); }
    bool Has(int pos) const { return (_cards & bit(pos)) != 0; }
    bool HasSuit(int suit) const;
    bool IsEmpty() const { return _cards == 0; }
    Hand operator|(const Hand& r) const;

   private:
    static Uint64 bit(int pos) { return static_cast<Uint64>(1) << pos; }

   private:
    Uint64 _cards;
};

}  // namespace tressette

#endif
