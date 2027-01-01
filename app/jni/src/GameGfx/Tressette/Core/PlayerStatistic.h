#ifndef _______PLAYER_STATISTIC_H
#define _______PLAYER_STATISTIC_H

#include <SDL3/SDL.h>

#include <iostream>

namespace tressette {

class PlayerStatistic {
   public:
    PlayerStatistic();
    void Clone(PlayerStatistic* pNew) const;
    void Reset();

   public:
    int _score;
    int _numHand;
    Uint8 _lastPlayedSuitIx;
    int _pointsHad;
};

inline std::ostream& operator<<(std::ostream& stream,
                                const PlayerStatistic& o) {
    stream << "---------------- new stat ------------------" << std::endl;
    stream << " punti totali = " << o._score << std::endl;
    stream << " num mani vinte = " << o._numHand << std::endl;
    stream << " punti avuti = " << o._pointsHad << std::endl;
    stream << std::endl;

    return stream;
}

typedef struct tag_MATCH_STATISTIC {
    int totMatchWons;
    int totMatchLose;
    int totPoints;
} MATCH_STATISTIC;

inline std::ostream& operator<<(std::ostream& stream,
                                const MATCH_STATISTIC& o) {
    stream << "---------------- new stat ------------------" << std::endl;
    stream << " partite vinte = " << o.totMatchWons << std::endl;
    stream << " partite perse = " << o.totMatchLose << std::endl;
    stream << " punti fatti = " << o.totPoints << std::endl;
    stream << std::endl;

    return stream;
}

}  // namespace tressette

#endif
