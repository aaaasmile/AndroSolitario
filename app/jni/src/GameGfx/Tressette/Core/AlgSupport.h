#ifndef _ALGSUPPORT_H____
#define _ALGSUPPORT_H____

#include "CardSpec.h"
#include "TressetteCoreDef.h"

namespace tressette {
namespace AlgSupport {

// Replaces the content of vctGoodGames with all the good games in the hand
void GetAvailbDeclGoodGames(const VCT_CARDSPEC& vctCardsInHand,
                            VCT_GOODGAMEDETAIL& vctGoodGames);

}  // namespace AlgSupport
}  // namespace tressette

#endif
