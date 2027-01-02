#ifndef _ALG_PLAYER_H__
#define _ALG_PLAYER_H__

#include "AlgCoreInterface.h"
#include "HiddenHands.h"

namespace tressette {

// Declares its good games, chooses a card and plays it after the signal that
// describes it. The level DUMMY chooses a random card, the others follow the
// rules of the game and, when no rule applies, search the best card.
class AlgPlayer : public I_ALG_Player {
   public:
    AlgPlayer();
    virtual ~AlgPlayer();

    // interface I_ALG_Player - start
    virtual void ALG_SetCoreInterface(I_CORE_Game* pCore);
    virtual void ALG_SetPlayerIndex(Uint8 playerIx);
    virtual void ALG_SetOpponentIndex(Uint8 playerIx);
    virtual void ALG_SetAssociateIndex(Uint8 playerIx);
    virtual void ALG_SetLevel(eGameLevel level);
    virtual void ALG_SetVariant(eVariant variant);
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
    // Strongest first. NAPOLA is asso, 2 and 3, VENTICINQUE is 2 and 3,
    // VENTINOVE is asso and 3, VENTOTTO is asso and 2
    enum ePizzico {
        PIZZ_NAPOLA,
        PIZZ_VENTICINQUE,
        PIZZ_VENTINOVE,
        PIZZ_VENTOTTO,
        PIZZ_TRE,
        PIZZ_DUE,
        PIZZ_ASSO,
        PIZZ_NONE
    };

    VCT_CARDSPEC cardsOfSuit(eSUIT suit) const;
    VCT_CARDSPEC admittedCards() const;
    void declareGoodGames();
    CardSpec chooseCard() const;
    CardSpec chooseRandomCard() const;
    bool chooseFirstCard(CardSpec& card) const;
    bool chooseNapola(CardSpec& card) const;
    CardSpec chooseOpening() const;
    bool chooseNextCard(CardSpec& card) const;
    CardSpec searchBestCard() const;
    ePizzico pizzicoOfSuit(eSUIT suit) const;
    eSUIT longestSuit(const bool (&isExcluded)[NUM_SUITS]) const;
    CardSpec bestScartino(eSUIT suit) const;
    bool isPartnerTaking() const;
    eSayPlayer chooseBredaSignal(const CardSpec& cardToPlay) const;
    bool chooseSignal(const VCT_COMMANDS& vctAdmitted,
                      const CardSpec& cardToPlay, eSayPlayer& eSay) const;
    void signal(const CardSpec& cardToPlay);

   private:
    I_CORE_Game* _p_CoreGame;
    Uint8 _myIndex;
    VCT_CARDSPEC _vctMyCards;
    VCT_CARDSPEC _vctCardsOnTrick;
    Uint8 _trickStartIx;
    int _numTricksPlayed;
    eGameLevel _level;
    eVariant _variant;
    // The signal of the partner in this trick asks for the best card
    bool _isBestCardAsked;
    bool _vctHasNapola[NUM_SUITS];
    HiddenHands _hiddenHands;
};

}  // namespace tressette

#endif
