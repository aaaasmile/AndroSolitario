#ifndef TRESSETTE_ALG_AB_SOLVER_H
#define TRESSETTE_ALG_AB_SOLVER_H

#include <vector>

#include "StateAB.h"

namespace tressette {

struct MoveScore {
    CardSpec card;
    // Thirds won less thirds lost by the team of the player, from now on
    int score;
};
typedef std::vector<MoveScore> VCT_MOVESCORE;

// Alpha-beta search with the cards of all the players known. It looks one trick
// further at each step, until the positions are over. The limit is a number of
// positions and not a time, so the same position always has the same result.
class AlgABSolver {
   public:
    explicit AlgABSolver(int maxPositions);
    // A score for each admitted card, weakest card first
    void Solve(const StateAB& state, VCT_MOVESCORE& vctScores);
    int GetNumPositions() const { return _numPositions; }

   private:
    bool scoreMoves(const StateAB& state, int numTricks,
                    VCT_MOVESCORE& vctScores);
    int scoreAfterMove(const StateAB& state, int pos, int numTricks, int alpha,
                       int beta);
    int alphaBeta(const StateAB& state, int numTricks, int alpha, int beta);

   private:
    int _maxPositions;
    int _numPositions;
    bool _isLimited;
    bool _isInterrupted;
    bool _isHorizonReached;
};

}  // namespace tressette

#endif
