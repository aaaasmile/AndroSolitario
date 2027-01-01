#include <cassert>
#include <iostream>

#include "../Core/Giocata.h"
#include "../Core/Partita.h"

using namespace tressette;

namespace {
struct Owner {
    int numStarted;
    int numEnded;
    int lastStartIx;
    int lastWinnerIx;
    bool isStartFailing;
};

void partitaStarted(void* self, Uint8 playerStartIx) {
    ((Owner*)self)->numStarted++;
    ((Owner*)self)->lastStartIx = playerStartIx;
}
LPErrInApp giocataStarted(void* self, Uint8 playerStartIx) {
    partitaStarted(self, playerStartIx);
    return ((Owner*)self)->isStartFailing ? ERR_UTIL::ErrorCreate("No deck")
                                          : NULL;
}
void giocataEnded(void* self, Uint8 teamWinnerIx) {
    ((Owner*)self)->numEnded++;
    ((Owner*)self)->lastWinnerIx = teamWinnerIx;
}
void partitaEnded(void* self) { ((Owner*)self)->numEnded++; }
void actionExecuted(void*, const char*, int) {}

const VGiocataCb giocataCbTable = {giocataStarted, giocataEnded,
                                   actionExecuted};
const VPartitaCb partitaCbTable = {partitaStarted, partitaEnded,
                                   actionExecuted};

template <typename T>
bool doNextAction(T& machine) {
    bool hasAction = false;
    LPErrInApp error = machine.NextAction(hasAction);
    assert(error == NULL);
    return hasAction;
}
}  // namespace

static void testGiocataStates() {
    Owner owner = {};
    GiocataCb giocataCb = {&giocataCbTable, &owner};
    Giocata giocata;
    giocata.SetGiocataCB(giocataCb);
    bool hasAction = doNextAction(giocata);
    assert(!hasAction);

    LPErrInApp error = giocata.NewGiocata(3);
    assert(error == NULL);
    assert(owner.numStarted == 0);
    error = giocata.NewGiocata(0);
    assert(error != NULL);
    hasAction = doNextAction(giocata);
    assert(hasAction);
    assert(owner.numStarted == 1 && owner.lastStartIx == 3);
    error = giocata.NewGiocata(0);
    assert(error != NULL);
    hasAction = doNextAction(giocata);
    assert(!hasAction);

    giocata.PlayerGiocataWins(1);
    assert(owner.numEnded == 0);
    hasAction = doNextAction(giocata);
    assert(hasAction);
    assert(owner.numEnded == 1 && owner.lastWinnerIx == 1);

    error = giocata.NewGiocata(0);
    assert(error == NULL);
    hasAction = doNextAction(giocata);
    assert(hasAction);
    assert(owner.numStarted == 2 && owner.lastStartIx == 0);

    giocata.Reset();
    error = giocata.NewGiocata(1);
    assert(error == NULL);

    owner.isStartFailing = true;
    error = giocata.NextAction(hasAction);
    assert(error != NULL);
}

static void testPartitaStates() {
    Owner owner = {};
    PartitaCb partitaCb = {&partitaCbTable, &owner};
    Partita partita;
    partita.SetPartitaCB(partitaCb);
    assert(!partita.IsOngoing());

    LPErrInApp error = partita.NewPartita(2);
    assert(error == NULL);
    assert(partita.IsOngoing());
    error = partita.NewPartita(2);
    assert(error != NULL);
    bool hasAction = doNextAction(partita);
    assert(hasAction);
    assert(owner.numStarted == 1 && owner.lastStartIx == 2);

    // Ongoing until the queued end is executed
    partita.PartitaEnd();
    assert(partita.IsOngoing());
    hasAction = doNextAction(partita);
    assert(hasAction);
    assert(owner.numEnded == 1);
    assert(!partita.IsOngoing());

    error = partita.NewPartita(0);
    assert(error == NULL);
}

void testGiocata() {
    std::cout << "Running Giocata tests..." << std::endl;
    testGiocataStates();
    testPartitaStates();
    std::cout << "Giocata tests PASSED" << std::endl;
}
