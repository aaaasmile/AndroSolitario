#ifndef __PLAYERSONTABLE_H
#define __PLAYERSONTABLE_H

#include "Player.h"

namespace tressette {
class PlayersOnTable {
   public:
    PlayersOnTable();
    void AddPlayer(const Player& player);
    void CleanUp();
    void SetFirstOnMatch(Uint8 index);
    Uint8 GetFirstOnMatch() const { return _firstOnMatch; }
    void SetCurrentAndFirstOnTrick(Uint8 index);
    Uint8 GetFirstOnTrick() const { return _firstOnTrick; }
    void SetFirstOnGiocata(Uint8 index);
    Uint8 GetFirstOnGiocata() const { return _firstOnGiocata; }
    Player* GetPlayerToPlay();
    // Returns the current player, then moves the turn to the next one
    Player* SwitchToNextPlayer();
    Player* GetPlayerOnIndex(Uint8 index);
    Player* PeekNextPlayerToIx(Uint8 index);
    int CalcDistance(int playerIxFrom, int playerIxTo) const;
    void CalcCircleIndex(int* paPlayerDeck, size_t size) const;
    size_t GetNumOfPlayers() const { return _vctPlayers.size(); }

   private:
    VCT_PLAYER _vctPlayers;
    Uint8 _current;
    Uint8 _firstOnGiocata;
    Uint8 _firstOnTrick;
    Uint8 _firstOnMatch;
};

}  // namespace tressette

#endif
