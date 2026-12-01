#include <cassert>
#include <iostream>

#include "CardRegionGfx.h"

void testCardRegion() {
    std::cout << "Running CardRegion drop tests..." << std::endl;

    DeckType deckType;
    LPErrInApp err = deckType.SetType(PIACENTINA);
    assert(err == NULL);

    CardRegionGfx deckRemain(
        RT_DECKSTOCK, CRD_VISIBLE | CRD_3D | CRD_DODROP, CRD_DOALL,
        CRD_DRAGTOP, 0, 0, 0, 0, 0, deckType, 0, 0);
    CardGfx topCard;
    topCard.SetFaceUp(false);
    deckRemain.PushCard(&topCard);

    CardStackGfx droppedCards;
    CardGfx droppedCard;
    droppedCards.PushCard(&droppedCard);

    assert(deckRemain.CanDrop(&droppedCards));
    assert(!deckRemain.CanDrop(NULL));

    std::cout << "CardRegion drop tests PASSED" << std::endl;
}
