#ifndef ___CGIOCATA____H
#define ___CGIOCATA____H

#include <deque>

#include "ErrorInfo.h"
#include "TressetteCoreDef.h"
#include "TressetteTraits.h"

namespace tressette {

class Giocata {
    enum eFN_ACTION_GIO { GIOC_STARTED, GIOC_WITHWIN_ENDED };

    // index is the starting player for GIOC_STARTED, the winning team for
    // GIOC_WITHWIN_ENDED
    struct ActionItemGio {
        eFN_ACTION_GIO nextAction;
        Uint8 index;
    };
    typedef std::deque<ActionItemGio> DEQ_ACTIT_GIO;

   public:
    Giocata();
    void SetGiocataCB(GiocataCb& giocataCb) { _giocataCb = giocataCb; }
    LPErrInApp NewGiocata(Uint8 playerIx);
    void Reset();
    LPErrInApp NextAction(bool& hasAction);
    void PlayerGiocataWins(Uint8 teamWinnerIx);

   private:
    GiocataCb _giocataCb;
    eGiocataStatus _giocataStatus;
    DEQ_ACTIT_GIO _deqNextAction;
    int _numGiocata;
};
}  // namespace tressette

#endif
