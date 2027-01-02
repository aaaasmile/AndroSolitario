---
name: tressette-cpp-sdl3
description: 'Use when implementing, porting, debugging, or testing the Tressette game in this C++/SDL3 workspace: converting the SDL2 sources of tressettecpp, naming conversion rules, TressetteTraits callbacks, Partita/Giocata/Mano state machines, good game declarations, signals between partners, CMake TRESSETTEPRJ builds, and TressetteTests. Not for Invido or Solitario.'
---

# Tressette C++/SDL3 Development

Tressette is a port of an existing SDL2 game. Two references:

- **Rules and algorithms**: the SDL2 repository, `D:\Projects\github\carte\tressettecpp\src` (`TressetteCore`, `TressetteClient`, `MySearchAlpha`). Read only: never change it.
- **Structure**: the Invido game, `app/jni/src/GameGfx/Invido` (`Core`, `Gfx`, `tests`). When the two disagree about structure, follow Invido.

The phases, the file mapping and the decisions are in the [port plan](../../features/tressette-cpp-sdl3/tressette-port-plan.md). Build notes are in [`passaggi_tressette.md`](../../../passaggi_tressette.md).

## Layout

```
app/jni/src/GameGfx/Tressette/
  Core/    game logic, no graphics
  Gfx/     same files as Invido/Gfx, with Tressette in the name
  tests/   TressetteTests executable
```

- All the code is in `namespace tressette`.
- `Core` does not include anything from `Gfx`, `CompGfx` or `CardGfx.h`. From `App` it uses only `Config.h`, `ErrorInfo.h` and `TraceService.h`.
- Do not include Invido headers and do not change Invido sources. Copy the Invido file and adapt it: the games are separate executables.
- A new `.cpp` file goes in `app/jni/src/CMakeLists.txt` and in `Tressette/tests/CMakeLists.txt` if a test needs it. It also goes in the Tressette section of `app/jni/src/Android.mk` (the files of `SearchAlpha` in the module `tressette_search`, that has `-O2`).

## Naming Conversion (SDL2 to SDL3)

### Files and classes

Remove the `c` prefix from file and class names: `cPlayersOnTable.cpp` / `cPlayersOnTable` becomes `PlayersOnTable.cpp` / `PlayersOnTable`. If Invido has a file with the same role, use the Invido name:

| SDL2 | SDL3 |
| --- | --- |
| `cCoreEngine` (`cCore`) | `TressetteCore` |
| `cMatchPoints` | `MatchStateWithScore` |
| `cAlgDefault` | `AlgPlayer` |
| `AlgPlayerInterface.h` and the interfaces in `InfoComm.h` | `AlgCoreInterface.h` |
| `CoreEnv.h` and the enums in `InfoComm.h` | `TressetteCoreDef.h` |
| `MySearchAlpha` (`cAlgABSolver`, `cStateAB`, `cHand`) | `SearchAlpha/` (`AlgABSolver`, `StateAB`, `Hand`) |
| `cGameMainGfx` | `TressetteGfx` |

### Class members

Remove the `m_` prefix **and the type letters after it**, then write `_` and the name starting with a lowercase letter.

| Kind | Rule | SDL2 | SDL3 |
| --- | --- | --- | --- |
| Value | `_name` | `m_lNumPlayers` | `_numPlayers` |
| Enum | `_name` | `m_eManoState` | `_manoState` |
| Bool | `_isName` when it reads better | `m_bGameAbandoned` | `_isGameAbandoned` |
| Pointer | `_p_Name`, uppercase after `_p_` | `m_pCoreEngine` | `_p_CoreEngine` |
| `std::vector` or fixed array | `_vctName` | `m_vctCards` | `_vctCards` |
| `std::deque`, `std::map` | `_deqName`, `_mapName` | `m_deqNextAction` | `_deqNextAction` |

Pointers are named as in Invido (`_p_CoreGame`), so they stay as they are when you copy an Invido file. Convert only the enum members (`_eManoState` to `_manoState`).

The same rules are in the port plan: change both files together.

Struct fields and local variables lose the type letters too: `iPlayerIx` becomes `playerIx`.

### Comments

Remove **all** the comments of the SDL2 version: `//!`, `/*! ... */`, `////` separators, license blocks, commented-out code. Do not translate them. Write a new comment only where the code cannot show the reason (a rule of the game, an ordering constraint).

### Types

| SDL2 | SDL3 |
| --- | --- |
| `BOOL`, `TRUE`, `FALSE` | `bool`, `true`, `false` |
| player index `int` / `long` | `Uint8`, with `NOT_VALID_INDEX` for none |
| `CARDINFO`, `CARDINFO*` | `CardSpec`, `const CardSpec&` |
| `CARDINFO*` + number of cards | `const VCT_CARDSPEC&` |
| `eSEED`, `GetSeed()` | `eSUIT` from `Config.h`, `GetSuit()` |
| `UNDEF` suit | no such value in `eSUIT`: use a `Uint8` suit index with `NOT_VALID_INDEX`. Do not change the shared enum |
| `ASSERT` | `SDL_assert`, never with side effects inside |
| `CASO(n)` | `SDL_rand(n)` |
| `std::random_shuffle` | `std::shuffle` with `std::mt19937` |
| `sprintf`, `strcpy` | `snprintf(buf, sizeof(buf), ...)`, `std::string` |
| `RaiseError(...)` | return `LPErrInApp` |
| `m_pTracer->AddNewEntry(...)` | `TRACE_DEBUG("[Class] ...")` |
| `g_Options` | a setter on the class, called by the owner |

## Error Handling

Functions that can fail return `LPErrInApp`: `NULL` on success, `ERR_UTIL::ErrorCreate(...)` on failure. Never delete the returned pointer: it is one of ten rotating static slots. No bool plus output string, no "last error" members. `PlayCard` and `DeclareGoodGame` return `bool`, as `PlayCard` does in Invido: `false` means a move that is not admitted.

## What Tressette Does Not Have

Do not copy these from Invido, and do not port their SDL2 version:

- The response to a call: `ALG_HaveToRespond`, `NtyWaitingPlayer_ToResp`, `ALG_PlayerSaidWrong`, `NtyPlayerSayBuiada`, `GetMoreCommands`. `Say` itself exists, see [Signals](#signals).
- Score calls: `ALG_GicataScoreChange`, `eGiocataScoreState`, `ChangeCurrentScore`, `PendingQuestion`, the `MNST_WAIT_RESP_PLAYER_*` states.
- Vado dentro: `VaDentro`, `ALG_PlayerHasVadoDentro`.
- A monte, vado via, patada: `GiocataAMonte`, `GiocataPatada`, `Player_VaVia`, `GiocataEndDueced`, `IsManoPatada`, `beginSpecialTurn`.
- Scripts and plugins: every `Script_*` and `NotifyScript*` method, `AlgPlugin`, `InitPlugin`.

The only notification that Invido does not have is `ALG_PLayerDeclareGoodGame` (keep this spelling, it comes from the SDL2 interface).

## Signals

A player can send a signal to the partner (busso, volo, striscio, "ho il tre"...). It works like a call in Invido, without the response:

- `eSayPlayer` has the SDL2 signals with the Invido prefix: `SP_VOLO`, `SP_BUSSO_LAMIGLIORE`, `SP_STRISCIO_NEHOTANTE`, and so on.
- `I_CORE_Game::Say(playerIx, eSay, cardToPlay)` returns `false` if the signal is not admitted. It is admitted on the player's turn, before the card, once in each trick, and not in the last trick. After it `PlayCard` accepts only `cardToPlay`.
- An admitted signal sends `ALG_PlayerHasSaid` to every player. It queues no action and does not change turn or score: the same player must still play a card.
- `GetAdmittedCommands(vct_Commands, playerIx, cardToPlay)` gives the signals for the command buttons. It is empty when no signal is admitted, or when the card is not admitted.
- The signals depend on the variant (`eVariant`: Breda, Neutra, Chitarella, Romana), set with `TressetteCore::SetVariant` before `NewMatch`. `SignalRules` has the rules, without state. Breda offers all its 8 signals with any card, the others only the signals that are true for `cardToPlay`. In Romana a player says a signal only once in the same suit of a giocata: this check is in the core.
- The recordings contain the numbers of `eSayPlayer` and `eVariant`: add new values at the end. A recording without `Variant` is Breda.
- In `TressetteGfx` signals are command buttons (`enableCmds`, `setCmdButton`, `ButCmdClicked`), as in Invido. Do not port the SDL2 popup menu (`showPopUpCallMenu`). The buttons are visible only when a card is selected, and a click sends the signal and then plays that card.

## Traits and Callbacks

`Core/TressetteTraits.h` holds the callback tables, written as in `InvidoTraits.h`: a `V...Cb` table of function pointers, and a `...Cb` struct with the table pointer (`tc`) and the context (`self`).

| Table | Callbacks |
| --- | --- |
| `VPartitaCb` | `PartitaStarted`, `PartitaEnded`, `ActionExecuted` |
| `VGiocataCb` | `GiocataStarted`, `GiocataEndedWinner`, `ActionExecuted` |
| `VManoCb` | `Mano_End`, `NtyWaitingPlayer_Toplay`, `ActionExecuted` |

`TressetteCore::prep...Delegator()` builds each table as `static const`, because the state machine keeps its pointer. `TressetteCore::Init()` connects it with `SetPartitaCB`, `SetGiocataCB`, `SetManoCB`. Declare the `fncBind_...` functions `static`. Before changing a callback trace definition, delegator, `Set...CB` and call site.

The state machines do not know each other or the core: the SDL2 links `SetCore`, `SetPartita`, `SetMano`, `Update_Giocata` and `Update_Partita` are gone.

## State Machines

- **`Partita`**: the match. `NewPartita`, `PartitaEnd`, `Reset`, `NextAction`, `IsOngoing`.
- **`Giocata`**: one deal of 40 cards, 10 for each player. `SetGiocataCB`, `NewGiocata`, `Reset`, `NextAction`, `PlayerGiocataWins`. It always ends with a winner.
- **`Mano`**: one trick of 4 cards. `SetManoCB`, `Init`, `NewMano`, `Player_PlayACard`, `Reset`, `NextAction`.

`TressetteCore::NextAction()` has the Invido order: `Mano`, `Giocata`, and `Partita` only if `Giocata` did nothing in this call, so `ALG_GiocataEnd` always arrives one call before `ALG_MatchEnd`. One call does not empty the queues. `hasAction` is false when nothing was done: the match is waiting for the player, or is stalled.

## Rules the Core Must Keep

- 4 players, indices 0 to 3 around the table. Teams: 0 and 2 against 1 and 3, so `team = playerIx % 2` and `partner = (playerIx + 2) % 4`.
- `GetManoWinner()` returns a player index. `GetGiocataWinner()` and `GetMatchWinner()` return a team index, 0 or 1. `GetPointsPlayer(playerIx)` returns the points of the team of that player.
- Rank in a suit, high to low: 3, 2, asso, re, cavallo, fante, 7, 6, 5, 4. Invido `CardSpec::GetPoints()` is this rank; in Tressette it is `GetRank()`, and `GetPoints()` is the value in thirds (asso 3; 2, 3 and figures 1; the others 0).
- A player must follow the suit of the first card of the trick if they can. `PlayCard` returns `false` otherwise and changes nothing. The highest card of that suit takes the trick.
- Points of a giocata for each team: 1 for each asso, 1 for every 3 complete pezze (2, 3, figures), 1 for the last trick. The sum of the two teams is **11**, so a draw is not possible. Good games are extra. The only exception is the early end of Romana (see below), where these points are 0.
- The goal is 33 points by default (`SCORE_GOAL`). It is an option of the user, passed with `MatchStateWithScore::SetScoreGoal`.
- The match ends at the end of a giocata when a team has reached the goal and has more points than the other. With equal points another giocata is played.
- Romana: goal 41 (set by the options). If after the first trick a team reaches the goal with its points and the good games of the giocata, and has more points than the other, giocata and match end at once. `ALG_MatchEnd` still arrives one call after `ALG_GiocataEnd`.
- The first player moves by one at each giocata. The winner of a trick starts the next one.
- Good games: three of a kind among 3, 2 and assi, or a napoletana (asso, 2, 3 of one suit) give 3 points; four of a kind 4 points. A player declares only in the first trick, on their turn, before playing the card, and each combination once.

## Build and Test

From the repository root, on Windows / MSYS2:

```powershell
cmake -S app/jni -B buildtressette -DSDL_WAYLAND=OFF -DTRESSETTEPRJ=ON -DBUILD_TRESSETTE_TESTS=ON
cmake --build buildtressette
.\buildtressette\TressetteTests.exe
```

- Build everything: the app copies the dlls that the tests need in the build folder.
- After a change to shared files (`App`, `CMakeLists.txt`, `Android.mk`, `build.gradle`) also build Invido and run `InvidoTests`.
- If a test hangs, crashes or fails, make at most two attempts, then stop and report the command, the output and the failure. Never say that tests passed if they did not run.
