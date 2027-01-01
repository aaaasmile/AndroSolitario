#ifndef _ALG_PLAYER_H__
#define _ALG_PLAYER_H__

#include "AlgCoreInterface.h"

namespace tressette {

// Declares its good games and plays a random admitted card, after the signal
// that describes it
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

   private:
    VCT_CARDSPEC cardsOfSuit(eSUIT suit) const;
    void declareGoodGames();
    CardSpec chooseRandomCard() const;
    eSayPlayer chooseSignal(const CardSpec& cardToPlay) const;
    void signal(const CardSpec& cardToPlay);

   private:
    I_CORE_Game* _p_CoreGame;
    Uint8 _myIndex;
    VCT_CARDSPEC _vctMyCards;
    VCT_CARDSPEC _vctCardsOnTrick;
    int _numTricksPlayed;
};

}  // namespace tressette

#endif
