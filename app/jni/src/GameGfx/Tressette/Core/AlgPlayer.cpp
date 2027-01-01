#include "AlgPlayer.h"

#include <algorithm>

#include "AlgSupport.h"

using namespace tressette;

AlgPlayer::AlgPlayer() {
    _p_CoreGame = NULL;
    _myIndex = NOT_VALID_INDEX;
    _numTricksPlayed = 0;
}

AlgPlayer::~AlgPlayer() {}

void AlgPlayer::ALG_SetCoreInterface(I_CORE_Game* pCore) {
    _p_CoreGame = pCore;
}

void AlgPlayer::ALG_SetPlayerIndex(Uint8 playerIx) { _myIndex = playerIx; }

void AlgPlayer::ALG_SetOpponentIndex(Uint8 playerIx) {}

void AlgPlayer::ALG_SetAssociateIndex(Uint8 playerIx) {}

void AlgPlayer::ALG_NewMatch(int numPlayers) {}

void AlgPlayer::ALG_NewGiocata(const VCT_CARDSPEC& vctCards,
                               Uint8 playerStartIx) {
    _vctMyCards = vctCards;
    _vctCardsOnTrick.clear();
    _numTricksPlayed = 0;
}

void AlgPlayer::ALG_PlayerHasPlayed(Uint8 playerIx, const CardSpec& cardSpec) {
    _vctCardsOnTrick.push_back(cardSpec);
    if (playerIx == _myIndex) {
        _vctMyCards.erase(
            std::remove(_vctMyCards.begin(), _vctMyCards.end(), cardSpec),
            _vctMyCards.end());
    }
}

void AlgPlayer::ALG_PLayerDeclareGoodGame(Uint8 playerIx,
                                          eDeclGoodGame goodGame,
                                          Uint8 suitIx) {}

void AlgPlayer::ALG_PlayerHasSaid(Uint8 playerIx, eSayPlayer eSay) {}

void AlgPlayer::ALG_ManoEnd(I_MatchScore* pScore) {
    _vctCardsOnTrick.clear();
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
    const CardSpec cardToPlay = chooseRandomCard();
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

void AlgPlayer::declareGoodGames() {
    VCT_GOODGAMEDETAIL vctGoodGames;
    AlgSupport::GetAvailbDeclGoodGames(_vctMyCards, vctGoodGames);
    for (const GoodGameDetail& detail : vctGoodGames) {
        // Refused when the good games are disabled: the player goes on
        _p_CoreGame->DeclareGoodGame(_myIndex, detail.goodGame, detail.suitIx);
    }
}

CardSpec AlgPlayer::chooseRandomCard() const {
    VCT_CARDSPEC vctAdmitted;
    if (!_vctCardsOnTrick.empty()) {
        vctAdmitted = cardsOfSuit(_vctCardsOnTrick.front().GetSuit());
    }
    if (vctAdmitted.empty()) {
        vctAdmitted = _vctMyCards;
    }
    return vctAdmitted[SDL_rand(static_cast<Sint32>(vctAdmitted.size()))];
}

eSayPlayer AlgPlayer::chooseSignal(const CardSpec& cardToPlay) const {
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
        case 13:
            return SP_HO_ILTRE;
        case 12:
            return SP_HO_ILDUE;
        case 11:
            return SP_HO_ASSO;
        default:
            return SP_STRISCIO_NEHOTANTE;
    }
}

void AlgPlayer::signal(const CardSpec& cardToPlay) {
    VCT_COMMANDS vctAdmitted;
    _p_CoreGame->GetAdmittedCommands(vctAdmitted, _myIndex);
    const eSayPlayer eSay = chooseSignal(cardToPlay);
    if (std::find(vctAdmitted.begin(), vctAdmitted.end(), eSay) !=
        vctAdmitted.end()) {
        _p_CoreGame->Say(_myIndex, eSay);
    }
}
