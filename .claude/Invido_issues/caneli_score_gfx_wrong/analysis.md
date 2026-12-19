# Caneli score graphic does not match the integer score

## Symptom

Screenshot: [points_oev_issue.jpg](points_oev_issue.jpg). At the end of the match the
score grid shows **25 : 16**, but Virginio's column (eggs `uovo.bmp` = 3 points,
caneli `canela.bmp` = 1 point) only adds up to **21**: 6 eggs + one bundle of 3
caneli. Regina's column is correct (16).

## Verification with the recorded match

The match is recorded in
[Invido-match-wrong-displayed_result.json](Invido-match-wrong-displayed_result.json)
(`Outcome: "Virginio wins 25:16"`). Rebuilding the score giocata by giocata
(a "vado via" in reply to a raise pays the stake that stood before the raise):

| Winner | Giocate and points |
|---|---|
| Virginio (pl 0) | G2 3, G4 3, G7 9, G9 1, G11 1, G12 1, G13 1, G14 1, G15 1, G17 1, G22 3 = **25** |
| Regina (pl 1) | G1 1, G3 1, G5 6, G6 1, G8 1, G10 1, G16 3, G20 1, G21 1 = **16** |

G18 and G19 ended a monte (no points). The real final standing is 25 : 16, so the
core score is right and the bug is in the drawing.

## What gets drawn

`InvidoGfx::showCurrentScore()` converts Virginio's giocate into the sequence
`3,3, 3,3,3, 1,1,1,1,1,1,1, 3` (6 eggs = 18, 7 caneli = 7, total 25). That input
is correct. `InvidoGfx::showPointsPlayer()` draws it, and that is where 4 caneli
are lost: they are drawn on top of the existing bundle.

## Root cause

`showPointsPlayer()` in `app/jni/src/GameGfx/Invido/Gfx/InvidoGfx.cpp`, branch for
the third canela of a bundle (original code):

```cpp
if (iEggOnLine != 1) {
    iY_NextCanela += dest.h + 3;
} else {
    iY_NextCanela = iY_NextEgg + _p_AnImages[IMG_UOVO]->h + 3;
}
```

Trace for Virginio (`E2` = Y of the third egg row):

1. Eggs 1–4 fill two rows. Egg 5 starts the third row at `E2`; the row is half
   full (`iEggOnLine == 1`).
2. Canela 1 is placed below that row at `E3 = E2 + uovo.h + 3`, canela 2 at
   `E3 + 12`, canela 3 (slanted stroke) back at `E3`.
3. With `iEggOnLine == 1` the next canela Y is set to
   `iY_NextEgg + uovo.h + 3`, which is `E3` again: the spot the bundle just used.
4. Canela 4 checks `iY_NextCanela <= iY_NextEgg`, which is false, so it is drawn
   at `E3`. Same for caneli 5, 6 and 7.
5. Egg 6 is drawn beside egg 5 at `E2`, so the eggs look correct.

Result: 2 full bundles + 1 single canela all land at `E3`. Visible total
6×3 + 3 = 21. In the screenshot Virginio's bundle has visibly more strokes than
Regina's.

Regina is not affected because she never has a half-filled egg row when a bundle
closes (her column: bundle, 2 eggs, bundle, egg, single canela = 16).

## Fix

When a bundle closes, always move below the bundle; with a half-filled egg row,
also stay below that row, whichever is lower. At that point `iY_NextCanela` is
back at the top of the bundle (case 2 subtracted the 12).

```cpp
// always move below the completed bundle; with a half-filled
// egg line, also stay below that line (never overlap)
int iBelowBundle = iY_NextCanela + dest.h + 3;
if (iEggOnLine == 1) {
    int iBelowEgg =
        iY_NextEgg + _p_AnImages[IMG_UOVO]->h + 3;
    iY_NextCanela = std::max(iBelowBundle, iBelowEgg);
} else {
    iY_NextCanela = iBelowBundle;
}
```

Also added `#include <algorithm>` to `InvidoGfx.cpp`. The egg placement already
uses a max against `iY_NextCanela`, so eggs drawn later do not overlap the caneli.

## Verification

- `cmake --build buildinvido`: `InvidoGfx.cpp` recompiled, `invido.exe` linked
  without errors.
- `.\buildinvido\InvidoTests.exe`: `=== All tests PASSED ===` (core tests only;
  they do not cover the score graphic).
- Still to do: visual check in the app. Reach a position where a player has a
  half-filled egg row followed by more than three caneli (as Virginio here). The
  expected column is 6 eggs + 2 bundles + 1 single canela = 25.
