# High Score (Wins / Losts per Player) — Feature

## Goal

The Invido high score table counts matches won and lost per player name. At the end of every match both players are recorded: one win for the winner and one lost for the loser. A player that is already in the table keeps their entry, and its counters are updated.

The table code is in [HighScoreInvidoGfx.cpp](../../../app/jni/src/GameGfx/Invido/Gfx/HighScoreInvidoGfx.cpp) / [HighScoreInvidoGfx.h](../../../app/jni/src/GameGfx/Invido/Gfx/HighScoreInvidoGfx.h). No change to `InvidoCore`, `Mano`, `Giocata` or `Partita`.

## Data

- `ScoreInfo _scoreInfo[NUMOFSCORE]` (`NUMOFSCORE = 10`), fields `Name`, `Wins`, `Losts`. The `Score` and `NumCard` fields are not used by Invido.
- The constructor sets every entry to `Wins = 0`, `Losts = 0` and `Name = "Re Invido"`.
- An entry with `Wins == 0 && Losts == 0` is a **free slot**, whatever its name.
- `Load()` replaces the defaults with the saved table when a saved table exists.

## API

```cpp
LPErrInApp SaveScoreWin(const std::string& playerName);
LPErrInApp SaveScoreLost(const std::string& playerName);
```

Both functions:

1. Find the entry for `playerName` with `findOrAddPlayer` (private helper).
2. Add 1 to `Wins` (or `Losts`); the counter stops at `UINT16_MAX`.
3. Sort the table with `sortScores` (private helper).
4. Call `Save()` and return its result.

If the player has no entry and the table has no room for one, the call writes a trace and returns `NULL` without changing the table.

The old `SaveScoreWinLost(uint16_t wins, uint16_t losts)` was removed.

### Finding or adding a player (`findOrAddPlayer`)

- The name is cut to its first 15 characters, because the binary file stores 15 characters plus a terminator. Without this a long name would not match its own entry after a reload.
- An entry with the same name is reused.
- Otherwise the first free slot gets the new name, with its counters reset to 0.
- Otherwise (no free slot) the table is sorted, and the last entry is replaced only if the new score (1/0 for a win, 0/1 for a lost) ranks higher than it. If not, the function returns `-1`.

### Ranking (`sortScores`)

`std::stable_sort` with this order: more wins first; with equal wins, fewer losts first. Free slots (0/0) rank above entries with 0 wins and some losts.

## Call site

`InvidoGfx::ALG_MatchEnd` calls `saveMatchHighScore(pScore)` in [InvidoGfx.cpp](../../../app/jni/src/GameGfx/Invido/Gfx/InvidoGfx.cpp):

- winner index from `pScore->GetMatchWinner()`; the loser is the other of `_playerGuiIndex` / `_opponentIndex`;
- player names from `_p_InvidoCore->GetPlayer(ix)->GetName()`;
- `SaveScoreWin(winnerName)`, then `SaveScoreLost(loserName)`; if the first call fails, its error is returned and the second call does not run.

`ALG_MatchEnd` only writes a trace when an error comes back; the match end flow goes on.

## Persistence

The storage format is unchanged (see [settings-storage.md](../../settings-storage.md) for the settings directory):

- Desktop: `<SettingsDir>/<GameName>-score.bin`, 10 records of a 16-byte name, `Wins` as U16LE, `Losts` as U16LE.
- Emscripten: localStorage keys `high_invido_0` … `high_invido_9`, value `Name:Wins:Losts`.

A table saved by the old code still loads, so its old entries stay until they are pushed out or the file is deleted.

## Verification

- `cmake --build buildinvido` builds the app and tests.
- `.\buildinvido\InvidoTests.exe` passes. There is no unit test for `HighScoreInvidoGfx` yet; the table was not checked in the running app.
