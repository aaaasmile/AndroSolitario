#include "AlgABSolver.h"

#include <algorithm>

using namespace tressette;

// More than all the thirds of a giocata
static const int MAX_SCORE = 99;

AlgABSolver::AlgABSolver(int maxPositions)
    : _maxPositions(maxPositions),
      _numPositions(0),
      _isLimited(false),
      _isInterrupted(false),
      _isHorizonReached(false) {}

void AlgABSolver::Solve(const StateAB& state, VCT_MOVESCORE& vctScores) {
    vctScores.clear();
    _numPositions = 0;
    _isInterrupted = false;
    for (int numTricks = 1; numTricks <= NUM_HANDS; numTricks++) {
        // The first step is small and always ends: there is always a result
        _isLimited = numTricks > 1;
        _isHorizonReached = false;
        VCT_MOVESCORE vctDeeper;
        if (!scoreMoves(state, numTricks, vctDeeper)) {
            return;
        }
        vctScores.swap(vctDeeper);
        if (!_isHorizonReached) {
            return;
        }
    }
}

bool AlgABSolver::scoreMoves(const StateAB& state, int numTricks,
                             VCT_MOVESCORE& vctScores) {
    MoveList moves;
    state.GenerateAdmitted(moves);
    for (int i = 0; i < moves.count; i++) {
        // The whole window: the caller adds the scores of several searches, so
        // it needs the exact score of each card
        const int score = scoreAfterMove(state, moves.vctPos[i], numTricks,
                                         -MAX_SCORE, MAX_SCORE);
        if (_isInterrupted) {
            return false;
        }
        vctScores.push_back({Hand::CardOfPos(moves.vctPos[i]), score});
    }
    return true;
}

int AlgABSolver::scoreAfterMove(const StateAB& state, int pos, int numTricks,
                                int alpha, int beta) {
    StateAB next = state;
    next.MakeMove(pos);
    if (next.IsTrickStart()) {
        numTricks--;
    }
    // The winner of a trick can be of the team that has just played
    if (next.GetTeamOnTurn() == state.GetTeamOnTurn()) {
        return alphaBeta(next, numTricks, alpha, beta);
    }
    return -alphaBeta(next, numTricks, -beta, -alpha);
}

int AlgABSolver::alphaBeta(const StateAB& state, int numTricks, int alpha,
                           int beta) {
    _numPositions++;
    if (_isLimited && _numPositions > _maxPositions) {
        _isInterrupted = true;
        return 0;
    }
    if (state.IsEnd()) {
        return state.Evaluate();
    }
    if (numTricks == 0) {
        _isHorizonReached = true;
        return state.Evaluate();
    }

    MoveList moves;
    state.GenerateMoves(moves);
    for (int i = 0; i < moves.count; i++) {
        const int score =
            scoreAfterMove(state, moves.vctPos[i], numTricks, alpha, beta);
        if (_isInterrupted) {
            return 0;
        }
        if (score >= beta) {
            return beta;
        }
        alpha = std::max(alpha, score);
    }
    return alpha;
}
