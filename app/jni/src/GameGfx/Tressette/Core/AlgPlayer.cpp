#include "AlgPlayer.h"

using namespace tressette;

AlgPlayer::AlgPlayer() {}

AlgPlayer::~AlgPlayer() {}

void AlgPlayer::ALG_SetCoreInterface(I_CORE_Game* pCore) {}

void AlgPlayer::ALG_SetPlayerIndex(Uint8 playerIx) {}

void AlgPlayer::ALG_SetOpponentIndex(Uint8 playerIx) {}

void AlgPlayer::ALG_SetAssociateIndex(Uint8 playerIx) {}

void AlgPlayer::ALG_NewMatch(int numPlayers) {}

void AlgPlayer::ALG_NewGiocata(const VCT_CARDSPEC& vctCards,
                               Uint8 playerStartIx) {}

void AlgPlayer::ALG_PlayerHasPlayed(Uint8 playerIx, const CardSpec& cardSpec) {}

void AlgPlayer::ALG_PLayerDeclareGoodGame(Uint8 playerIx,
                                          eDeclGoodGame goodGame,
                                          Uint8 suitIx) {}

void AlgPlayer::ALG_PlayerHasSaid(Uint8 playerIx, eSayPlayer eSay) {}

void AlgPlayer::ALG_ManoEnd(I_MatchScore* pScore) {}

void AlgPlayer::ALG_GiocataEnd(I_MatchScore* pScore) {}

void AlgPlayer::ALG_MatchEnd(I_MatchScore* pScore) {}

LPErrInApp AlgPlayer::ALG_HaveToPlay() { return NULL; }
