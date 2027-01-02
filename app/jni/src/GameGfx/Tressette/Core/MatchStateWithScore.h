#ifndef __MATCHSTATEWITHSCORE_H
#define __MATCHSTATEWITHSCORE_H

#include <SDL3/SDL.h>

#include <vector>

#include "AlgCoreInterface.h"
#include "CardSpec.h"
#include "TressetteCoreDef.h"

namespace tressette {

// points are the 11 points of the cards and of the last trick, without the
// good games. They are 0 if the giocata ends after the first trick (Romana)
struct GiocataInfo {
    int points[NUM_TEAMS];
    int goodGamePoints[NUM_TEAMS];
    Uint8 teamWinnerIx;
};
typedef std::vector<GiocataInfo> VCT_GIOCATAINFO;

struct CardPlayed {
    CardSpec cardSpec;
    Uint8 playerIx;
};
typedef std::vector<CardPlayed> VCT_CARDPLAYED;

class MatchStateWithScore : public I_MatchScore {
   public:
    MatchStateWithScore();
    virtual ~MatchStateWithScore();

    static Uint8 GetTeamOfPlayer(Uint8 playerIx) {
        return playerIx % NUM_TEAMS;
    }

    // The goal is an option of the user: it stays the same in the next matches
    void SetScoreGoal(int scoreGoal) { _scoreGoal = scoreGoal; }
    int GetScoreGoal() const { return _scoreGoal; }

    // As the goal
    void SetVariant(eVariant variant) { _variant = variant; }
    eVariant GetVariant() const { return _variant; }

    void MatchStart();
    void GiocataStart();
    void PlayerPlay(Uint8 playerIx, const CardSpec& cardSpec);
    // The caller has already checked that the declaration is admitted. The
    // points go to the team at the end of the giocata
    void DeclareGoodGame(Uint8 playerIx, eDeclGoodGame goodGame);
    // Assigns the trick. After the last one it also ends the giocata. In Romana
    // the good games can end giocata and match after the first one
    void ManoEnd();
    void SetTheWinnerBecauseAbandon(Uint8 teamIx);

    int GetCurrNumCardPlayed() const {
        return static_cast<int>(_vctCardPlayed.size());
    }
    // Cards of the current trick, in the order they were played
    const VCT_CARDPLAYED& GetCardsOnTrick() const { return _vctCardPlayed; }
    size_t GetNumGiocateInCurrMatch() const { return _vctGiocataInfo.size(); }
    bool GetGiocataInfo(size_t giocataIx, GiocataInfo& giocataInfo) const;

    //  I_MatchScore - begin
    bool IsGiocataEnd() { return _teamGiocataWinIx != NOT_VALID_INDEX; }
    bool IsMatchEnd() { return _teamMatchWinIx != NOT_VALID_INDEX; }
    Uint8 GetManoWinner() { return _playerManoWinIx; }
    Uint8 GetGiocataWinner() { return _teamGiocataWinIx; }
    Uint8 GetMatchWinner() { return _teamMatchWinIx; }
    int GetPointsPlayer(Uint8 playerIx) {
        SDL_assert(playerIx < NUM_PLAYERS);
        return _vctTeamPoints[GetTeamOfPlayer(playerIx)];
    }
    // Number of tricks already finished in the giocata
    int GetManoRound() { return _manoRound; }
    bool IsGameAbandoned() { return _isGameAbandoned; }
    // I_MatchScore - end

   private:
    void giocataEnd();
    void checkMatchEndWithGoodGames();
    void closeGiocata(Uint8 teamWinnerIx);
    Uint8 teamAtGoal(const int (&vctPoints)[NUM_TEAMS]) const;

   private:
    int _vctTeamPoints[NUM_TEAMS];
    VCT_CARDPLAYED _vctCardPlayed;
    VCT_CARDSPEC _vctCardTaken[NUM_TEAMS];
    VCT_GIOCATAINFO _vctGiocataInfo;
    GiocataInfo _currGiocataInfo;
    int _manoRound;
    int _scoreGoal;
    eVariant _variant;
    Uint8 _playerManoWinIx;
    Uint8 _teamGiocataWinIx;
    Uint8 _teamMatchWinIx;
    bool _isGameAbandoned;
};

}  // namespace tressette

#endif
