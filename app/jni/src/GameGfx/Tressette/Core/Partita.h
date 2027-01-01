#ifndef __CPARTITA_H__
#define __CPARTITA_H__

#include <deque>

#include "ErrorInfo.h"
#include "TressetteCoreDef.h"
#include "TressetteTraits.h"

namespace tressette {

class Partita {
    enum eFN_ACTION_PARTITA { ACT_PARTITA_STARTED, ACT_PARTITA_END };

    struct ActionItemPartita {
        eFN_ACTION_PARTITA nextAction;
        Uint8 playerIx;
    };
    typedef std::deque<ActionItemPartita> DEQ_ACT_PARTITA;

   public:
    Partita();
    bool IsOngoing() const { return _partitaState == PARTITA_ONGOING; }
    void SetPartitaCB(PartitaCb& partitaCb) { _partitaCb = partitaCb; }
    LPErrInApp NewPartita(Uint8 playerStartIx);
    // The match is ongoing until NextAction executes the queued end
    void PartitaEnd();
    void Reset();
    LPErrInApp NextAction(bool& hasAction);

   private:
    ePartitaStatus _partitaState;
    PartitaCb _partitaCb;
    DEQ_ACT_PARTITA _deqNextAction;
};

}  // namespace tressette
#endif
