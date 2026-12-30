# Android: menu not reacting to touch, app starting in landscape

Fixed on 2026-12-30, branch `int_invido`. Seen with Solitario on a 1080x2392 phone (Android 17).

## Symptoms

- The app starts in landscape on the phone.
- Tapping a menu item does nothing. The trace shows:

```
[UpdateViewport] Resize win, new width 2392, height 1080, using scale 1.406250, viewport_w=1440.000000, viewport_h=1080.000000
[createScreenLayout] create the Screen target with: w 1024, h 768. Display w: 2392, h: 1080
Tap in x=967, y=271
Tap outside the menu list
```

## Background

The game draws on a fixed-size target surface, which is then scaled and centered on the display (the viewport, see `ResolutionMgr` in `AppGfx.cpp`). Controls and cards use target coordinates.

| Layout | Target size |
|---|---|
| Landscape | 1024x768 |
| Narrow portrait (phone) | 720x1280 |
| Wide portrait (tablet) | 800x1024 |

## Causes and fixes

### 1. Taps were not converted to target coordinates

Mouse events go through `AppGfx::transformMouseToTarget()`, but `GameSettings::GetTouchPoint()` returned display pixels, ignoring the viewport offset and scale.

Fix: `SetDisplaySize()` now also receives the viewport and the scale, and `GetTouchPoint()` uses them:

```
target = (finger * displaySize - viewportOffset) / scale
```

With the trace above, the viewport starts at x = (2392 - 1440) / 2 = 476, y = 0. The tap (967, 271) becomes about (349, 192), inside the menu box (262-762, 104-664).

`GetTouchPoint()` is shared by the menu, buttons, combo and check boxes, text input and the card handling of both games. A tap outside the viewport gives coordinates outside the target, for example negative values.

### 2. Portrait was never selected on Android

Portrait was only set by command line options (`--narrowportrait`, `--wideportrait`, `--portraitdev`), which are not passed on Android. The app asked for a 1024x768 window. The window is not resizable and no orientation hint is set, so `SDLActivity.setOrientationBis()` locked the orientation from the window size: landscape.

Fix: `AppGfx::Init()` calls `SetPortraitNarrowMode(true)` in the `ANDROID` block.

### 3. No scaling at startup in portrait

When the app starts in portrait there is no `SDL_EVENT_WINDOW_RESIZED`, so `selectLayout()` was not called and the scale stayed at 1.0.

Fix: `AppGfx::createWindow()` calls `selectLayout()` when the window flags contain `SDL_WINDOW_FULLSCREEN` (always true on Android) instead of checking only the `_fullScreen` option.

## Changed files

- `app/jni/src/App/AppGfx.cpp`
- `app/jni/src/App/GameSettings.cpp`
- `app/jni/src/App/GameSettings.h`

## How to check

```bash
source ./start_env.sh
./gradlew installSolitarioDebug
adb logcat -s "SoltarioIta" "SDL"
```

Expected on a 1080x2392 phone:

- `setOrientation() requestedOrientation=7` (sensor portrait)
- `[UpdateViewport] ... using scale 1.500000, viewport_w=1080.000000, viewport_h=1920.000000`
- Tapping "Start" opens the game.

Checked on the phone: startup in portrait, and a tap on "Start" that opens the game and deals the cards. Not checked at the time of the fix: card dragging, in-game buttons, the other menu screens, the Invido game, and the desktop and web builds.

## Notes

- The app is locked to portrait and does not follow the phone rotation. To go back to landscape, remove the `SetPortraitNarrowMode(true)` call in `AppGfx::Init()`; the touch conversion works in both layouts.
- The background image does not fill the tall screen: there are black areas above and below it.
