#ifndef _C_TRESSETTECORE_H_
#define _C_TRESSETTECORE_H_

#include <string>
#include <vector>

#include "AlgCoreInterface.h"
#include "ErrorInfo.h"
#include "GameActionRecorder.h"
#include "Giocata.h"
#include "Mano.h"
#include "MatchStateWithScore.h"
#include "Partita.h"
#include "PlayersOnTable.h"
#include "TressetteCoreDef.h"
#include "TressetteTraits.h"

namespace tressette {

class GameActionReplayer;
class Mazzo;

class TressetteCore : public I_CORE_Game {
   public:
    TressetteCore();
    virtual ~TressetteCore();

    void Init(PlayersOnTable* pPlayersOnTable, Mazzo* pMazzo);
    void SetRecordingLocation(const std::string& directory,
                              const std::string& gameName);
    void SetRandomSeed(int val);
    void SetGoodGamesEnabled(bool isEnabled) {
        _isGoodGamesEnabled = isEnabled;
    }
    // The matches take first player, goal and decks from the recording. The
    // replayer must live longer than the core
    void SetGameActionReplayer(GameActionReplayer& replayer) {
        _p_GameActionReplayer = &replayer;
    }
    LPErrInApp NewMatch();
    LPErrInApp NextAction(bool& hasAction);

    bool IsMatchOnGoing() const { return _partita.IsOngoing(); }
    MatchStateWithScore* GetMatchStateWithScoreInstance() {
        return &_matchStateWithScore;
    }
    PlayersOnTable* GetTable() { return _p_PlayersOnTable; }
    Player* GetPlayer(Uint8 playerIx);
    Player* GetPlayerInPlaying();
    // The card is in the hand and follows the suit. It does not check the turn
    bool IsCardAdmitted(Uint8 playerIx, const CardSpec& cardSpec) const;

    // Mano callbacks
    void Mano_End();
    LPErrInApp NtyWaitingPlayer_Toplay(Uint8 playerIx);
    void RecordEngineAction(const char* actionName, int parameter);

    // Giocata callbacks
    LPErrInApp Giocata_Start(Uint8 playerStartIx);
    void Giocata_End();
    void RecordGiocataAction(const char* actionName, int parameter);

    // Partita callbacks
    void PartitaStarted(Uint8 playerStartIx);
    void PartitaEnded();
    void RecordPartitaAction(const char* actionName, int playerIx);

    // interface I_CORE_Game - start
    virtual bool PlayCard(Uint8 playerIx, const CardSpec& cardSpec);
    virtual bool DeclareGoodGame(Uint8 playerIx, eDeclGoodGame goodGame,
                                 Uint8 suitIx);
    virtual bool Say(Uint8 playerIx, eSayPlayer eSay);
    virtual void GetAdmittedCommands(VCT_COMMANDS& vct_Commands,
                                     Uint8 playerIx);
    virtual void AbandonGame(Uint8 playerIx);
    // interface I_CORE_Game - end

   private:
    void removeCard(Uint8 playerIx, const CardSpec& cardSpec);
    LPErrInApp prepareDeck(Uint8 playerStartIx);
    void resetStates();
    void startMano(Uint8 playerIx);
    void startGiocata(Uint8 playerIx);
    std::string getOutcome();
    void finalizeRecording(const std::string& outcome);
    PartitaCb prepPartitaDelegator();
    GiocataCb prepGiocataDelegator();
    ManoCb prepManoDelegator();

   private:
    PlayersOnTable* _p_PlayersOnTable;
    Mazzo* _p_Mazzo;
    GameActionReplayer* _p_GameActionReplayer;
    bool _isGoodGamesEnabled;
    Partita _partita;
    Giocata _giocata;
    Mano _mano;
    MatchStateWithScore _matchStateWithScore;
    GameActionRecorder _gameActionRecorder;
    std::string _recordingDirectory;
    std::string _gameName;
    std::vector<I_ALG_Player*> _vctAlgPlayer;
    VCT_CARDSPEC _vctCardsInHand[NUM_PLAYERS];
    VCT_GOODGAMEDETAIL _vctDeclared[NUM_PLAYERS];
};

}  // namespace tressette

#endif
