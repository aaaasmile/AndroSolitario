#ifndef ___ALGPLAYER_H_
#define ___ALGPLAYER_H_

#include "CardSpec.h"
#include "ErrorInfo.h"
#include "TressetteCoreDef.h"

namespace tressette {

class I_CORE_Game {
   public:
    virtual bool PlayCard(Uint8 playerIx, const CardSpec& cardSpec) = 0;
    virtual bool DeclareGoodGame(Uint8 playerIx, eDeclGoodGame goodGame,
                                 Uint8 suitIx) = 0;
    // cardToPlay is the card that the player plays after the signal
    virtual bool Say(Uint8 playerIx, eSayPlayer eSay,
                     const CardSpec& cardToPlay) = 0;
    virtual void GetAdmittedCommands(VCT_COMMANDS& vct_Commands, Uint8 playerIx,
                                     const CardSpec& cardToPlay) = 0;
    virtual void AbandonGame(Uint8 playerIx) = 0;
};

// GetManoWinner returns a player index, GetGiocataWinner and GetMatchWinner
// return a team index (0 or 1)
class I_MatchScore {
   public:
    virtual bool IsGiocataEnd() = 0;
    virtual bool IsMatchEnd() = 0;
    virtual Uint8 GetManoWinner() = 0;
    virtual Uint8 GetGiocataWinner() = 0;
    virtual Uint8 GetMatchWinner() = 0;
    virtual int GetPointsPlayer(Uint8 playerIx) = 0;
    virtual int GetManoRound() = 0;
    virtual bool IsGameAbandoned() = 0;
};

// Implemented by the player algorithm and called by the core.
// Players 0 and 2 play against 1 and 3.
class I_ALG_Player {
   public:
    virtual void ALG_SetCoreInterface(I_CORE_Game* pCore) = 0;
    virtual void ALG_SetPlayerIndex(Uint8 playerIx) = 0;
    virtual void ALG_SetOpponentIndex(Uint8 playerIx) = 0;
    virtual void ALG_SetAssociateIndex(Uint8 playerIx) = 0;
    virtual void ALG_SetLevel(eGameLevel level) = 0;
    virtual void ALG_SetVariant(eVariant variant) = 0;
    virtual void ALG_NewMatch(int numPlayers) = 0;
    virtual void ALG_NewGiocata(const VCT_CARDSPEC& vctCards,
                                Uint8 playerStartIx) = 0;
    virtual void ALG_PlayerHasPlayed(Uint8 playerIx,
                                     const CardSpec& cardSpec) = 0;
    virtual void ALG_PLayerDeclareGoodGame(Uint8 playerIx,
                                           eDeclGoodGame goodGame,
                                           Uint8 suitIx) = 0;
    virtual void ALG_PlayerHasSaid(Uint8 playerIx, eSayPlayer eSay) = 0;
    virtual void ALG_ManoEnd(I_MatchScore* pScore) = 0;
    virtual void ALG_GiocataEnd(I_MatchScore* pScore) = 0;
    virtual void ALG_MatchEnd(I_MatchScore* pScore) = 0;
    virtual LPErrInApp ALG_HaveToPlay() = 0;
};

}  // namespace tressette
#endif
