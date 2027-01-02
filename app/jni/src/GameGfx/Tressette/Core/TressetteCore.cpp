#include "TressetteCore.h"

#include <algorithm>

#include "AlgSupport.h"
#include "GameActionReplayer.h"
#include "Mazzo.h"
#include "SignalRules.h"

using namespace tressette;

TressetteCore::TressetteCore() {
    _p_PlayersOnTable = NULL;
    _p_Mazzo = NULL;
    _p_GameActionReplayer = NULL;
    _isGoodGamesEnabled = true;
    _isCardBound = false;
}

TressetteCore::~TressetteCore() {}

// trait Partita - start
static void fncBind_PartitaStarted(void* self, Uint8 playerStartIx) {
    ((TressetteCore*)self)->PartitaStarted(playerStartIx);
}
static void fncBind_PartitaEnded(void* self) {
    ((TressetteCore*)self)->PartitaEnded();
}
static void fncBind_PartitaActionExecuted(void* self, const char* actionName,
                                          int playerIx) {
    ((TressetteCore*)self)->RecordPartitaAction(actionName, playerIx);
}

PartitaCb TressetteCore::prepPartitaDelegator() {
    // static because Partita keeps the pointer to the table
    static const VPartitaCb tc = {fncBind_PartitaStarted, fncBind_PartitaEnded,
                                  fncBind_PartitaActionExecuted};
    return PartitaCb{&tc, this};
}
// trait Partita - end

// trait Giocata - start
static LPErrInApp fncBind_GiocataStarted(void* self, Uint8 playerStartIx) {
    return ((TressetteCore*)self)->Giocata_Start(playerStartIx);
}
static void fncBind_GiocataEndedWinner(void* self, Uint8) {
    ((TressetteCore*)self)->Giocata_End();
}
static void fncBind_GiocataActionExecuted(void* self, const char* actionName,
                                          int parameter) {
    ((TressetteCore*)self)->RecordGiocataAction(actionName, parameter);
}

GiocataCb TressetteCore::prepGiocataDelegator() {
    static const VGiocataCb tc = {fncBind_GiocataStarted,
                                  fncBind_GiocataEndedWinner,
                                  fncBind_GiocataActionExecuted};
    return GiocataCb{&tc, this};
}
// trait Giocata - end

// trait Mano - start
static void fncBind_ManoEnd(void* self) { ((TressetteCore*)self)->Mano_End(); }
static LPErrInApp fncBind_NtyWaitingPlayer_Toplay(void* self, Uint8 playerIx) {
    return ((TressetteCore*)self)->NtyWaitingPlayer_Toplay(playerIx);
}
static void fncBind_ManoActionExecuted(void* self, const char* actionName,
                                       int parameter) {
    ((TressetteCore*)self)->RecordEngineAction(actionName, parameter);
}

ManoCb TressetteCore::prepManoDelegator() {
    static const VManoCb tc = {fncBind_ManoEnd, fncBind_NtyWaitingPlayer_Toplay,
                               fncBind_ManoActionExecuted};
    return ManoCb{&tc, this};
}
// trait Mano - end

void TressetteCore::Init(PlayersOnTable* pPlayersOnTable, Mazzo* pMazzo) {
    SDL_assert(pPlayersOnTable);
    SDL_assert(pMazzo);
    _p_PlayersOnTable = pPlayersOnTable;
    _p_Mazzo = pMazzo;
    _vctAlgPlayer.clear();
    resetStates();

    PartitaCb partitaCb = prepPartitaDelegator();
    _partita.SetPartitaCB(partitaCb);
    GiocataCb giocataCb = prepGiocataDelegator();
    _giocata.SetGiocataCB(giocataCb);
    ManoCb manoCb = prepManoDelegator();
    _mano.SetManoCB(manoCb);

    if (_recordingDirectory.empty() || _gameName.empty()) {
        TRACE_DEBUG("[TressetteCore] Recording location is not configured\n");
        return;
    }
    LPErrInApp error = _gameActionRecorder.Initialize(
        *_p_PlayersOnTable, _recordingDirectory, _gameName);
    if (error != NULL) {
        TRACE("[TressetteCore] Unable to initialize the recording: %s\n",
              error->ErrorText.c_str());
    }
}

void TressetteCore::SetRecordingLocation(const std::string& directory,
                                         const std::string& gameName) {
    _recordingDirectory = directory;
    _gameName = gameName;
}

void TressetteCore::SetRandomSeed(int val) { _p_Mazzo->SetRandomSeed(val); }

Player* TressetteCore::GetPlayer(Uint8 playerIx) {
    return _p_PlayersOnTable->GetPlayerOnIndex(playerIx);
}

Player* TressetteCore::GetPlayerInPlaying() {
    return _p_PlayersOnTable->GetPlayerToPlay();
}

void TressetteCore::resetStates() {
    _partita.Reset();
    _giocata.Reset();
    _mano.Reset();
    _isCardBound = false;
}

LPErrInApp TressetteCore::NewMatch() {
    if (_p_PlayersOnTable == NULL || _p_Mazzo == NULL) {
        return ERR_UTIL::ErrorCreate("TressetteCore is not initialized");
    }
    if (_partita.IsOngoing()) {
        return ERR_UTIL::ErrorCreate("A match is already ongoing");
    }
    const int numPlayers =
        static_cast<int>(_p_PlayersOnTable->GetNumOfPlayers());
    if (numPlayers != NUM_PLAYERS) {
        return ERR_UTIL::ErrorCreate("Number of players is not correct %d",
                                     numPlayers);
    }

    GameActionReplayer::MatchData matchData = {NOT_VALID_INDEX, 0, VR_BREDA};
    if (_p_GameActionReplayer != NULL) {
        LPErrInApp error = _p_GameActionReplayer->GetMatchData(matchData);
        if (error != NULL) {
            return error;
        }
        SetVariant(matchData.variant);
    }

    _vctAlgPlayer.clear();
    for (Uint8 i = 0; i < NUM_PLAYERS; i++) {
        Player* pPlayer = GetPlayer(i);
        I_ALG_Player* pAlg = pPlayer->GetAlg();
        if (pAlg == NULL || pPlayer->GetIndex() != i) {
            return ERR_UTIL::ErrorCreate("Player %d is not correct", i);
        }
        pAlg->ALG_SetPlayerIndex(i);
        pAlg->ALG_SetCoreInterface(this);
        pAlg->ALG_SetOpponentIndex((i + 1) % NUM_PLAYERS);
        pAlg->ALG_SetOpponentIndex((i + 3) % NUM_PLAYERS);
        pAlg->ALG_SetAssociateIndex((i + 2) % NUM_PLAYERS);
        pAlg->ALG_SetLevel(pPlayer->GetLevel());
        pAlg->ALG_SetVariant(GetVariant());
        _vctAlgPlayer.push_back(pAlg);
    }

    resetStates();
    _mano.Init(NUM_PLAYERS);
    _matchStateWithScore.MatchStart();

    Uint8 playerStartIx = matchData.playerStartIx;
    if (_p_GameActionReplayer != NULL) {
        _matchStateWithScore.SetScoreGoal(matchData.scoreGoal);
    } else {
        playerStartIx = static_cast<Uint8>(SDL_rand(NUM_PLAYERS));
    }
    _p_PlayersOnTable->SetFirstOnMatch(playerStartIx);
    return _partita.NewPartita(playerStartIx);
}

LPErrInApp TressetteCore::NextAction(bool& hasAction) {
    hasAction = false;
    bool isManoAction = false;
    LPErrInApp error = _mano.NextAction(isManoAction);
    if (error != NULL) {
        return error;
    }
    bool isGiocataAction = false;
    error = _giocata.NextAction(isGiocataAction);
    if (error != NULL) {
        return error;
    }
    bool isPartitaAction = false;
    if (!isGiocataAction) {
        // Giocata_End queues the end of the match: it runs in the next call, so
        // ALG_GiocataEnd and ALG_MatchEnd do not arrive together
        error = _partita.NextAction(isPartitaAction);
        if (error != NULL) {
            return error;
        }
    }

    hasAction = isManoAction || isGiocataAction || isPartitaAction;
    return NULL;
}

// Partita callbacks - start
void TressetteCore::PartitaStarted(Uint8 playerStartIx) {
    TRACE_DEBUG("[TressetteCore] PartitaStarted, player %d\n", playerStartIx);
    invjson::Value::Object details;
    details["Player"] = invjson::Value(static_cast<int>(playerStartIx));
    details["ScoreGoal"] = invjson::Value(_matchStateWithScore.GetScoreGoal());
    details["Variant"] = invjson::Value(static_cast<int>(GetVariant()));
    _gameActionRecorder.RecordAction("Engine", "MatchStarted", details);

    for (I_ALG_Player* pAlg : _vctAlgPlayer) {
        pAlg->ALG_NewMatch(NUM_PLAYERS);
    }
    startGiocata(playerStartIx);
}

void TressetteCore::PartitaEnded() {
    TRACE_DEBUG("[TressetteCore] PartitaEnded, winner team %d\n",
                _matchStateWithScore.GetMatchWinner());
    finalizeRecording(getOutcome());
    for (I_ALG_Player* pAlg : _vctAlgPlayer) {
        pAlg->ALG_MatchEnd(&_matchStateWithScore);
    }
}

void TressetteCore::RecordPartitaAction(const char* actionName, int playerIx) {
    invjson::Value::Object details;
    if (playerIx != NOT_VALID_INDEX) {
        details["Player"] = invjson::Value(playerIx);
    }
    _gameActionRecorder.RecordAction("Partita", actionName, details);
}
// Partita callbacks - end

// A player can abandon the match inside a notification: after it nothing new
// must be queued
void TressetteCore::startGiocata(Uint8 playerIx) {
    if (!_partita.IsOngoing()) {
        return;
    }
    LPErrInApp error = _giocata.NewGiocata(playerIx);
    SDL_assert(error == NULL);
    if (error != NULL) {
        TRACE("[TressetteCore] %s\n", error->ErrorText.c_str());
    }
}

void TressetteCore::startMano(Uint8 playerIx) {
    if (!_partita.IsOngoing()) {
        return;
    }
    _p_PlayersOnTable->SetCurrentAndFirstOnTrick(playerIx);
    LPErrInApp error = _mano.NewMano(playerIx);
    SDL_assert(error == NULL);
    if (error != NULL) {
        TRACE("[TressetteCore] %s\n", error->ErrorText.c_str());
    }
}

// Giocata callbacks - start
LPErrInApp TressetteCore::prepareDeck(Uint8 playerStartIx) {
    _p_Mazzo->Reset();
    if (_p_GameActionReplayer == NULL) {
        _p_Mazzo->Shuffle();
        return NULL;
    }
    GameActionReplayer::GiocataData giocataData;
    LPErrInApp error = _p_GameActionReplayer->GetNextGiocataData(giocataData);
    if (error != NULL) {
        return error;
    }
    if (giocataData.playerStartIx != playerStartIx) {
        return ERR_UTIL::ErrorCreate(
            "The recorded giocata does not start with player %d",
            playerStartIx);
    }
    return _p_Mazzo->SetCardIndexOrder(giocataData.deckOrder);
}

LPErrInApp TressetteCore::Giocata_Start(Uint8 playerStartIx) {
    TRACE_DEBUG("[TressetteCore] Giocata_Start, player %d\n", playerStartIx);
    LPErrInApp error = prepareDeck(playerStartIx);
    if (error != NULL) {
        return error;
    }
    error =
        _gameActionRecorder.RecordGiocataDeck(_p_Mazzo->GetCardIndexOrder());
    if (error != NULL) {
        TRACE("[TressetteCore] Unable to write the recording: %s\n",
              error->ErrorText.c_str());
    }

    _p_PlayersOnTable->SetFirstOnGiocata(playerStartIx);
    _matchStateWithScore.GiocataStart();

    for (int i = 0; i < NUM_PLAYERS; i++) {
        const int playerIx = (playerStartIx + i) % NUM_PLAYERS;
        VCT_CARDSPEC& vctCards = _vctCardsInHand[playerIx];
        vctCards.clear();
        _vctDeclared[playerIx].clear();
        _vctSaid[playerIx].clear();

        invjson::Value dealtCards = invjson::Value::MakeArray();
        CardSpec card;
        while (vctCards.size() < NUM_CARDS_HAND &&
               _p_Mazzo->PickNextCard(&card)) {
            vctCards.push_back(card);
            dealtCards.PushBack(invjson::Value(card.GetCardIndex()));
        }
        SDL_assert(vctCards.size() == NUM_CARDS_HAND);

        invjson::Value::Object details;
        details["Player"] = invjson::Value(playerIx);
        details["Cards"] = dealtCards;
        _gameActionRecorder.RecordAction("Engine", "Deal", details);
    }

    for (Uint8 i = 0; i < NUM_PLAYERS; i++) {
        _vctAlgPlayer[i]->ALG_NewGiocata(_vctCardsInHand[i], playerStartIx);
    }
    startMano(playerStartIx);
    return NULL;
}

void TressetteCore::Giocata_End() {
    TRACE_DEBUG("[TressetteCore] Giocata_End, %s\n", getOutcome().c_str());
    for (I_ALG_Player* pAlg : _vctAlgPlayer) {
        pAlg->ALG_GiocataEnd(&_matchStateWithScore);
    }
    _mano.Reset();

    if (_matchStateWithScore.IsMatchEnd()) {
        if (_partita.IsOngoing()) {
            _partita.PartitaEnd();
        }
        return;
    }
    const Uint8 prevFirstIx = _p_PlayersOnTable->GetFirstOnGiocata();
    startGiocata(
        _p_PlayersOnTable->PeekNextPlayerToIx(prevFirstIx)->GetIndex());
}

void TressetteCore::RecordGiocataAction(const char* actionName, int parameter) {
    invjson::Value::Object details;
    if (parameter != NOT_VALID_INDEX) {
        const bool isStart = std::string(actionName) == "Started";
        details[isStart ? "Player" : "Team"] = invjson::Value(parameter);
    }
    _gameActionRecorder.RecordAction("Giocata", actionName, details);
}
// Giocata callbacks - end

// Mano callbacks - start
LPErrInApp TressetteCore::NtyWaitingPlayer_Toplay(Uint8 playerIx) {
    SDL_assert(playerIx == GetPlayerInPlaying()->GetIndex());
    return _vctAlgPlayer[playerIx]->ALG_HaveToPlay();
}

void TressetteCore::Mano_End() {
    _matchStateWithScore.ManoEnd();
    TRACE_DEBUG("[TressetteCore] Mano winner is player %d\n",
                _matchStateWithScore.GetManoWinner());

    if (_matchStateWithScore.IsGiocataEnd()) {
        _giocata.PlayerGiocataWins(_matchStateWithScore.GetGiocataWinner());
    } else {
        startMano(_matchStateWithScore.GetManoWinner());
    }
    for (I_ALG_Player* pAlg : _vctAlgPlayer) {
        pAlg->ALG_ManoEnd(&_matchStateWithScore);
    }
}

void TressetteCore::RecordEngineAction(const char* actionName, int parameter) {
    invjson::Value::Object details;
    if (parameter != NOT_VALID_INDEX) {
        details["Parameter"] = invjson::Value(parameter);
    }
    _gameActionRecorder.RecordAction("Engine", actionName, details);
}
// Mano callbacks - end

bool TressetteCore::IsCardAdmitted(Uint8 playerIx,
                                   const CardSpec& cardSpec) const {
    const VCT_CARDSPEC& vctCards = _vctCardsInHand[playerIx];
    if (std::find(vctCards.begin(), vctCards.end(), cardSpec) ==
        vctCards.end()) {
        return false;
    }
    const VCT_CARDPLAYED& vctOnTrick = _matchStateWithScore.GetCardsOnTrick();
    if (vctOnTrick.empty()) {
        return true;
    }
    const eSUIT suitToFollow = vctOnTrick.front().cardSpec.GetSuit();
    if (cardSpec.GetSuit() == suitToFollow) {
        return true;
    }
    return std::none_of(vctCards.begin(), vctCards.end(),
                        [suitToFollow](const CardSpec& card) {
                            return card.GetSuit() == suitToFollow;
                        });
}

void TressetteCore::removeCard(Uint8 playerIx, const CardSpec& cardSpec) {
    VCT_CARDSPEC& vctCards = _vctCardsInHand[playerIx];
    vctCards.erase(std::remove(vctCards.begin(), vctCards.end(), cardSpec),
                   vctCards.end());
}

// interface I_CORE_Game - start
bool TressetteCore::PlayCard(Uint8 playerIx, const CardSpec& cardSpec) {
    // A copy: the caller can pass a card of its hand, that changes with the
    // notification
    const CardSpec cardPlayed = cardSpec;
    TRACE_DEBUG("[TressetteCore] PlayCard, player %d, card: %s\n", playerIx,
                cardPlayed.GetName().c_str());
    if (!_mano.IsOnTurn(playerIx) || !IsCardAdmitted(playerIx, cardPlayed) ||
        (_isCardBound && _cardBound != cardPlayed) ||
        !_mano.Player_PlayACard(playerIx)) {
        return false;
    }

    _isCardBound = false;
    _p_PlayersOnTable->SwitchToNextPlayer();
    _matchStateWithScore.PlayerPlay(playerIx, cardPlayed);
    removeCard(playerIx, cardPlayed);

    invjson::Value::Object details;
    details["Player"] = invjson::Value(static_cast<int>(playerIx));
    details["Card"] = invjson::Value(cardPlayed.GetCardIndex());
    details["CardName"] = invjson::Value(cardPlayed.GetName());
    _gameActionRecorder.RecordAction("Player", "PlayCard", details);

    for (I_ALG_Player* pAlg : _vctAlgPlayer) {
        pAlg->ALG_PlayerHasPlayed(playerIx, cardPlayed);
    }
    return true;
}

bool TressetteCore::DeclareGoodGame(Uint8 playerIx, eDeclGoodGame goodGame,
                                    Uint8 suitIx) {
    TRACE_DEBUG("[TressetteCore] DeclareGoodGame, player %d: %s, suit %d\n",
                playerIx, GeteDeclGoodGameToString(goodGame), suitIx);
    if (!_isGoodGamesEnabled || !_mano.IsOnTurn(playerIx) ||
        _matchStateWithScore.GetManoRound() != 0) {
        return false;
    }

    const GoodGameDetail detail = {goodGame, suitIx};
    VCT_GOODGAMEDETAIL vctInHand;
    AlgSupport::GetAvailbDeclGoodGames(_vctCardsInHand[playerIx], vctInHand);
    VCT_GOODGAMEDETAIL& vctDeclared = _vctDeclared[playerIx];
    if (std::find(vctInHand.begin(), vctInHand.end(), detail) ==
            vctInHand.end() ||
        std::find(vctDeclared.begin(), vctDeclared.end(), detail) !=
            vctDeclared.end()) {
        return false;
    }
    vctDeclared.push_back(detail);
    _matchStateWithScore.DeclareGoodGame(playerIx, goodGame);

    invjson::Value::Object details;
    details["Player"] = invjson::Value(static_cast<int>(playerIx));
    details["GoodGame"] = invjson::Value(static_cast<int>(goodGame));
    details["GoodGameName"] =
        invjson::Value(GeteDeclGoodGameToString(goodGame));
    details["Suit"] = invjson::Value(static_cast<int>(suitIx));
    _gameActionRecorder.RecordAction("Player", "DeclareGoodGame", details);

    for (I_ALG_Player* pAlg : _vctAlgPlayer) {
        pAlg->ALG_PLayerDeclareGoodGame(playerIx, goodGame, suitIx);
    }
    return true;
}

// Only Romana has this rule
bool TressetteCore::isSignalRepeated(Uint8 playerIx, eSayPlayer eSay,
                                     const CardSpec& cardToPlay) const {
    if (GetVariant() != VR_ROMANA) {
        return false;
    }
    const Uint8 suitIx = SignalRules::GetSuitIxOfSignal(eSay, cardToPlay);
    for (const SignalSaid& said : _vctSaid[playerIx]) {
        if (said.eSay == eSay && said.suitIx == suitIx) {
            return true;
        }
    }
    return false;
}

void TressetteCore::GetAdmittedCommands(VCT_COMMANDS& vct_Commands,
                                        Uint8 playerIx,
                                        const CardSpec& cardToPlay) {
    vct_Commands.clear();
    // In the last trick a signal is useless
    if (!_mano.IsSayAdmitted(playerIx) ||
        _matchStateWithScore.GetManoRound() >= NUM_HANDS - 1 ||
        !IsCardAdmitted(playerIx, cardToPlay)) {
        return;
    }
    const VCT_CARDPLAYED& vctOnTrick = _matchStateWithScore.GetCardsOnTrick();
    const CardSpec* pFirstCard =
        vctOnTrick.empty() ? NULL : &vctOnTrick.front().cardSpec;
    VCT_COMMANDS vctSignals;
    SignalRules::GetSignals(GetVariant(), _vctCardsInHand[playerIx], cardToPlay,
                            pFirstCard, vctSignals);
    for (eSayPlayer eSay : vctSignals) {
        if (!isSignalRepeated(playerIx, eSay, cardToPlay)) {
            vct_Commands.push_back(eSay);
        }
    }
}

bool TressetteCore::Say(Uint8 playerIx, eSayPlayer eSay,
                        const CardSpec& cardToPlay) {
    TRACE_DEBUG("[TressetteCore] Say, player %d: %s, card: %s\n", playerIx,
                GeteSayPlayerToString(eSay), cardToPlay.GetName().c_str());
    VCT_COMMANDS vctAdmitted;
    GetAdmittedCommands(vctAdmitted, playerIx, cardToPlay);
    if (std::find(vctAdmitted.begin(), vctAdmitted.end(), eSay) ==
            vctAdmitted.end() ||
        !_mano.Player_Say(playerIx)) {
        return false;
    }
    _isCardBound = true;
    _cardBound = cardToPlay;
    _vctSaid[playerIx].push_back(
        {eSay, SignalRules::GetSuitIxOfSignal(eSay, cardToPlay)});

    invjson::Value::Object details;
    details["Player"] = invjson::Value(static_cast<int>(playerIx));
    details["Say"] = invjson::Value(static_cast<int>(eSay));
    details["SayWhat"] = invjson::Value(GeteSayPlayerToString(eSay));
    _gameActionRecorder.RecordAction("Player", "Say", details);

    for (I_ALG_Player* pAlg : _vctAlgPlayer) {
        pAlg->ALG_PlayerHasSaid(playerIx, eSay);
    }
    return true;
}

void TressetteCore::AbandonGame(Uint8 playerIx) {
    TRACE_DEBUG("[TressetteCore] AbandonGame, player %d\n", playerIx);
    if (!_partita.IsOngoing() || _matchStateWithScore.IsMatchEnd()) {
        return;
    }
    const Uint8 teamWinnerIx =
        MatchStateWithScore::GetTeamOfPlayer(playerIx + 1);
    _matchStateWithScore.SetTheWinnerBecauseAbandon(teamWinnerIx);
    resetStates();

    invjson::Value::Object details;
    details["Player"] = invjson::Value(static_cast<int>(playerIx));
    details["WinnerTeam"] = invjson::Value(static_cast<int>(teamWinnerIx));
    _gameActionRecorder.RecordAction("Player", "Abandon", details);
    finalizeRecording("Abandoned");

    for (I_ALG_Player* pAlg : _vctAlgPlayer) {
        pAlg->ALG_MatchEnd(&_matchStateWithScore);
    }
}
// interface I_CORE_Game - end

std::string TressetteCore::getOutcome() {
    return GetPlayer(PLAYER1)->GetName() + " and " +
           GetPlayer(PLAYER3)->GetName() + " - " +
           GetPlayer(PLAYER2)->GetName() + " and " +
           GetPlayer(PLAYER4)->GetName() + " " +
           std::to_string(_matchStateWithScore.GetPointsPlayer(PLAYER1)) + ":" +
           std::to_string(_matchStateWithScore.GetPointsPlayer(PLAYER2));
}

void TressetteCore::finalizeRecording(const std::string& outcome) {
    if (!_gameActionRecorder.IsInitialized()) {
        return;
    }
    LPErrInApp error = _gameActionRecorder.Finalize(outcome);
    if (error != NULL) {
        TRACE("[TressetteCore] Unable to finalize the recording: %s\n",
              error->ErrorText.c_str());
    }
}
