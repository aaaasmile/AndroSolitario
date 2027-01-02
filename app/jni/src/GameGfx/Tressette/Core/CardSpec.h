#ifndef ___CARDSPEC_H_
#define ___CARDSPEC_H_

#include <SDL3/SDL.h>

#include <string>
#include <vector>

#include "Config.h"

namespace tressette {
enum eCardRank { RANK_RE = 10, RANK_ASSO = 11, RANK_DUE = 12, RANK_TRE = 13 };

class CardSpec {
   public:
    CardSpec();
    void SetCardIndex(Uint8 index);
    int GetCardIndex() const { return _index; }
    eSUIT GetSuit() const { return _suit; }
    std::string GetName() const { return _cardName; }
    bool operator==(const CardSpec& r) const { return _index == r._index; }
    bool operator!=(const CardSpec& r) const { return _index != r._index; }
    // Strength inside the suit: 3, 2, asso, re, cavallo, fante, 7, 6, 5, 4
    int GetRank() const;
    // Value in thirds of a point
    int GetPoints() const;

   private:
    Uint8 _index;
    eSUIT _suit;
    std::string _cardName;
};

typedef std::vector<CardSpec> VCT_CARDSPEC;
}  // namespace tressette
#endif
