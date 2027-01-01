#ifndef _ALG_PLAYER_H__
#define _ALG_PLAYER_H__

#include "AlgCoreInterface.h"

namespace tressette {

// Placeholder: it does not play yet, every method is empty (port plan, phase 4)
class AlgPlayer : public I_ALG_Player {
   public:
    AlgPlayer();
    virtual ~AlgPlayer();

    // interface I_ALG_Player - start
    virtual void ALG_SetCoreInterface(I_CORE_Game* pCore);
    virtual void ALG_SetPlayerIndex(Uint8 playerIx);
    virtual void ALG_SetOpponentIndex(Uint8 playerIx);
    virtual void ALG_SetAssociateIndex(Uint8 playerIx);
    virtual void ALG_NewMatch(int numPlayers);
    virtual void ALG_NewGiocata(const VCT_CARDSPEC& vctCards,
                                Uint8 playerStartIx);
    virtual void ALG_PlayerHasPlayed(Uint8 playerIx, const CardSpec& cardSpec);
    virtual void ALG_PLayerDeclareGoodGame(Uint8 playerIx,
                                           eDeclGoodGame goodGame,
                                           Uint8 suitIx);
    virtual void ALG_PlayerHasSaid(Uint8 playerIx, eSayPlayer eSay);
    virtual void ALG_ManoEnd(I_MatchScore* pScore);
    virtual void ALG_GiocataEnd(I_MatchScore* pScore);
    virtual void ALG_MatchEnd(I_MatchScore* pScore);
    virtual LPErrInApp ALG_HaveToPlay();
    // interface I_ALG_Player - end
};

}  // namespace tressette

#endif
