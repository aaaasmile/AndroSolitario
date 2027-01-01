# Tressette: Port to SDL3 (Plan)

## Goal

Add Tressette to this repository as a third game, next to Solitario and Invido. The game exists in SDL2 in `D:\Projects\github\carte\tressettecpp\src`. The port takes the rules and algorithms from there and the structure from `app/jni/src/GameGfx/Invido`.

**First goal: `testSimpleMatch` plays a complete match between four computer players.** It is reached at the end of phase 4, without graphics.

The full conventions (types, errors, what is excluded) are in the skill [tressette-cpp-sdl3](../../skills/tressette-cpp-sdl3/SKILL.md). The naming rules are also below. Build notes: [passaggi_tressette.md](../../../passaggi_tressette.md).

## Decisions

| Subject | Decision |
| --- | --- |
| Pointer names | as in Invido: `_p_CoreGame` |
| `AlgSupport` | part of `Core` |
| Signals between partners | included, with command buttons as in Invido, no popup menu and no response |
| Goal of the match | 33 points by default, the user can change it in the options |
| Test program | `TressetteTests.exe` |
| First version | 3.0.0 |

## Conversion rules

- **Files and classes**: remove the `c` prefix (`cPlayersOnTable` becomes `PlayersOnTable`). If Invido has a file with the same role, use the Invido name (see the mapping below).
- **Comments**: remove all the comments of the SDL2 version.
- **Class members**: remove `m_` and the type letters after it.

| Kind | Rule | SDL2 | SDL3 |
| --- | --- | --- | --- |
| Value | `_name` | `m_lNumPlayers` | `_numPlayers` |
| Enum | `_name` | `m_eManoState` | `_manoState` |
| Bool | `_isName` when it reads better | `m_bGameAbandoned` | `_isGameAbandoned` |
| Pointer | `_p_Name`, uppercase after `_p_` | `m_pCoreEngine` | `_p_CoreEngine` |
| `std::vector` or fixed array | `_vctName` | `m_vctCards` | `_vctCards` |
| `std::deque`, `std::map` | `_deqName`, `_mapName` | `m_deqNextAction` | `_deqNextAction` |

## Target structure

```
app/jni/src/GameGfx/Tressette/
  Core/   AlgCoreInterface.h  AlgPlayer  AlgPlayerAuto  AlgSupport  CardSpec
          GameActionRecorder  GameActionReplayer  Giocata  Mano
          HiddenHands  MatchStateWithScore  Mazzo  Partita  Player
          PlayersOnTable  PlayerStatistic  SearchAlpha/  TressetteCore  TressetteCoreDef.h
          TressetteTraits.h
  Gfx/    CreditsTressetteView  GameSelectorTressette  HighScoreTressetteGfx
          OptionsTressetteGfx  TressetteGfx
  tests/  CMakeLists.txt  main_test.cpp  test_*.cpp
```

`AlgSupport` is the only `Core` file without an Invido equivalent: it finds the good games in a hand, and both the core and the players need it.

## Core file mapping

"Base" is the file to start from. "Rules from" is the SDL2 source of the game logic.

| Target in `Tressette/Core` | Base (`Invido/Core`) | Rules from (`TressetteCore`) |
| --- | --- | --- |
| `TressetteCoreDef.h` | `InvidoCoreDef.h` | `CoreEnv.h`, enums of `InfoComm.h` |
| `TressetteTraits.h` | `InvidoTraits.h` | none |
| `AlgCoreInterface.h` | same name | `AlgPlayerInterface.h`, `InfoComm.h` |
| `CardSpec` | same name | `CardSpec`, tables of `CoreEnv.h` |
| `Mazzo` | same name | `cMazzo` (40 cards) |
| `Player`, `PlayersOnTable` | same names | none |
| `Partita`, `Giocata`, `Mano` | same names | `cPartita`, `cGiocata`, `cMano` only to check the rules |
| `MatchStateWithScore` | same name | `cMatchPoints` |
| `TressetteCore` | `InvidoCore` | `cCoreEngine` |
| `AlgSupport` | none | `AlgSupport` (only the good games) |
| `AlgPlayer` | none | `cAlgDefault`, `AlgCompareFunct.h` |
| `AlgPlayerAuto`, `GameActionRecorder`, `GameActionReplayer` | same names | none |
| `PlayerStatistic` | same name | `cPlayerStatistic` |
| `SearchAlpha/` | none | `MySearchAlpha` |
| `HiddenHands` | none | none |

Not ported: `cAlgPlugin`, `cProbality`, `fuzzy.h`, `save_utility.h`, `ErrorMsg.h` and `TraceService` (the one in `App` is used).

## Interfaces

```cpp
class I_CORE_Game {
   public:
    virtual bool PlayCard(Uint8 playerIx, const CardSpec& cardSpec) = 0;
    virtual bool DeclareGoodGame(Uint8 playerIx, eDeclGoodGame goodGame,
                                 Uint8 suitIx) = 0;
    virtual bool Say(Uint8 playerIx, eSayPlayer eSay) = 0;
    virtual void GetAdmittedCommands(VCT_COMMANDS& vct_Commands,
                                     Uint8 playerIx) = 0;
    virtual void AbandonGame(Uint8 playerIx) = 0;
};

class I_MatchScore {
   public:
    virtual bool IsGiocataEnd() = 0;
    virtual bool IsMatchEnd() = 0;
    virtual Uint8 GetManoWinner() = 0;
    virtual Uint8 GetGiocataWinner() = 0;
    virtual Uint8 GetMatchWinner() = 0;
    virtual int GetPointsPlayer(Uint8 playerIx) = 0;
    virtual int GetManoRound() = 0;
    virtual bool IsGameAbandoned() = 0;
};

class I_ALG_Player {
   public:
    virtual void ALG_SetCoreInterface(I_CORE_Game* pCore) = 0;
    virtual void ALG_SetPlayerIndex(Uint8 playerIx) = 0;
    virtual void ALG_SetOpponentIndex(Uint8 playerIx) = 0;
    virtual void ALG_SetAssociateIndex(Uint8 playerIx) = 0;
    virtual void ALG_SetLevel(eGameLevel level) = 0;
    virtual void ALG_NewMatch(int numPlayers) = 0;
    virtual void ALG_NewGiocata(const VCT_CARDSPEC& vctCards,
                                Uint8 playerStartIx) = 0;
    virtual void ALG_PlayerHasPlayed(Uint8 playerIx,
                                     const CardSpec& cardSpec) = 0;
    virtual void ALG_PLayerDeclareGoodGame(Uint8 playerIx,
                                           eDeclGoodGame goodGame,
                                           Uint8 suitIx) = 0;
    virtual void ALG_PlayerHasSaid(Uint8 playerIx, eSayPlayer eSay) = 0;
    virtual void ALG_ManoEnd(I_MatchScore* pScore) = 0;
    virtual void ALG_GiocataEnd(I_MatchScore* pScore) = 0;
    virtual void ALG_MatchEnd(I_MatchScore* pScore) = 0;
    virtual LPErrInApp ALG_HaveToPlay() = 0;
};
```

`suitIx` is the missing suit for three of a kind, the suit of the combination for a napoletana, and `NOT_VALID_INDEX` for four of a kind.

```cpp
class Giocata {
   public:
    Giocata();
    void SetGiocataCB(GiocataCb& giocataCb);
    LPErrInApp NewGiocata(Uint8 playerIx);
    void Reset();
    LPErrInApp NextAction(bool& hasAction);
    void PlayerGiocataWins(Uint8 teamWinnerIx);
};
```

`Mano` has only two queued actions, `MANO_WAITPL_TOPLAY` and `MANO_END`. A signal needs no response, so there are no pending questions, no obsolete actions to remove, and no link to `MatchStateWithScore`.

`Mano::Player_Say(playerIx)` only checks that the signal is admitted (turn of the player, first signal of the player in this trick) and queues nothing. `Mano::IsSayAdmitted(playerIx)` is the same check without side effects, for `GetAdmittedCommands`.

The turn of a player starts when `NextAction` runs `MANO_WAITPL_TOPLAY`: a card or a signal sent before is refused. So the queue never holds an obsolete action.

## Signals

`Say` and the command buttons work as in Invido, without the response part. The SDL2 popup menu opened on a card, so the card was known and the signal was sent after it. With buttons the order is: signal, then card. The computer players already did it this way in SDL2.

1. On the player's turn the GUI shows the signals of `GetAdmittedCommands` when a card is selected (see [Playing a card](#playing-a-card)). The player can also ignore them and play the card.
2. A click calls `Say`, then `PlayCard` with the selected card. The core refuses it out of turn, after the card, a second time in the same trick, in the last trick (SDL2 rule), or if the signal is not in the list.
3. The core sends `ALG_PlayerHasSaid` to everyone: the GUI shows the balloon and hides the buttons, the computer partner can use the signal.
4. The turn does not change: the core still waits for the card. The GUI plays it at once, the computer players do it after `Say`.

**List of signals.** The SDL2 default local type is Breda, with 8 signals always available: busso, volo, striscio, punto, via da questo gioco, ho il tre, ho il due, ho l'asso. The first version has these. `NOTHING` is not needed with buttons. Invido has 6 buttons (`NUMOFBUTTON`), Tressette needs 8.

The other local types (neutro, Chitarella, romana) show a signal only if it is true for the clicked card, which is not known with buttons. They are not in the first version.

## Flow of a giocata

1. `Partita` runs `Started`: the core sends `ALG_NewMatch` and calls `_giocata.NewGiocata(first player)`.
2. `Giocata` runs `Started`: `TressetteCore::Giocata_Start` shuffles, deals 10 cards to each player from the first one, sends `ALG_NewGiocata`, then calls `_mano.NewMano(first player)`.
3. `Mano` runs `WAITPL_TOPLAY`: the core calls `ALG_HaveToPlay`. In the first trick the player may call `DeclareGoodGame`. Except in the last trick it may call `Say` once. Then it calls `PlayCard`.
4. `PlayCard` checks the turn, that the card is in the hand, and the suit. It then updates `Mano` and `MatchStateWithScore` and sends `ALG_PlayerHasPlayed` to everyone.
5. After 4 cards `Mano` runs `END`: `TressetteCore::Mano_End` assigns the trick. After fewer than 10 tricks it calls `_mano.NewMano(winner)`, otherwise `_giocata.PlayerGiocataWins(winning team)`. It sends `ALG_ManoEnd` in both cases.
6. `Giocata` runs `EndedWithWinner`: the core sends `ALG_GiocataEnd`, resets `Mano`, then calls `PartitaEnd()` or a new `NewGiocata` with the next first player.

`MatchStateWithScore::ManoEnd()` computes the points of the giocata at the tenth trick, as Invido does, so the winner is known before `PlayerGiocataWins`.

## Problems in the sources: do not copy

| Where | Problem | In the port |
| --- | --- | --- |
| SDL2 `CoreEnv.h` | `TEAM_2 = 3`: the points of team 2 are in slot 3, so `GetPointsPlayer(1)` is always 0 | points by team, `playerIx % 2` |
| SDL2 `cCore::isDeclarationInPlayerHand` | computes the good games, then always returns `TRUE` | compare with the list, refuse if missing |
| SDL2 `cCore::DeclareGoodGame` | no check of the turn or of repeated declarations: points can be added twice | check both |
| SDL2 `cMatchPoints::GiocataEnd` | never sets the giocata winner | set it: one team always has more of the 11 points |
| SDL2 `cAlgDefault::useAlphaBeta` | computes the depth but never passes it to the solver | the solver looks one trick further at each step |
| SDL2 `cStateAB::EvaluateState` | gives only the points of one team, but the search needs opposite values for the two teams | difference of the points |
| SDL2 `cAlgABSolver::alphaBeta` | every position of the search overwrites the best line, so the card played can be a wrong one | a score for each card of the first move |
| SDL2 `cAlgDefault::otherPlayersCardRandom` | one random deal, also impossible ones (a suit that the player has not) | `HiddenHands`, several deals |
| SDL2 `cAlgDefault::isFuoriBigger` | always returns `TRUE` | `HiddenHands::CanBeat` |
| Invido `InvidoCore::Giocata_Start` | a loop variable hides the parameter `playerIx`, so `ALG_NewGiocata` receives the index of the receiving player, not of the starting one | pass the starting player |

## Phases

Each phase ends with a build and the tests listed. Never commit automatically, at any phase: the user reviews the changes and commits them.

### Phase 1: build (done)

- `app/jni/CMakeLists.txt`: option `TRESSETTEPRJ` and a third branch for `project(tressette VERSION 3.0.0 ...)`. Stop with an error if `INVIDOPRJ` and `TRESSETTEPRJ` are both ON.
- `app/jni/src/CMakeLists.txt`: the `TRESSETTEPRJ` definition, the source list, option `BUILD_TRESSETTE_TESTS`, the `tests` subdirectory. `game_asset_dir` has an `else` that means Solitario: make it three-way.
- `app/jni/src/App/Config.h`: `VERSION_TRESSETTE` and `VERSION_TRESSETTE_HOME`, three-way selection.
- `Tressette/tests/CMakeLists.txt` and `main_test.cpp` with one empty test. Copy the files of `MySys2_dlls` after the build: for Invido the app target does it, and here the app is not built yet.

Done when `TressetteTests.exe` builds and runs, and Invido still builds and passes its tests.

### Phase 2: cards and players (done)

`TressetteCoreDef.h`, `CardSpec`, `Mazzo`, `AlgCoreInterface.h`, `Player`, `PlayersOnTable`, `PlayerStatistic`, `AlgSupport`. `Player::Init` needs an `AlgPlayer`, so add it here with empty methods.

Tests:
- `test_card`: rank and points of the 10 cards of a suit; the points of the deck are 32 thirds.
- `test_mazzo`: 40 different cards; the same seed gives the same order.
- `test_playersontable`: order of 4 players from each start.
- `test_algsupport`: each good game, the missing suit, several good games in one hand, none.

### Phase 3: state machines and score (done)

`TressetteTraits.h`, `Partita`, `Giocata`, `Mano`, `MatchStateWithScore`.

Tests:
- `test_mano`: 4 cards in turn then `END`; a card out of turn is refused; a signal out of turn or repeated is refused, and an admitted one queues no action. Use a small owner with its own callback table, as `ManoOwner` in the Invido `test_match.cpp`.
- `test_giocata`: start, winner, start again; `NewGiocata` during a giocata returns an error.
- `test_score`: who takes the trick, also with other suits; 11 points in total; incomplete groups of pezze give nothing; the last trick; the default goal of 33 and a different one; a draw above the goal continues.

### Phase 4: core and `testSimpleMatch` (first goal, done)

`TressetteCore`, `GameActionRecorder`, and an `AlgPlayer` that declares its good games, chooses a random admitted card (from `playRandom`, using `SDL_rand`), sends the signal for that card (from `signalSomething`, Breda type) and plays it.

The strong algorithm is not needed here and would make the test worse: the SDL2 solver may think up to 2 seconds for each card, and since it stops on time, the same seed can give different matches.

`test_match.cpp`, `testSimpleMatch`: as in Invido, with 4 players, a fixed seed and the recorder active. It fails on any error returned by `NextAction`, when `hasAction` is false, and after a maximum number of calls. At the end it checks that:
- the winner is team 0 or 1, has reached the goal and has more points than the other team;
- every giocata gives 11 points, without the good games.

Other tests:
- a card of the wrong suit is refused when the player can follow, and accepted when they cannot;
- a good game is refused if it is not in the hand, if repeated, out of turn, or after the first trick;
- a signal reaches all the players and leaves turn and score unchanged; it is refused out of turn, if repeated, and in the last trick;
- `ALG_GiocataEnd` and `ALG_MatchEnd` never arrive in the same `NextAction`;
- `AbandonGame` gives the match to the other team;
- two runs with the same seed give the same score.

### Phase 5: replay (done)

`GameActionReplayer` and `AlgPlayerAuto`, with the action types `PlayCard`, `DeclareGoodGame` and `Say`. A declaration or a signal does not queue any action, so `ALG_HaveToPlay` goes on reading until it has played a card (Invido has the same case with `SP_CHIAMADIPIU`).

A recording of `testSimpleMatch` is saved as `matches/Tressette-match-1500.json_ref` (1500 is the seed): `matches/*.json` is ignored by git, `.json_ref` is not. `testReplayMatch` replays it, checks the final score and compares the recording of the replay with the original, action by action.

- `MatchStarted` also records `ScoreGoal`, and the replay uses it: with another goal the match would end at a different giocata.
- `GiocataStarted` returns `LPErrInApp`: if the recording has no deck left, or the giocata starts with another player, `NextAction` returns the error.
- An abandoned match is replayed up to the abandon, then `NextAction` returns an error because no action is left.

If a change of the rules or of the recorded actions makes the reference file obsolete, copy a new recording of `testSimpleMatch` over it. A new algorithm does not need it: the replay does not use `AlgPlayer`.

### Phase 6: playing strength (done)

- `AlgPlayer` has the rules of `cAlgDefault`: the opening by length of the suits, the napoletana, the answer to the partner's "busso" (the highest card of the suit), the asso to a partner who surely takes. Without a rule it searches the best card.
- `Core/SearchAlpha` is `MySearchAlpha`: `AlgABSolver`, `StateAB`, `Hand`. `CardItem` and `TrickHistoryItem` are not needed: a card is a number inside the solver and only the trick on the table is kept. The limit is a number of positions, so tests can be repeated.
- `Core/HiddenHands` is new: it keeps what is known of the other hands (cards played, suits that a player could not follow, declared good games) and deals the rest at random.
- For each move the search runs on 20 possible deals with 8000 positions each (`NUM_DEALS`, `MAX_POSITIONS_DEAL` in `AlgPlayer.cpp`), and the best card on average is played. On the PC a move takes about 6 ms on average. Measure it again in the browser and on a phone in phases 7 and 8: lower `MAX_POSITIONS_DEAL` if the animations stop.
- The level of the `Player` reaches the algorithm with `ALG_SetLevel`, called by `NewMatch`. `DUMMY` is the random player, used in most tests; all the other levels are the strong player.
- `testStrongAgainstRandom`: the strong team must win at least 8 of 10 fixed matches.
- `Probability` is not ported: nothing uses it.

### Phase 7: graphics (done)

Copy `Invido/Gfx` and adapt. Order: `GameSelectorTressette`, `CreditsTressetteView`, `OptionsTressetteGfx`, `HighScoreTressetteGfx`, `TressetteGfx`.

- The assets are ready in `app/src/main/assets/tressette`, see [Assets](#assets) below.
- `App`, background of the options: today the menu and the options use the same image. Add `OptionsScreen` to `SceneBackgroundContext` and pass its image to the options in `AppGfx` (`Show` and `updateComponentsScreen`). In Invido and Solitario `GetSceneBackgroundFile` returns the menu image for it, so they do not change. The help keeps the menu image.
- `App`, sound of a wrong card: add `SND_EFC_CARDFALSE` at the end of the effects in `MusicManager.h`.
- `App`: `GameTypeEnum::Tressette` in `GameSettings.h` and the prefix `game_tressette_` for the browser storage in `GameSettings.cpp`. Without it Tressette would overwrite the settings of Solitario.
- Options: names of the 4 players, good games on or off (`TressetteCore::SetGoodGamesEnabled`), goal of the match (default 33).
- `TressetteGfx` is the largest part, because Invido has 2 players with 3 cards. Needed: 4 positions, a hand of 10 cards, also in narrow portrait, a table for 4 cards, 8 command buttons for the signals, one balloon for each player for signals and good games, the score by team. Use `cGameMainGfx` for the layout and the messages, and Invido for the states: no waiting loops, animations advance in `HandleIterate`.
- Reuse the `DELAY_ACTION` state ([delay-status.md](../invido-cpp-sdl3/delay-status.md)).

- From this phase the app and `TressetteTests` both copy the dlls of `MySys2_dlls` into the same folder. Remove the copy from `tests/CMakeLists.txt`, or make the tests depend on the app, so that they do not run at the same time.

#### Assets

Paths are relative to `app/src/main/assets`. This folder is ignored by git.

| Use | File |
| --- | --- |
| Background of the menu and of the help | `tressette/images/febbraio14.jpg` |
| Background of the options | `tressette/images/tavolino.jpg` |
| Background of the game | `tressette/images/im000740.jpg` |
| Title of the credits | `tressette/images/titlecredits.png` |
| Marker of the player on turn | `tressette/images/tocca.png` |
| Balloon and its arrow | `tressette/images/balloon_body.pcx`, `balloon_up.pcx` |
| Music of the menu | `tressette/music/mand_intro.ogg` |
| Music of credits, help and high score | `music/watermusic.ogg` (shared, as in Invido) |
| A card is played | `tressette/music/effects/click_4bit.wav` |
| A wrong card is played | `tressette/music/effects/ba.wav` |
| Mouse over a menu item | `music/click_over.wav` (shared) |

- The files come from `bin-data-ref/data` of the SDL2 repository. The three backgrounds are extended to 1024x768 with a plain border, because the app centers the images and does not scale them: do not copy the originals over them.
- "New Game" and "Exit" are the generic buttons of `InvidoGfx`. The icon buttons of SDL2 (`home_*.png`, `puntodom_*.png`) are not used.
- All four balloons are below the name of the player with the arrow up (`ARROW_UP`), so the SDL2 arrows pointing down are not needed.
- No leds, `canela`, `uovo` or corner images: the score by team is text, and box borders are drawn in code.
- Signals have no voice: only the balloon.
- The help pages are text only. Screenshots can be added when the game runs.

Done when a whole match can be played on Windows and `cmake --build buildtressette` builds everything.

#### Notes

- `TressetteSettings` is new: the keys of the options in `GameSettings::GameOptions`, their defaults and checks, and the card index in the tarock deck (14 cards for each suit).
- `TressetteGfx` keeps the cards in plain arrays (`_vctHandCards`, `_vctTableCards`) instead of `CardRegionGfx`. All the positions are computed in `updateLayout`.
- Three animation states (`ANIMATE_BEGIN_GIOCATA`, `ANIMATE_PLAY_CARD`, `ANIMATE_END_MANO`) share `animInfo` and `moveCardsStep`. `ALG_GiocataEnd` can arrive in the same `NextAction` call as `ALG_ManoEnd`, so its message waits for the end of the animation.
- A player can declare more good games: the texts wait in a queue for each balloon, and the game waits for them in `DELAY_ACTION`.
- The good games of the user are declared automatically in the first trick.
- The app compiles `SearchAlpha` with `-O2` also in debug, as the tests do.
- Still to measure: the time of a move in the browser and on a phone. They are built in phase 8.
- `decks/trieste_cards.pac` had wrong court cards in all the games (bastoni twice, no spade). It is fixed, but `assets` is ignored by git: the corrected file (184526 bytes) must be copied by hand to other places, such as `artifact_external`.

- Default names: Virginio (you), Bombolo (right), Socio (partner), Cucciolo (left). SDL2 had Remigio for the first one.
- The score box and the message at the end of a giocata do not use "Noi" and "Loro": a team has the name of one player, as in SDL2. It is player 1 for our team and player 4 (index 3, on the left) for the opponents (`getScoreName`). A name too long for the score box is shortened with "...".

#### Playing a card

Changed after the first version of the phase, that had drag and drop and showed the command buttons during the whole turn.

| Input | Effect |
| --- | --- |
| Left click (or tap) on a card | selects it: orange border, raised by 10% of its height. The command buttons appear |
| Left click on the selected card | plays it |
| Left click on another card | moves the selection |
| Command button ("Volo"...) | sends the signal and plays the selected card |
| Right click or double click | plays the card at once, without selection |
| Any of these on a card that is not admitted | `ba.wav`, and the card has inverted colors for 120 ms. An existing selection does not change |

- No drag and drop: all its code is removed. A double tap needs no code: the first tap selects, the second one plays.
- `TressetteCore::IsCardAdmitted` is public, so the GUI knows at the first click if the card is admitted. It does not check the turn.
- In `ButCmdClicked` the order is `Say`, then `PlayCard`, because the core refuses a signal after the card. `Say` starts the `DELAY_ACTION` of the balloon, so the card goes to the core with `sendCardToCore` and not with `playCard`, that waits for `IN_GAME`. `animatePlayCard` keeps the rest of the delay.
- In the last trick there are no signals: the card is selected, but no button appears.
- The selected card keeps also the place it has left as clickable area: a second click in the same point always finds it.
- A click that starts on a card and ends on a button is not a click on the button (`_isCardPressed`).
- The command buttons (landscape) and the score box are higher by the raise of the card, so they do not overlap it.
- SDL2 showed the wrong card for 120 ms from an empty surface, that is a black card. Here the colors are really inverted (`invertColors`).

### Phase 8: other platforms

`Android.mk` (`TRESSETTEPRJ=1`), the `tressette` flavor in `app/build.gradle`, `app/src/tressette/res`, `app/src/emscripten/tressette`, the installer in `mysys`. In `build.gradle` each flavor lists the asset folders to leave out: add `tressette` to the other two games. In `Android.mk` the `else` means Solitario, as in CMake.
