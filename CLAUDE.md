# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

ModelSwitcher is a small Windows-only Qt 6 Quick app (C++20, MSVC, x64) that runs at most one local LLM server at a time for OpenCode. `README.md` introduces the app to newcomers and `docs/user-guide.md` describes the behavior the user sees; keep both in step with changes to that behavior. `docs/setup-guide.md` tells an AI how to set up the app for a user. `docs/agent-guide.md` has rules and procedures for common tasks, `docs/model-lists.md` every field of the model list.

## Build

The project uses CMake with presets. `cmake` isn't in the normal `PATH`: use Visual Studio's own, in PowerShell:

```powershell
$cmake = & "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -find '**\CMake\bin\cmake.exe' | Select-Object -First 1
& $cmake --preset default -DCMAKE_PREFIX_PATH=C:/Qt/6.10.1/msvc2022_64   # once; the path stays in build\CMakeCache.txt
& $cmake --build --preset release                                        # or debug
```

- The generator is CMake's default, the newest Visual Studio, so no developer prompt is needed. The CMake that comes with Qt can be too old to know that Visual Studio.
- Release goes to `bin\`, Debug to `build\Debug\`. The build also runs `windeployqt` and copies the model list (`models.json`), `README.md`, `docs\` and `licenses\` next to the program (`cmake/CopyListsAndDocs.cmake`). The docs are for end users and their AI too, so links from them to files outside `docs\` and `README.md` must be full GitHub addresses.
- Release can't be linked while `bin\ModelSwitcher.exe` is running. Closing the app also ejects the loaded model, so ask before closing it. To only check that the code compiles, build Debug.
- There are no tests and no lint setup. The code compiles at warning level 4.
- Put a new QML file in the folder of `qml/` that fits and list it in `qml_files`, and list a new C++ file in `qt_add_executable`, both in `CMakeLists.txt`. The QML files are the module `ModelSwitcher`, compiled into the exe; there is no hand-written `.qrc` or `qmldir`.
- `cpack --preset release` packs a release from the `install` commands; see `docs/agent-guide.md`.

## Architecture

The C++ code is in `src/`, the window in `qml/`. The class `ModelSwitcher` is the QML singleton `Switcher` (`import ModelSwitcher`); the QML engine creates and owns the one instance, which `main.cpp` gets from it. All logic is in that class; the QML only reads its properties and calls `activate(id)` and `eject()`. `main.cpp` also maps its state to `TaskbarDot`, the overlay icon on the taskbar button.

### Switching models (`src/modelswitcher.cpp`)

States are `Idle`, `Ejecting`, `Loading`, `Ready` and `Failed`. Everything is asynchronous on the GUI thread: `m_timer` calls whatever step is in `m_tick`.

`activate` / `eject` → `freeMemory` → `unloadOllama` → `waitUntilFree` → `startServer` → `checkHealth` → `Ready`

- Loading and ejecting share this path. `m_nextId` decides which it is: empty means stop at `Idle` once the memory is free.
- `waitUntilFree` waits until no process named in any model's `process` (plus `llama-server.exe`) is running anywhere on the computer, not just our own. A new engine needs the right `process`, or two models can end up in memory.
- The server runs in a Windows job object with kill-on-close, because the engines start child processes. Stop it with `closeJob()`, and disconnect `m_process` first, or `serverStopped` reports a failure.

### Speed

Each second `updateSpeed` polls the setup's `status` path. `readSpeed` tells the engines apart by the shape of the JSON: an object is Strata's `/status` (`tokens_per_s`), an array is llama-server's `/slots` (speed calculated from token counts). Only time spent writing counts toward averages.

### Model list (`models.json`)

It is the only source of model data; nothing about specific models belongs in the code.

- If there is no `models.json`, or it is empty, `needsSetup` is true and `SetupDialog.qml` opens at the start; its prompt is `docs/setup-prompt.txt`, embedded in the exe by `CMakeLists.txt`; `copySetupPrompt` fills in `<application folder>`. `docs/models.example.json` is only an example, which the app doesn't read. Real models go in `models.json`. Git ignores it and other `models*.json` in the project root, which are the user's backups (the repository is public), so Git can't restore them: don't delete them, for example with `git clean -x`, and don't add them.
- The app reads the copy next to the program, so an edit to the original in the project root needs a build and a restart.
- `m_root`, the base of `logs\` and `${APP}`, is the nearest parent folder with a `models.json`, or else the folder of the program, so Release and Debug builds share the project's `logs\`.
- `${NAME}` is replaced by an environment variable and `${APP}` by `m_root`. `${PROFILE}` (in `args` only) is the path of the file written from `profile` to `logs\<id>.profile.json`. Inside `profile`, don't use `${PATH}`: it keeps its backslashes, which breaks the JSON.
- A setup's `id` is also the key in `logs\speeds.json` and the content of `logs\last-used.txt`, and names its log files.
- The port and the ID appear several times within a setup (`port` and `--port`; `id` and `model_name` or `--alias`, plus the log path) and again in `%USERPROFILE%\.config\opencode\opencode.json`. Change them together.
- The window has one column for each context size that any model has, smallest first (`arrangeColumns`); a model without that size shows a dash there. More than three columns make the window wider.

### QML

- `Main.qml` is the window. The other files are sorted by kind: `window/` (its parts), `dialogs/`, `buttons/`, `icons/`, and `style/` (colors, glass, tooltips). The folders exist only in the source code: `CMakeLists.txt` puts all files in the root of the module, so file names must be unique. A file that uses types from another folder has `import ModelSwitcher`, for the tools.
- `Theme.qml` holds the colors as a singleton. `taskbardot.cpp` repeats some of them; keep the two in step.
- `Glass.qml` is the base of the look, used by `GlassButton` (then `ConfigButton` and `RedButton`) and `GlassPanel`.
- The window is frameless and has a fixed size: its height follows the content through `onFullHeightChanged` in `Main.qml`, where the order of setting the limits matters. It shrinks two frames after the content, or the bottom row would be cut off.
- `FrostedGlass.qml` is the background of the dialogs (`GlassDialog.qml`) and of the tooltips (`GlassToolTip.qml`; use it instead of `ToolTip`). It blurs the window behind it with `MultiEffect`, which exists only while the popup is visible, to save graphics memory. It is see-through, so use the `dialog...` colors of `Theme.qml` on it.
- `BorderFlash.qml` keeps the window's border yellow while a model is loading or ejecting, flashes it once when the model is ready or failed, and lets it fade after ejecting. It draws nothing: the border belongs to Windows, and `styleFrame` in `main.cpp` copies its color from `frameColor` in `Main.qml` on every frame.
- The version is in `project(...)` in `CMakeLists.txt`; CMake fills in `src/version.h.in` for `main.cpp` and `modelswitcher.rc`. The build date in the About dialog is the link time in the header of the exe.
- The single-instance check in `main.cpp` finds the window by its title, "ModelSwitcher", so the title in `Main.qml` must match.
