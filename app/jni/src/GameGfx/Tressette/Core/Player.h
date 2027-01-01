#ifndef __CPLAYER_H__
#define __CPLAYER_H__

#include <iostream>
#include <memory>

#include "AlgCoreInterface.h"
#include "TressetteCoreDef.h"

namespace tressette {

class GameActionReplayer;

// Copies share the same algorithm
class Player {
    typedef std::vector<std::shared_ptr<I_ALG_Player>> VCT_PALG;

   public:
    Player();
    void CleanUp();
    // With pAlg NULL the player creates and owns an AlgPlayer
    void Init(I_ALG_Player* pAlg, eTypeOfPLayer kind, LPCSTR name, Uint8 index);
    LPErrInApp InitFromActionPlayer(GameActionReplayer& replayer,
                                    Uint8 playerIx);
    void SetName(LPCSTR name) { _playerName = std::string(name); }
    std::string GetName() const { return _playerName; }
    void SetType(eTypeOfPLayer kind) { _kind = kind; }
    eTypeOfPLayer GetType() const { return _kind; }
    void SetLevel(eGameLevel level) { _level = level; }
    eGameLevel GetLevel() const { return _level; }
    void SetIndex(Uint8 index) { _index = index; }
    Uint8 GetIndex() const { return _index; }

    I_ALG_Player* GetAlg() { return _p_IAlgorithm; }

   private:
    std::string _playerName;
    eTypeOfPLayer _kind;
    Uint8 _index;
    I_ALG_Player* _p_IAlgorithm;
    VCT_PALG _vctAlgToDestroy;
    eGameLevel _level;
};

typedef std::vector<Player> VCT_PLAYER;

inline std::ostream& operator<<(std::ostream& stream, const Player& o) {
    stream << o.GetName() << std::endl;

    return stream;
}
}  // namespace tressette

#endif
