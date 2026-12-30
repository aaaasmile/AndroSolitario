# Delay Status — Feature Plan

## Goal

Add a pause between game actions in `InvidoGfx`. At the moment `HandleIterate` calls `InvidoCore::NextAction()` on every tick in `IN_GAME`, so CPU answers, played cards and score changes follow one another without a pause, and a spoken call (sound effect) can be cut off by the next action.

A new `eState::DELAY_ACTION` stops calls to `NextAction()` until a minimum time has passed and, optionally, until a sound effect has finished. When the delay ends, an optional `_continueLamdaCb`-style continuation runs (the same pattern as `SolitarioGfx`), and the state goes back to `IN_GAME`.

No change to `InvidoCore`, `Mano`, `Giocata` or `Partita`.

## Current situation

- [InvidoGfx.cpp](../../../app/jni/src/GameGfx/Invido/Gfx/InvidoGfx.cpp) `HandleIterate`, `IN_GAME` branch: `_p_InvidoCore->NextAction(hasAction)` on every tick.
- The old pauses are still in the code as commented-out `_DelayAction.CheckPoint(ms, NOCHANGE | CHANGE_AVAIL)` lines:

| Call site | Old delay | Purpose |
|---|---|---|
| `ButCmdClicked` (the player's own call, echo sound) | 2260 ms, CHANGE_AVAIL | let the echo sound finish |
| `ALG_PlayerHasSaid` (opponent's call, synth sound) | 60 ms, CHANGE_AVAIL | short pause while the sound plays |
| `ALG_PlayerHasVadoDentro` (player) | 600 ms | show the face-down card |
| `opponentHasPlayedCard`, opponent plays first | 50 ms | |
| `opponentHasPlayedCard`, opponent plays second | 600 ms | show the table before it is cleared |
| `ALG_PlayerHasPlayed` (player) | 600 ms | pause before the CPU plays |

- `MusicManager::PlayEffect` calls `Mix_PlayChannel(-1, chunk, 0)` and discards the channel, so there is no way to know when a sound has finished.
- `ALG_*` callbacks run synchronously. Some run inside `NextAction()` (CPU actions, end of hand or giocata); others run inside `HandleEvent` (`InvidoCore::Say`, `PlayCard` and `VaDentro` notify every player at once).

## Design

### State kept in a file-local structure

All delay data lives in one structure defined only in `InvidoGfx.cpp`, as `zoomInfo` does in `SolitarioGfx.cpp`. The header gets no new `_delay...` members.

Differences from `zoomInfo`:

- Use a **static value**, not a heap pointer (`static LPzoomInfo g_zoomInfo = NULL` plus `new`/`delete`). There is nothing to allocate or free, no null checks, and no leak at exit.
- The continuation goes in the structure as well, because it only makes sense together with a delay.
- There is only one `InvidoGfx` instance, so a file-static is acceptable. It is not per-instance state: do not create two `InvidoGfx` objects at the same time.

```cpp
// InvidoGfx.cpp — file scope, before the InvidoGfx methods
typedef struct delayInfo {
    Uint64 startTicks = 0;
    Uint64 minMs = 0;        // fixed wait (card on table, etc.)
    Uint64 maxMs = 0;        // safety cap while waiting for a sound
    int soundChannel = -1;   // -1 = no sound to wait for
    std::function<LPErrInApp()> continueCb;
}* LPdelayInfo;

static delayInfo g_delayInfo;

static void delayInfo_Reset(LPdelayInfo self) {
    self->startTicks = 0;
    self->minMs = 0;
    self->maxMs = 0;
    self->soundChannel = -1;
    self->continueCb = NULL;
}

// true while the delay must keep blocking NextAction()
static bool delayInfo_IsWaiting(LPdelayInfo self, MusicManager* pMusicMgr) {
    Uint64 elapsed = SDL_GetTicks() - self->startTicks;
    if (elapsed < self->minMs) {
        return true;
    }
    bool soundBusy = self->soundChannel >= 0 && pMusicMgr != NULL &&
                     pMusicMgr->IsChannelPlaying(self->soundChannel);
    return soundBusy && elapsed < self->maxMs;
}
```

### Header changes ([InvidoGfx.h](../../../app/jni/src/GameGfx/Invido/Gfx/InvidoGfx.h))

Only:

- `DELAY_ACTION` in `enum eState`, after `IN_GAME`.
- A private method `void startDelay(Uint64 minMs, int soundChannel = -1, std::function<LPErrInApp()> continueCb = NULL);`. It has to be a member because it changes `_state`, and the continuation usually captures `this`.

### `startDelay`

```cpp
void InvidoGfx::startDelay(Uint64 minMs, int soundChannel,
                           std::function<LPErrInApp()> continueCb) {
    if (_state != eState::IN_GAME && _state != eState::DELAY_ACTION) {
        // never override IN_MSGBOX / FADING_OUT / ASK_FOR_NEW_GAME ...
        return;
    }
    Uint64 now = SDL_GetTicks();
    if (_state == eState::DELAY_ACTION) {
        // a second delay requested in the same tick: keep the longest deadline
        Uint64 deadline = g_delayInfo.startTicks + g_delayInfo.minMs;
        if (deadline > now && deadline - now > minMs) {
            minMs = deadline - now;
        }
    } else {
        delayInfo_Reset(&g_delayInfo);
    }
    g_delayInfo.startTicks = now;
    g_delayInfo.minMs = minMs;
    g_delayInfo.maxMs = minMs + 4000;
    if (soundChannel >= 0) {
        g_delayInfo.soundChannel = soundChannel;
    }
    if (continueCb) {
        // if a continuation is already pending, chain both in request order
        g_delayInfo.continueCb = continueCb;
    }
    _state = eState::DELAY_ACTION;
}
```

### `HandleIterate`

New branch before the `IN_GAME` branch:

```cpp
if (_state == eState::DELAY_ACTION) {
    if (delayInfo_IsWaiting(&g_delayInfo, _p_MusicMgr)) {
        return NULL;  // keep waiting, no NextAction
    }
    std::function<LPErrInApp()> cb = g_delayInfo.continueCb;  // copy: cb may start a new delay
    delayInfo_Reset(&g_delayInfo);
    _state = eState::IN_GAME;
    if (cb) {
        LPErrInApp err = cb();
        if (err != NULL) {
            return err;
        }
    }
    return NULL;  // NextAction resumes on the next tick
}
```

The continuation is optional: going back to `IN_GAME` is enough for `NextAction()` to run on the next tick. Use it only when something must happen after the wait (for example `drawStaticScene()`, clearing the table, or enabling the command buttons).

### `MusicManager` (shared code, small addition)

```cpp
int PlayEffectOnChannel(int iID);  // Mix_PlayChannel result, -1 when disabled/missing
bool IsChannelPlaying(int channel) { return channel >= 0 && Mix_Playing(channel) != 0; }
```

The existing `bool PlayEffect(int)` stays as it is, so Solitario does not change. Waiting on the channel works for any sound file length and ends at once when music is off (channel -1).

### Call sites

```cpp
// ButCmdClicked — wait until the player's echo finishes
startDelay(200, _p_MusicMgr->PlayEffectOnChannel(_Map_id_EchoSay[eSay]));

// ALG_PlayerHasSaid (opponent) — wait for the synth voice
startDelay(300, _p_MusicMgr->PlayEffectOnChannel(_Map_idSynth_Say[SaySomeThing]));

// opponentHasPlayedCard
startDelay(iNumCardPlayed == 1 ? 50 : 600);

// ALG_PlayerHasPlayed (player), ALG_PlayerHasVadoDentro (player)
startDelay(600);
```

Replace each commented `_DelayAction.CheckPoint(...)` with the matching `startDelay`.

## Rules and points to watch

1. **A delay does not stop the current `NextAction()` call.** A delay requested by a callback during `Mano` processing does not stop `Giocata` and `Partita` in the same `InvidoCore::NextAction()` call, and `Mano` may recurse (`MANO_CHANGESCORE`, `MANO_NO_ACTION`). Only the next tick is held back. If testing shows a voice cut off by a score or giocata change in the same tick, add a way for the core to stop early (for example an `I_CORE_Game` query checked between queues). That is a separate core change.
2. **Message boxes take priority.** `ALG_GiocataEnd` and `ALG_MatchEnd` set `IN_MSGBOX` with `_stateAfter = IN_GAME`. A delay that is already running is then overwritten, which is acceptable because the message box is a wait of its own. `startDelay` never replaces `IN_MSGBOX`. If a delay must run after the message box, set `_stateAfter = DELAY_ACTION`.
3. **Input during a delay.** `clickOnPlayerCard`, `vadoDentro` and `ButCmdClicked` return early while in `DELAY_ACTION` (this covers mouse and touch input); keep Quit, New game, Fullscreen and Esc working. The old `CHANGE_AVAIL` behaviour (the player may answer before the sound ends) needs an extra flag in `delayInfo`, for example `bool inputAllowed`.
4. **Reset.** `DO_NEWGAME`, `FADING_OUT`, `TERMINATED` and `cleanup()` call `delayInfo_Reset(&g_delayInfo)`. The continuation usually captures `this`, so it must never outlive the `InvidoGfx` object or carry over into a new match.
5. **Non-blocking.** Use only `SDL_GetTicks()` checks; never use `SDL_Delay` (Emscripten).
6. **Tests.** `InvidoTests` and `GameActionReplayer` drive `InvidoCore` without `InvidoGfx`, so they are not affected. Check timing manually in the app.

## Files

- `app/jni/src/GameGfx/Invido/Gfx/InvidoGfx.h`: `DELAY_ACTION`, `startDelay` declaration.
- `app/jni/src/GameGfx/Invido/Gfx/InvidoGfx.cpp`: `delayInfo` structure and functions, `startDelay`, `HandleIterate` branch, input guard, resets, the six call sites.
- `app/jni/src/App/MusicManager.h/.cpp`: `PlayEffectOnChannel`, `IsChannelPlaying`.

## Verification

- `cmake --build buildinvido` and `.\buildinvido\InvidoTests.exe` (expected to be unaffected).
- Run the app: the opponent's calls are heard in full before the next action; with music off, the game continues after the minimum delay only; New game or Quit during a delay leaves no pending continuation.
