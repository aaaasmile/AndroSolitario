#include "Mazzo.h"

#include <algorithm>
#include <random>

using namespace tressette;

Mazzo::Mazzo() { _rndSeed = 0; }

void Mazzo::Init() {
    _vctCardIndex.clear();
    for (Uint8 i = 0; i < NUM_CARDS; i++) {
        _vctCardIndex.push_back(i);
    }
}

void Mazzo::SetIndexRaw(int index, Uint8 val) {
    if (index >= 0 && index < static_cast<int>(_vctCardIndex.size())) {
        _vctCardIndex[index] = val;
    }
}

LPErrInApp Mazzo::SetCardIndexOrder(const std::vector<Uint8>& cardIndices) {
    if (cardIndices.size() != NUM_CARDS) {
        char errorMessage[128];
        snprintf(errorMessage, sizeof(errorMessage),
                 "Replay deck size %d does not match %d",
                 static_cast<int>(cardIndices.size()),
                 static_cast<int>(NUM_CARDS));
        return ERR_UTIL::ErrorCreate(errorMessage);
    }

    std::vector<bool> seen(NUM_CARDS, false);
    for (Uint8 cardIndex : cardIndices) {
        if (cardIndex >= NUM_CARDS || seen[cardIndex]) {
            char errorMessage[128];
            snprintf(errorMessage, sizeof(errorMessage),
                     "Invalid card index %d in replay deck",
                     static_cast<int>(cardIndex));
            return ERR_UTIL::ErrorCreate(errorMessage);
        }
        seen[cardIndex] = true;
    }

    _vctCardIndex = cardIndices;
    return NULL;
}

void Mazzo::SetRandomSeed(int val) {
    _rndSeed = val;
    SDL_srand(_rndSeed);
}

bool Mazzo::Shuffle() {
    if (_rndSeed == 0) {
        std::random_device rd;
        std::mt19937 g(rd());
        std::shuffle(_vctCardIndex.begin(), _vctCardIndex.end(), g);
    } else {
        TRACE_DEBUG("[Mazzo] Shuffle with predef seed %d\n", _rndSeed);
        std::mt19937 g(_rndSeed);
        std::shuffle(_vctCardIndex.begin(), _vctCardIndex.end(), g);
        _rndSeed += 1;
    }

    return true;
}

bool Mazzo::PickNextCard(CardSpec* pCardPicked) {
    SDL_assert(pCardPicked);
    if (_vctCardIndex.empty()) {
        return false;
    }
    pCardPicked->SetCardIndex(_vctCardIndex.back());
    _vctCardIndex.pop_back();
    return true;
}
