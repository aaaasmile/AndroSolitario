---
name: invido-new-version
description: 'Use when creating, bumping or releasing a new version of the Invido game (e.g. "new version", "nuova versione", "bump to 2.3.14", "release Invido"). Updates the version in all required files, rebuilds the Windows and web release targets and verifies the result. Not for Solitario versions.'
argument-hint: '[new version, e.g. 2.3.14]'
---

# New Invido Version

Follows the "Nuova Versione" section of [`passaggi_invido.md`](../../../passaggi_invido.md). If that section lists files not covered here, handle them too and tell the user this skill needs updating.

## 1. Determine the versions

- Read the current version `X.Y.Z` from the `project(invido VERSION ...)` line in `app/jni/CMakeLists.txt`.
- New version: the one the user gave; otherwise increment the last number (`2.3.13` -> `2.3.14`) and say which one you chose.
- Run `git status` and `git diff` on the five files below. If they already contain an uncommitted bump, do not bump a second time: complete or verify that one, unless the user explicitly asked for a different version.
- If the five files disagree on the current version, report it, then align them all to the new version.

## 2. Edit the five files

Example for `2.3.13` -> `2.3.14` on 2027-01-15. Change only these values.

| File | What to change | New value |
| --- | --- | --- |
| `app/jni/CMakeLists.txt` | `project(invido VERSION ...)` | `2.3.14` |
| `app/jni/src/App/Config.h` | `VERSION_INVIDO` | `"Ver 2.3.14 20270115-00"` (today's date as `YYYYMMDD`, suffix `-00`) |
| `mysys/installer_invido.iss` | `MyAppVersion` (dots) | `"2.3.14"` |
| `mysys/installer_invido.iss` | `MySetupVersion` (underscores) | `"2_3_14"` |
| `app/src/emscripten/invido/index.html` | script `src`: file name and cache-buster (version without dots) | `invido_2.3.14.js?v=2314` |
| `app/build.gradle` | `versionName` in the `invido` flavor | `"2.3.14"` |
| `app/build.gradle` | `versionCode` in the `invido` flavor (`X*10000 + Y*100 + Z`) | `20314` |

The script name in `index.html` must match the CMake version exactly: the web build names its output `invido_<PROJECT_VERSION>.js`, so a mismatch gives a page that does not load the game.

Do not touch:

- `VERSION_INVIDO_HOME` in `Config.h`: it names the user's profile directory, and changing it makes existing players lose their saved settings. Change it only if explicitly asked.
- `VERSION_SOLITAIRE`, `VERSION_SOLITAIRE_HOME` and `project(solitario VERSION ...)`.
- The `solitario` flavor in `app/build.gradle`.
- `AppId` in the `.iss` file: it identifies the application for upgrades.
- Line endings: `installer_invido.iss` may be LF in the working copy while the others are CRLF. Keep each file as it is.

## 3. Verify the edits

```powershell
git diff -- app/jni/CMakeLists.txt app/jni/src/App/Config.h mysys/installer_invido.iss app/src/emscripten/invido/index.html app/build.gradle
```

Expect exactly seven changed lines across the five files (plus any changes that were there before). Then search the five files for the old version in all its forms (`2.3.13`, `2_3_13`, `2313`, `20313`): no Invido match may remain. A Solitario version that happens to be equal is not an error.

## 4. Rebuild the release targets

Skip this step if the user only wants the version files changed. Run from the repository root. CMake reconfigures itself when `CMakeLists.txt` changes, so an existing build directory only needs the `--build` command. Do not delete build directories.

Windows, `build_invido_release`:

```powershell
$env:path = "C:\msys64\ucrt64\bin;" + $env:path
cmake --build build_invido_release --config Release
```

Web, `build-invido-webrel` (load the emsdk environment in the same shell call):

```powershell
$env:path = "C:\msys64\ucrt64\bin;" + $env:path
. C:\msys64\home\igor\emsdk\emsdk_env.ps1
cmake --build build-invido-webrel
```

Only if a build directory is missing, configure it first:

```powershell
# Windows
cmake -S app/jni/ -B build_invido_release -DSDL_WAYLAND=OFF -DCMAKE_BUILD_TYPE=Release -DINVIDOPRJ=ON
# Web: use MyRelease, not Release (emoji fonts are not shown with Release)
emcmake cmake app/jni/ -DSDL_WAYLAND=OFF -B build-invido-webrel -G Ninja -DSDLTTF_VENDORED=ON -DINVIDOPRJ=ON -DCMAKE_BUILD_TYPE=MyRelease
```

These builds can be long: run them in the background. If a build fails, make at most two attempts, then report the command and the relevant output.

Check the results:

- `build_invido_release/invido.exe` contains the new `Ver ...` string (`grep -a -o "Ver 2\.3\.14 [0-9-]*"` in Git Bash).
- `build-invido-webrel` contains `invido_<version>.js`, `.wasm` and `.data`, and its `index.html` refers to that `.js`. Files of older versions stay there and must not be published with the new one; mention them, do not delete them unasked.

## 5. Create the Windows setup

Do this only if the user wants the installer, and only after the Windows release build succeeded: the setup packages whatever is in `build_invido_release`. The user normally opens the `.iss` file in Inno Setup and presses Compile. The command line equivalent is:

```powershell
& "C:\Program Files (x86)\Inno Setup 6\ISCC.exe" mysys\installer_invido.iss
```

Result: `build_invido_release\Installer\Invido_2_3_14_setup.exe`.

## 6. Finish

- Report old and new version, the changed files, and which targets were rebuilt, verified or skipped.
- Commit, tag, push or publish only if the user asks. For the commit, stage only the five version files unless told otherwise.
