#ifndef TRESSETTE_TRAITS___H_
#define TRESSETTE_TRAITS___H_

#include "ErrorInfo.h"
#include "TressetteCoreDef.h"

namespace tressette {

// trait Partita
typedef struct {
    void (*const PartitaStarted)(void* self, Uint8 playerIx);
    void (*const PartitaEnded)(void* self);
    void (*const ActionExecuted)(void* self, const char* actionName,
                                 int playerIx);
} VPartitaCb, *LPVPartitaCb;

typedef struct {
    VPartitaCb const* tc;
    void* self;
} PartitaCb, *LPPartitaCb;

// trait Giocata
typedef struct {
    LPErrInApp (*const GiocataStarted)(void* self, Uint8 playerStartIx);
    void (*const GiocataEndedWinner)(void* self, Uint8 teamWinnerIx);
    void (*const ActionExecuted)(void* self, const char* actionName,
                                 int parameter);
} VGiocataCb, *LPVGiocataCb;

typedef struct {
    VGiocataCb const* tc;
    void* self;
} GiocataCb, *LPGiocataCb;

// trait Mano
typedef struct {
    void (*const Mano_End)(void* self);
    LPErrInApp (*const NtyWaitingPlayer_Toplay)(void* self, Uint8 playerIx);
    void (*const ActionExecuted)(void* self, const char* actionName,
                                 int parameter);
} VManoCb, *LPVManoCb;

typedef struct {
    VManoCb const* tc;
    void* self;
} ManoCb, *LPManoCb;

}  // namespace tressette

#endif
