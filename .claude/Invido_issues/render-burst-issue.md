# Render burst issue: last frame not shown (Windows, direct3d11)

## Symptom

When an Invido game starts and it is the human player's turn, the command
buttons (`InvidoGfx::_p_btArrayCmd`, e.g. "Vado via", "A monte", "Invido") are
not visible. Moving the mouse so that the pointer crosses a button makes them
appear, and they stay.

## Cause

The game state and drawing are correct. The problem is in presenting the frame
to the window.

- During one game action Invido redraws the scene several times within a few
  milliseconds. At the start of the player's turn: `animateBeginGiocata()`,
  `guiPlayerTurn()` and `enableCmds()` each call `drawStaticScene()`. Every
  call ends in `AppGfx::updateScreenTexture()`, which does
  `SDL_UpdateTexture` + `SDL_RenderPresent`.
- Only the last frame of this burst has the buttons, because `enableCmds()`
  makes them visible.
- After the burst nothing is presented until the next redraw. The app only
  presents when something is drawn; it does not present every frame.
- With the `direct3d11` renderer on Windows (the default; vsync is not set),
  the window keeps showing an earlier frame of the burst instead of the last
  one.
- The mouse "fixes" it because hovering over a button changes its state and
  triggers `drawStaticScene()`, which presents again.

## How it was diagnosed

1. Trace of the button state in `drawStaticScene()` and
   `enableOnlyCmdButtons()`. It showed that the buttons are set visible and
   drawn at the right moment, and that nothing hides them afterwards. With
   this trace active the bug did not appear: the logging spread the presents
   apart in time, which first hinted at a timing problem. (The first player is
   random, see `InvidoCore::getNewMatchFirstPlayer()`, so a single good run
   does not prove much.)
2. Re-presenting the same screen texture on the next main loop iteration
   (about 16 ms later) did **not** help.
3. A snapshot when the screen had been idle for 1.5 s saved the screen surface
   (`SDL_SaveBMP`) and the frame the GPU renders from the screen texture
   (`SDL_RenderReadPixels`). Both images showed the buttons. The present that
   came with the snapshot made the buttons appear in the window, after a short
   delay. The trace reported renderer `direct3d11` and no
   `SDL_UpdateTexture`/`SDL_RenderPresent` failures.

Conclusion: the content is right, and a present that comes some time after
the burst does reach the window. A present right after the burst does not.

## Fix

In `AppGfx` (shared code, so it applies to Solitario too):

- `updateScreenTexture()` sets `_isPresentPending = true` and stores
  `_lastPresentTicks`.
- `presentPendingScreen()` is called from `MainLoopIterate()` after the frame
  pacing. When a present is pending and the screen has been idle for at least
  100 ms, it presents the existing texture once more (`SDL_RenderClear` +
  `RenderTexture` + `SDL_RenderPresent`, without `SDL_UpdateTexture`) and
  clears the flag.
- `createScreenLayout()` clears the flag, because a new texture has no content
  yet. `terminate()` clears it and sets `_p_ScreenTexture` to NULL after
  destroying it.

The cost is one extra present per burst; nothing extra happens while the
screen is idle.

Status: built; the 100 ms delay has not been confirmed in the running game
yet. If the buttons still appear late or not at all, raise the delay in
`AppGfx::presentPendingScreen()` to 200–250 ms.

## Related fix: OK message box

`InvidoGfx::HandleIterate()` did not redraw the scene when an OK message box
closed (only the "No" answer of a Yes/No box redrew). The message box frame
stayed on screen, e.g. after each giocata, until something else redrew. It now
calls `drawStaticScene()` before switching to `_stateAfter`.

## Alternatives considered

- **Present every frame** in the main loop: the usual SDL pattern and also a
  fix, but it presents continuously, at about 60 FPS, even when nothing
  changes.
- **Enable vsync** (`SDL_SetRenderVSync`): may fix it, but every present would
  wait for the display refresh. Code that presents many times in one go (e.g.
  animations calling `UpdateScreen` per step) would slow down, in Solitario as
  well. Not tested.
- **Artificial delay in `drawStaticScene()`**: hides the problem, not a fix.

## Files

- `app/jni/src/App/AppGfx.h`, `app/jni/src/App/AppGfx.cpp`: idle re-present.
- `app/jni/src/GameGfx/Invido/Gfx/InvidoGfx.cpp`: redraw when the OK message
  box closes.
