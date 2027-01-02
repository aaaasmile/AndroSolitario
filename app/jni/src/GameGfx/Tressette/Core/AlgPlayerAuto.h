#ifndef TRESSETTE_ALG_PLAYER_AUTO_H
#define TRESSETTE_ALG_PLAYER_AUTO_H

#include "AlgCoreInterface.h"
#include "GameActionReplayer.h"

namespace tressette {

// Repeats the actions of a recorded player. The replayer is shared by the four
// players and must live longer than them
class AlgPlayerAuto : public I_ALG_Player {
   public:
    AlgPlayerAuto(GameActionReplayer& replayer, Uint8 playerIx);
    virtual ~AlgPlayerAuto();

    // interface I_ALG_Player - start
    virtual void ALG_SetCoreInterface(I_CORE_Game* pCore);
    virtual void ALG_SetPlayerIndex(Uint8 playerIx);
    virtual void ALG_SetOpponentIndex(Uint8 playerIx) {}
    virtual void ALG_SetAssociateIndex(Uint8 playerIx) {}
    virtual void ALG_SetLevel(eGameLevel level) {}
    virtual void ALG_SetVariant(eVariant variant) {}
    virtual void ALG_NewMatch(int numPlayers) {}
    virtual void ALG_NewGiocata(const VCT_CARDSPEC& vctCards,
                                Uint8 playerStartIx) {}
    virtual void ALG_PlayerHasPlayed(Uint8 playerIx, const CardSpec& cardSpec) {
    }
    virtual void ALG_PLayerDeclareGoodGame(Uint8 playerIx,
                                           eDeclGoodGame goodGame,
                                           Uint8 suitIx) {}
    virtual void ALG_PlayerHasSaid(Uint8 playerIx, eSayPlayer eSay) {}
    virtual void ALG_ManoEnd(I_MatchScore* pScore) {}
    virtual void ALG_GiocataEnd(I_MatchScore* pScore) {}
    virtual void ALG_MatchEnd(I_MatchScore* pScore) {}
    virtual LPErrInApp ALG_HaveToPlay();
    // interface I_ALG_Player - end

   private:
    bool execute(const GameActionReplayer::PlayerAction& action);

   private:
    GameActionReplayer& _replayer;
    I_CORE_Game* _p_CoreGame;
    Uint8 _myIndex;
};

}  // namespace tressette

#endif
