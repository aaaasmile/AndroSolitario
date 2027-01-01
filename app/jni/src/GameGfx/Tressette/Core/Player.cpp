#include "Player.h"

#include "AlgPlayer.h"
#include "AlgPlayerAuto.h"
#include "GameActionReplayer.h"

using namespace tressette;

Player::Player() {
    _kind = PT_MACHINE;
    _index = NOT_VALID_INDEX;
    _p_IAlgorithm = NULL;
    _level = DUMMY;
}

void Player::CleanUp() {
    _vctAlgToDestroy.clear();
    _p_IAlgorithm = NULL;
}

void Player::Init(I_ALG_Player* pAlg, eTypeOfPLayer kind, LPCSTR name,
                  Uint8 index) {
    CleanUp();
    if (pAlg != NULL) {
        _p_IAlgorithm = pAlg;
    } else {
        std::shared_ptr<I_ALG_Player> algorithm(new AlgPlayer());
        _p_IAlgorithm = algorithm.get();
        _vctAlgToDestroy.push_back(algorithm);
    }

    _kind = kind;
    _playerName = std::string(name);
    _index = index;
    _level = STANDARD;
}

LPErrInApp Player::InitFromActionPlayer(GameActionReplayer& replayer,
                                        Uint8 playerIx) {
    std::string name;
    LPErrInApp error = replayer.GetPlayerName(playerIx, name);
    if (error != NULL) {
        return error;
    }
    std::shared_ptr<I_ALG_Player> algorithm(
        new AlgPlayerAuto(replayer, playerIx));
    Init(algorithm.get(), PT_AUTO, name.c_str(), playerIx);
    _vctAlgToDestroy.push_back(algorithm);
    return NULL;
}
