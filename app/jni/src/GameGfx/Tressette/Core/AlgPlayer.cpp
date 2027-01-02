#include "AlgPlayer.h"

#include <algorithm>

#include "AlgSupport.h"
#include "SearchAlpha/AlgABSolver.h"
#include "SignalRules.h"

using namespace tressette;

// The cards of the others are not known: the same move is searched with several
// possible deals, and the card that is the best on average is played
static const int NUM_DEALS = 20;
static const int MAX_POSITIONS_DEAL = 8000;

AlgPlayer::AlgPlayer() {
    _p_CoreGame = NULL;
    _myIndex = NOT_VALID_INDEX;
    _numTricksPlayed = 0;
    _trickStartIx = NOT_VALID_INDEX;
    _level = STANDARD;
    _variant = VR_BREDA;
    _isBestCardAsked = false;
    std::fill(_vctHasNapola, _vctHasNapola + NUM_SUITS, false);
}

AlgPlayer::~AlgPlayer() {}

void AlgPlayer::ALG_SetCoreInterface(I_CORE_Game* pCore) {
    _p_CoreGame = pCore;
}

void AlgPlayer::ALG_SetPlayerIndex(Uint8 playerIx) { _myIndex = playerIx; }

void AlgPlayer::ALG_SetOpponentIndex(Uint8 playerIx) {}

void AlgPlayer::ALG_SetAssociateIndex(Uint8 playerIx) {}

void AlgPlayer::ALG_SetLevel(eGameLevel level) { _level = level; }

void AlgPlayer::ALG_SetVariant(eVariant variant) { _variant = variant; }

void AlgPlayer::ALG_NewMatch(int numPlayers) {}

void AlgPlayer::ALG_NewGiocata(const VCT_CARDSPEC& vctCards,
                               Uint8 playerStartIx) {
    _vctMyCards = vctCards;
    _vctCardsOnTrick.clear();
    _numTricksPlayed = 0;
    _isBestCardAsked = false;
    _hiddenHands.NewGiocata(_myIndex, vctCards);
    for (int suit = 0; suit < NUM_SUITS; suit++) {
        _vctHasNapola[suit] =
            pizzicoOfSuit(static_cast<eSUIT>(suit)) == PIZZ_NAPOLA;
    }
}

void AlgPlayer::ALG_PlayerHasPlayed(Uint8 playerIx, const CardSpec& cardSpec) {
    if (_vctCardsOnTrick.empty()) {
        _trickStartIx = playerIx;
    }
    _vctCardsOnTrick.push_back(cardSpec);
    _hiddenHands.CardPlayed(playerIx, cardSpec,
                            _vctCardsOnTrick.front().GetSuit());
    if (playerIx == _myIndex) {
        _vctMyCards.erase(
            std::remove(_vctMyCards.begin(), _vctMyCards.end(), cardSpec),
            _vctMyCards.end());
    }
}

void AlgPlayer::ALG_PLayerDeclareGoodGame(Uint8 playerIx,
                                          eDeclGoodGame goodGame,
                                          Uint8 suitIx) {
    _hiddenHands.GoodGameDeclared(playerIx, goodGame, suitIx);
}

void AlgPlayer::ALG_PlayerHasSaid(Uint8 playerIx, eSayPlayer eSay) {
    const int partnerIx = (_myIndex + 2) % NUM_PLAYERS;
    if (playerIx != partnerIx) {
        return;
    }
    switch (eSay) {
        case SP_BUSSO_LAMIGLIORE:
        case SP_LAMIGLIORE:
        case SP_VOGLIO_ILVENTICINQUE:
            _isBestCardAsked = true;
            break;
        default:
            break;
    }
}

void AlgPlayer::ALG_ManoEnd(I_MatchScore* pScore) {
    _vctCardsOnTrick.clear();
    _isBestCardAsked = false;
    _numTricksPlayed++;
}

void AlgPlayer::ALG_GiocataEnd(I_MatchScore* pScore) {}

void AlgPlayer::ALG_MatchEnd(I_MatchScore* pScore) {}

LPErrInApp AlgPlayer::ALG_HaveToPlay() {
    if (_p_CoreGame == NULL || _vctMyCards.empty()) {
        return ERR_UTIL::ErrorCreate("Player %d has nothing to play", _myIndex);
    }
    if (_numTricksPlayed == 0) {
        declareGoodGames();
    }
    const CardSpec cardToPlay = chooseCard();
    signal(cardToPlay);
    if (!_p_CoreGame->PlayCard(_myIndex, cardToPlay)) {
        return ERR_UTIL::ErrorCreate("The core has refused the card %s",
                                     cardToPlay.GetName().c_str());
    }
    return NULL;
}

VCT_CARDSPEC AlgPlayer::cardsOfSuit(eSUIT suit) const {
    VCT_CARDSPEC vctCards;
    for (const CardSpec& card : _vctMyCards) {
        if (card.GetSuit() == suit) {
            vctCards.push_back(card);
        }
    }
    return vctCards;
}

VCT_CARDSPEC AlgPlayer::admittedCards() const {
    VCT_CARDSPEC vctAdmitted;
    if (!_vctCardsOnTrick.empty()) {
        vctAdmitted = cardsOfSuit(_vctCardsOnTrick.front().GetSuit());
    }
    return vctAdmitted.empty() ? _vctMyCards : vctAdmitted;
}

void AlgPlayer::declareGoodGames() {
    VCT_GOODGAMEDETAIL vctGoodGames;
    AlgSupport::GetAvailbDeclGoodGames(_vctMyCards, vctGoodGames);
    for (const GoodGameDetail& detail : vctGoodGames) {
        // Refused when the good games are disabled: the player goes on
        _p_CoreGame->DeclareGoodGame(_myIndex, detail.goodGame, detail.suitIx);
    }
}

CardSpec AlgPlayer::chooseRandomCard() const {
    const VCT_CARDSPEC vctAdmitted = admittedCards();
    return vctAdmitted[SDL_rand(static_cast<Sint32>(vctAdmitted.size()))];
}

CardSpec AlgPlayer::chooseCard() const {
    if (_level == DUMMY) {
        return chooseRandomCard();
    }
    const VCT_CARDSPEC vctAdmitted = admittedCards();
    if (vctAdmitted.size() == 1) {
        return vctAdmitted.front();
    }
    CardSpec card;
    const bool isChosen =
        _vctCardsOnTrick.empty() ? chooseFirstCard(card) : chooseNextCard(card);
    return isChosen ? card : searchBestCard();
}

static bool isWeaker(const CardSpec& a, const CardSpec& b) {
    return a.GetRank() < b.GetRank();
}

static CardSpec strongestCard(const VCT_CARDSPEC& vctCards) {
    return *std::max_element(vctCards.begin(), vctCards.end(), isWeaker);
}

static bool isAsso(const CardSpec& card) { return card.GetRank() == RANK_ASSO; }

static bool isPizzico(const CardSpec& card) {
    return card.GetRank() >= RANK_ASSO;
}

bool AlgPlayer::chooseFirstCard(CardSpec& card) const {
    if (chooseNapola(card)) {
        return true;
    }
    if (_numTricksPlayed > 0) {
        return false;
    }
    card = chooseOpening();
    return true;
}

// Who had a napoletana plays the suit to the end
bool AlgPlayer::chooseNapola(CardSpec& card) const {
    for (int suit = 0; suit < NUM_SUITS; suit++) {
        const VCT_CARDSPEC vctCards = cardsOfSuit(static_cast<eSUIT>(suit));
        if (_vctHasNapola[suit] && !vctCards.empty()) {
            card = strongestCard(vctCards);
            return true;
        }
    }
    return false;
}

AlgPlayer::ePizzico AlgPlayer::pizzicoOfSuit(eSUIT suit) const {
    bool hasTre = false;
    bool hasDue = false;
    bool hasAsso = false;
    for (const CardSpec& card : cardsOfSuit(suit)) {
        hasTre = hasTre || card.GetRank() == RANK_TRE;
        hasDue = hasDue || card.GetRank() == RANK_DUE;
        hasAsso = hasAsso || isAsso(card);
    }
    if (hasTre && hasDue) {
        return hasAsso ? PIZZ_NAPOLA : PIZZ_VENTICINQUE;
    }
    if (hasTre) {
        return hasAsso ? PIZZ_VENTINOVE : PIZZ_TRE;
    }
    if (hasDue) {
        return hasAsso ? PIZZ_VENTOTTO : PIZZ_DUE;
    }
    return hasAsso ? PIZZ_ASSO : PIZZ_NONE;
}

// With the same length, the suit with the best pizzico
eSUIT AlgPlayer::longestSuit(const bool (&isExcluded)[NUM_SUITS]) const {
    int bestSuit = NUM_SUITS;
    size_t bestLength = 0;
    ePizzico bestPizzico = PIZZ_NONE;
    for (int i = 0; i < NUM_SUITS; i++) {
        const eSUIT suit = static_cast<eSUIT>(i);
        const size_t length = cardsOfSuit(suit).size();
        const ePizzico pizzico = pizzicoOfSuit(suit);
        if (isExcluded[i] || length < bestLength ||
            (length == bestLength && bestSuit < NUM_SUITS &&
             pizzico >= bestPizzico)) {
            continue;
        }
        bestSuit = i;
        bestLength = length;
        bestPizzico = pizzico;
    }
    SDL_assert(bestSuit < NUM_SUITS);
    return static_cast<eSUIT>(bestSuit);
}

// The strongest card that is not asso, 2 or 3
CardSpec AlgPlayer::bestScartino(eSUIT suit) const {
    VCT_CARDSPEC vctCards = cardsOfSuit(suit);
    const CardSpec strongest = strongestCard(vctCards);
    vctCards.erase(std::remove_if(vctCards.begin(), vctCards.end(), isPizzico),
                   vctCards.end());
    return vctCards.empty() ? strongest : strongestCard(vctCards);
}

// First card of the giocata. It depends on the length of the suits
CardSpec AlgPlayer::chooseOpening() const {
    bool isExcluded[NUM_SUITS] = {};
    size_t vctLength[NUM_SUITS];
    for (int suit = 0; suit < NUM_SUITS; suit++) {
        vctLength[suit] = cardsOfSuit(static_cast<eSUIT>(suit)).size();
    }
    std::sort(vctLength, vctLength + NUM_SUITS);
    const size_t longest = vctLength[NUM_SUITS - 1];
    const size_t second = vctLength[NUM_SUITS - 2];
    eSUIT suit = longestSuit(isExcluded);

    if (longest > 4 || second == 4) {
        // Strong hand. An asso or a 2 alone is not played now
        const ePizzico pizzico = pizzicoOfSuit(suit);
        return pizzico == PIZZ_ASSO || pizzico == PIZZ_DUE
                   ? bestScartino(suit)
                   : strongestCard(cardsOfSuit(suit));
    }
    if (longest == 4) {
        return pizzicoOfSuit(suit) == PIZZ_VENTICINQUE
                   ? strongestCard(cardsOfSuit(suit))
                   : bestScartino(suit);
    }

    // Weak hand: a suit without the asso, if there is one
    const eSUIT initialSuit = suit;
    for (int i = 0; i < NUM_SUITS; i++) {
        const VCT_CARDSPEC vctSuit = cardsOfSuit(suit);
        if (std::none_of(vctSuit.begin(), vctSuit.end(), isAsso)) {
            return bestScartino(suit);
        }
        isExcluded[suit] = true;
        if (i < NUM_SUITS - 1) {
            suit = longestSuit(isExcluded);
        }
    }
    return bestScartino(initialSuit);
}

bool AlgPlayer::chooseNextCard(CardSpec& card) const {
    const VCT_CARDSPEC vctSuit =
        cardsOfSuit(_vctCardsOnTrick.front().GetSuit());
    if (_isBestCardAsked && !vctSuit.empty()) {
        card = strongestCard(vctSuit);
        return true;
    }
    if (isPartnerTaking()) {
        for (const CardSpec& myCard : admittedCards()) {
            if (isAsso(myCard)) {
                card = myCard;
                return true;
            }
        }
    }
    return false;
}

// True only if no opponent that still has to play can take the trick
bool AlgPlayer::isPartnerTaking() const {
    const int numPlayed = static_cast<int>(_vctCardsOnTrick.size());
    if (numPlayed < 2) {
        return false;
    }
    int winnerPos = 0;
    for (int i = 1; i < numPlayed; i++) {
        if (_vctCardsOnTrick[i].GetSuit() ==
                _vctCardsOnTrick[winnerPos].GetSuit() &&
            isWeaker(_vctCardsOnTrick[winnerPos], _vctCardsOnTrick[i])) {
            winnerPos = i;
        }
    }
    if (winnerPos != numPlayed - 2) {
        return false;
    }
    const Uint8 nextIx = (_myIndex + 1) % NUM_PLAYERS;
    return numPlayed == NUM_PLAYERS - 1 ||
           !_hiddenHands.CanBeat(nextIx, _vctCardsOnTrick[winnerPos]);
}

CardSpec AlgPlayer::searchBestCard() const {
    const Uint8 startIx = _vctCardsOnTrick.empty() ? _myIndex : _trickStartIx;
    AlgABSolver solver(MAX_POSITIONS_DEAL);
    VCT_MOVESCORE vctTotals;
    for (int i = 0; i < NUM_DEALS; i++) {
        VCT_CARDSPEC vctHands[NUM_PLAYERS];
        _hiddenHands.Deal(vctHands);
        vctHands[_myIndex] = _vctMyCards;

        StateAB state(startIx);
        for (Uint8 player = 0; player < NUM_PLAYERS; player++) {
            for (const CardSpec& card : vctHands[player]) {
                state.AddCardToHand(player, card);
            }
        }
        for (const CardSpec& card : _vctCardsOnTrick) {
            state.AddCardOnTrick(card);
        }

        VCT_MOVESCORE vctScores;
        solver.Solve(state, vctScores);
        if (vctTotals.empty()) {
            vctTotals = vctScores;
            continue;
        }
        // The admitted cards, and their order, are the same in every deal
        for (size_t k = 0; k < vctTotals.size(); k++) {
            vctTotals[k].score += vctScores[k].score;
        }
    }
    // With the same score, the weakest card
    size_t best = 0;
    for (size_t k = 1; k < vctTotals.size(); k++) {
        if (vctTotals[k].score > vctTotals[best].score) {
            best = k;
        }
    }
    return vctTotals[best].card;
}

eSayPlayer AlgPlayer::chooseBredaSignal(const CardSpec& cardToPlay) const {
    const VCT_CARDSPEC vctSameSuit = cardsOfSuit(cardToPlay.GetSuit());
    if (vctSameSuit.size() == 1) {
        return SP_VOLO;
    }
    if (vctSameSuit.size() == 2) {
        return SP_PUNTO_ANCORAUNA;
    }

    // The best card that stays in the hand, if it is a 3, a 2 or an asso
    int maxRank = 0;
    for (const CardSpec& card : vctSameSuit) {
        if (card != cardToPlay) {
            maxRank = std::max(maxRank, card.GetRank());
        }
    }
    switch (maxRank) {
        case RANK_TRE:
            return SP_HO_ILTRE;
        case RANK_DUE:
            return SP_HO_ILDUE;
        case RANK_ASSO:
            return SP_HO_ASSO;
        default:
            return SP_STRISCIO_NEHOTANTE;
    }
}

bool AlgPlayer::chooseSignal(const VCT_COMMANDS& vctAdmitted,
                             const CardSpec& cardToPlay,
                             eSayPlayer& eSay) const {
    if (_variant == VR_BREDA) {
        eSay = chooseBredaSignal(cardToPlay);
        return std::find(vctAdmitted.begin(), vctAdmitted.end(), eSay) !=
               vctAdmitted.end();
    }
    // The most important one comes first
    for (eSayPlayer admitted : vctAdmitted) {
        // Always offered to the first player, but it asks for the best card
        if (admitted == SP_BUSSO_LAMIGLIORE &&
            !SignalRules::IsLaMeglio(_vctMyCards, cardToPlay)) {
            continue;
        }
        eSay = admitted;
        return true;
    }
    return false;
}

void AlgPlayer::signal(const CardSpec& cardToPlay) {
    VCT_COMMANDS vctAdmitted;
    _p_CoreGame->GetAdmittedCommands(vctAdmitted, _myIndex, cardToPlay);
    eSayPlayer eSay = SP_VOLO;
    if (chooseSignal(vctAdmitted, cardToPlay, eSay)) {
        _p_CoreGame->Say(_myIndex, eSay, cardToPlay);
    }
}
