# Wrong Invido background in narrow portrait mode (Emscripten, mobile)

Status: the centered version of the fix is applied in `InvidoGfx`; the visual check
(see "How to verify") is still to do. The cause was found by
reading the code and comparing it with the screenshot; it was not reproduced in
a debugger.

## Symptom

Screenshot: [narrow_wrong_background.jpg](narrow_wrong_background.jpg). With the
browser in mobile mode the target screen is 720 x 1280. During the game:

- the game photo covers only the upper part of the screen;
- below it there is a yellow strip with a piece of the **main menu** ("High Score"
  and the menu border);
- the rest is black, with the menu version label still visible behind the
  fullscreen button.

## Root cause

`resolutionMgr_SetNarrowPortrait()` is correct: 720 x 1280 is the intended target.
The bug is in how `InvidoGfx` draws the background on a screen that is larger than
the image. In `InvidoGfx::drawStaticScene()`
(`app/jni/src/GameGfx/Invido/Gfx/InvidoGfx.cpp`):

```cpp
if (_p_Scene_background) {
    SDL_BlitSurface(_p_Scene_background, NULL, _p_Screen, NULL);
}
```

The game image `im000740.jpg` is 1024 x 768. This call has two problems:

1. **The screen is not cleared.** Only rows 0-767 are painted. Rows 768-1279 keep
   whatever was there before.
2. **The image is not centered.** With a `NULL` destination it is drawn at (0,0), so
   the right 304 columns are cut off and the free space is all at the bottom.

What was there before is the main menu: `MenuMgr` and `InvidoGfx` draw on the same
`_p_Screen` surface, and `AppGfx::startGameLoop()` does not clear it.
`MenuMgr::drawStaticScene()` centers its own 1024 x 768 image (`modify_01.jpg`), so
the menu image covers rows 256-1023. This explains the three bands:

| Rows (target) | Content |
|---|---|
| 0 - 767 | game photo, drawn at (0,0) |
| 768 - 1023 | remains of the menu (yellow image, "High Score", border) |
| 1024 - 1279 | black area of the menu, with its version label |

The canvas in the screenshot is scaled by about 0.367, so the bands should end at
about 282 and 376 px from its top. That matches the picture.

### Why it is not visible elsewhere

- **Landscape** (1024 x 768): the image has exactly the size of the screen.
- **Solitario**: `SolitarioGfx::DrawStaticScene()` fills the screen with black and
  centers the image before drawing.
- **Black or green background**: the surface is created with the size of the current
  screen, so it covers everything (unless the layout changes afterwards).

The bug is not specific to Emscripten. Any target larger than the image is affected,
including wide portrait (800 x 1024, rows 768-1023) and desktop with
`--narrowportrait`.

### Second place with the same bug

`InvidoGfx::animateBeginGiocataStep()` (deal animation) has the same blit, under the
comment "clear screen and draw the cards dealt so far". It must be fixed together
with `drawStaticScene()`, otherwise the background would jump during the deal.

The missing clear can also leave remains of the game itself below row 768, for
example the cards of the victory animation, which bounce down to the bottom.

## Proposed fix

Add one private method to `InvidoGfx` and use it in both places. It does the same
as Solitario and the menu: clear, then center.

`InvidoGfx.h`, next to `drawStaticScene()`:

```cpp
void drawSceneBackground();
```

`InvidoGfx.cpp`:

```cpp
// Clears the whole screen and draws the background centered. The image can be
// smaller than the screen (e.g. 1024x768 on the 720x1280 narrow portrait).
void InvidoGfx::drawSceneBackground() {
    SDL_FillSurfaceRect(_p_Screen, NULL,
                        SDL_MapRGB(SDL_GetPixelFormatDetails(_p_Screen->format),
                                   NULL, 0, 0, 0));
    if (_p_Scene_background == NULL) {
        return;
    }
    SDL_Rect rctTarget;
    rctTarget.x = (_p_Screen->w - _p_Scene_background->w) / 2;
    rctTarget.y = (_p_Screen->h - _p_Scene_background->h) / 2;
    rctTarget.w = _p_Scene_background->w;
    rctTarget.h = _p_Scene_background->h;
    SDL_BlitSurface(_p_Scene_background, NULL, _p_Screen, &rctTarget);
}
```

Then replace the blit of `_p_Scene_background` with `drawSceneBackground();` in
`drawStaticScene()` (including its `if`) and in `animateBeginGiocataStep()`.

Result on 720 x 1280: photo on rows 256-1023, black bands of 256 rows above and
below, no menu remains. Landscape does not change. No shared code is touched.

Clearing only once in `startGameLoop()` is not enough: it would remove the menu
remains, but not the off-center image nor the remains of the game animations.

### Alternative: fill the whole screen

If the black bands are not wanted, the image can be cropped and scaled to cover the
screen. Only the last part of `drawSceneBackground()` changes:

```cpp
    // largest centered part of the image with the aspect ratio of the screen
    SDL_Rect rctSrc = {0, 0, _p_Scene_background->w, _p_Scene_background->h};
    if (rctSrc.w * _p_Screen->h > rctSrc.h * _p_Screen->w) {
        rctSrc.w = rctSrc.h * _p_Screen->w / _p_Screen->h;
    } else {
        rctSrc.h = rctSrc.w * _p_Screen->h / _p_Screen->w;
    }
    rctSrc.x = (_p_Scene_background->w - rctSrc.w) / 2;
    rctSrc.y = (_p_Scene_background->h - rctSrc.h) / 2;
    SDL_BlitSurfaceScaled(_p_Scene_background, &rctSrc, _p_Screen, NULL,
                          SDL_SCALEMODE_LINEAR);
```

Drawbacks on 720 x 1280: only the central 432 of 1024 columns are visible, enlarged
1.67 times (softer image), and the scaling runs at every redraw. If that is too slow
on a phone, keep a scaled copy and rebuild it in `OnResize()` and
`SetSceneBackground()`. The look would also differ from the menu and from Solitario.

**Recommendation:** apply the centered version, which fixes the bug and is consistent
with the rest of the app. Consider the alternative as a separate visual improvement.

## Follow-up: scene position in narrow portrait

Screenshot: [start_of_the_scene.jpg](start_of_the_scene.jpg). With the photo centered,
the opponent cards, the names and the score were still placed from row 0, on the black
border. `repositionRegions()` now sets `_sceneTopY` to the top of the photo (row 256 on
720 x 1280), and cards, name bars, leds, balloons, score grid and deal animation start
from there. The buttons stay at the bottom of the screen. `_sceneTopY` is 0 in landscape
and wide portrait, and with a background as high as the screen (black or green).

## How to verify

1. Desktop, `--narrowportrait` (or `--portraitdev` for a scaled window): open the
   menu, start a game. No menu remains, photo centered.
2. Watch the deal animation: the background must not move or flicker.
3. Repeat with `--wideportrait`, and in landscape, which must look as before.
4. Finish a match, let the victory animation run and start a new game: no card
   remains near the bottom.
5. Repeat step 1 in the Emscripten build with the browser in mobile mode.

`InvidoTests` covers the game core, not the drawing, so this needs a visual check.
