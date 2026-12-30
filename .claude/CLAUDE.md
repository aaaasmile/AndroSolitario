# Invido / Solitario — Claude Code Instructions

This file is the Claude Code entry point. The guidance shared with Copilot (`copilot-instructions.md` and `skills/`) lives in `.github/`. Keep `.github/` as the source of truth for it and update it there; this file imports or points to it. Feature plans and reference docs live in `.claude/features/`, work items in `.claude/doc/`.

## Project

- Invido card game in C++ on SDL3. It shares common infrastructure with Solitario, but the game-specific sources are selected at build time (CMake `INVIDOPRJ`). Do not combine Invido and Solitario into one executable unless explicitly asked.
- Read [passaggi_invido.md](../passaggi_invido.md) for architecture, build and debugging notes before changing game-specific code.
- Keep Invido-only code under `app/jni/src/GameGfx/Invido` (`Core/` for game logic, `Gfx/` for graphics). Do not put game-specific behavior in shared code without need.
- Do not modify vendored SDL sources unless the task requires it.
- Open work items: [.claude/doc/todo_invido.md](doc/todo_invido.md).

## Key conventions (summary — details in the `invido-cpp-sdl3` skill)

- Follow `.clang-format` and the surrounding style.
- Invido members: `_camelCase`; pointers `_p_Name`; `std::vector` members `_vctName`. No legacy `m_i`/`m_b` prefixes.
- Errors: return `LPErrInApp` (`NULL` = success, `ERR_UTIL::ErrorCreate(...)` on failure). Never delete the returned pointer (10-slot rotating static pool). No bool+out-string, no stored "last error" members.
- `InvidoCore` coordinates `Partita` / `Giocata` / `Mano` via C-style callback tables ("traits", see `Core/InvidoTraits.h`). Trace definition → delegator → `Set...CB` → call site before changing any callback.
- `InvidoCore::NextAction()` services queues in order `Mano`, `Giocata`, `Partita`; it does not drain every queue in one call.

## Build and test (Windows / MSYS2, from the repository root)

```powershell
cmake -S app/jni -B buildinvido -DSDL_WAYLAND=OFF -DINVIDOPRJ=ON -DBUILD_INVIDO_TESTS=ON
cmake --build buildinvido
.\buildinvido\InvidoTests.exe
```

- Reconfigure only when options change; do not delete `buildinvido` by default.
- Run the tests after game-core changes, then build the app when practical.
- If a test run hangs, crashes or fails, make at most two attempts to diagnose or rerun. Then stop and report the exact command, the relevant output and the unresolved failure. Never claim tests passed unless they ran successfully. Tests may stop at the first assertion: report the failing test and assertion.

## Agent workflow

- Inspect relevant code and project notes before editing; make the smallest complete change.
- Do not remove user changes or generated data without explicit need.
- Do not change build flags, test semantics or game selection as a workaround without confirming intent.
- Finish by summarizing changed files and the verification performed, including limitations.

## Imported guidance

Always loaded:

@../.github/copilot-instructions.md

The detailed Invido workflow (naming, errors, traits, state machines, action queues) is the `invido-cpp-sdl3` skill in [.claude/skills/invido-cpp-sdl3/SKILL.md](skills/invido-cpp-sdl3/SKILL.md). Use it for any Invido implementation, debugging or testing task. It is a copy of [.github/skills/invido-cpp-sdl3/SKILL.md](../.github/skills/invido-cpp-sdl3/SKILL.md): keep the two in sync.

## Reference docs (read when the task touches the area)

- Settings persistence (`GameSettings`, `GameOptions`, binary `.bin` format, Emscripten localStorage): [.claude/features/settings-storage.md](features/settings-storage.md)
- Feature plans under [.claude/features/invido-cpp-sdl3/](features/invido-cpp-sdl3/):
  - [GameRecorder.md](features/invido-cpp-sdl3/GameRecorder.md) — `GameActionRecorder` and the bundled JSON library in `app/jni/src/Lib/Json`.
  - [GameActionReplayer.md](features/invido-cpp-sdl3/GameActionReplayer.md) — `GameActionReplayer` and `AlgPlayerAuto` replay of recorded matches (unit tests only, no UI).
  - [delay-status.md](features/invido-cpp-sdl3/delay-status.md) — `DELAY_ACTION` state in `InvidoGfx` that pauses `NextAction()` for a set time or until a sound finishes, using a file-local `delayInfo` struct and a continuation callback.
