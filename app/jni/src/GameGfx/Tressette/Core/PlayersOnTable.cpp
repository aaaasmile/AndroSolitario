#include "PlayersOnTable.h"

using namespace tressette;

PlayersOnTable::PlayersOnTable() {
    _current = 0;
    _firstOnTrick = 0;
    _firstOnGiocata = 0;
    _firstOnMatch = 0;
}

void PlayersOnTable::SetCurrentAndFirstOnTrick(Uint8 index) {
    if (index < _vctPlayers.size()) {
        _current = index;
        _firstOnTrick = index;
    } else {
        SDL_assert(0);
    }
}

void PlayersOnTable::SetFirstOnGiocata(Uint8 index) {
    if (index < _vctPlayers.size()) {
        _firstOnGiocata = index;
        SetCurrentAndFirstOnTrick(index);
    } else {
        SDL_assert(0);
    }
}

void PlayersOnTable::SetFirstOnMatch(Uint8 index) {
    if (index < _vctPlayers.size()) {
        _firstOnMatch = index;
        SetFirstOnGiocata(index);
    } else {
        SDL_assert(0);
    }
}

void PlayersOnTable::AddPlayer(const Player& player) {
    _vctPlayers.push_back(player);
}

void PlayersOnTable::CleanUp() {
    for (Player& player : _vctPlayers) {
        player.CleanUp();
    }
}

Player* PlayersOnTable::GetPlayerToPlay() { return GetPlayerOnIndex(_current); }

Player* PlayersOnTable::SwitchToNextPlayer() {
    Player* pPlayer = GetPlayerOnIndex(_current);
    _current = (_current + 1) % _vctPlayers.size();
    return pPlayer;
}

Player* PlayersOnTable::GetPlayerOnIndex(Uint8 index) {
    SDL_assert(index < _vctPlayers.size());
    return &_vctPlayers[index];
}

Player* PlayersOnTable::PeekNextPlayerToIx(Uint8 index) {
    SDL_assert(index < _vctPlayers.size());
    return &_vctPlayers[(index + 1) % _vctPlayers.size()];
}

int PlayersOnTable::CalcDistance(int playerIxFrom, int playerIxTo) const {
    int numPlayers = static_cast<int>(_vctPlayers.size());
    SDL_assert(playerIxFrom >= 0 && playerIxFrom < numPlayers);
    SDL_assert(playerIxTo >= 0 && playerIxTo < numPlayers);
    return (playerIxTo - playerIxFrom + numPlayers) % numPlayers;
}

void PlayersOnTable::CalcCircleIndex(int* paPlayerDeck, size_t size) const {
    SDL_assert(paPlayerDeck);
    size_t numPlayers = _vctPlayers.size();
    SDL_assert(numPlayers <= size);
    for (size_t k = 0; k < numPlayers; k++) {
        paPlayerDeck[k] = static_cast<int>((_current + k) % numPlayers);
    }
}
