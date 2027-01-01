#ifndef ____CMANO_H
#define ____CMANO_H

#include <deque>

#include "ErrorInfo.h"
#include "TressetteCoreDef.h"
#include "TressetteTraits.h"

namespace tressette {

// One trick. A player is on turn only after NextAction has notified it with
// NtyWaitingPlayer_Toplay: a card or a signal sent before is refused, so the
// queue never holds more than one action.
class Mano {
    enum eFN_MANOACTION { MANO_WAITPL_TOPLAY, MANO_END };

    struct ActionItemMano {
        eFN_MANOACTION nextAction;
        Uint8 playerIx;
    };
    typedef std::deque<ActionItemMano> DEQ_ACTIONITEM;

   public:
    Mano();
    void SetManoCB(ManoCb& manoCb) { _manoCb = manoCb; }
    void Init(int numPlayers);
    LPErrInApp NewMano(Uint8 playerIx);
    bool IsOnTurn(Uint8 playerIx) const;
    bool Player_PlayACard(Uint8 playerIx);
    // The player is on turn and has not sent a signal in this trick
    bool IsSayAdmitted(Uint8 playerIx) const;
    // Queues no action and leaves the turn to the same player
    bool Player_Say(Uint8 playerIx);
    void Reset();
    LPErrInApp NextAction(bool& hasAction);
    eManoStatus GetState() const { return _manoState; }

   private:
    void waitPlayer(Uint8 playerIx);

   private:
    ManoCb _manoCb;
    eManoStatus _manoState;
    int _numPlayers;
    int _numCardsPlayed;
    bool _isSaidOnTurn;
    DEQ_ACTIONITEM _deqNextAction;
};

}  // namespace tressette

#endif
