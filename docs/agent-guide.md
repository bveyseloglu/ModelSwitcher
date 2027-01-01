# Agent guide

For AI agents that work on the source code of ModelSwitcher. To set up the app for a user, follow the [setup guide](setup-guide.md) instead. Read [CLAUDE.md](https://github.com/bveyseloglu/ModelSwitcher/blob/main/CLAUDE.md) first: it has the build commands and the architecture. This page has the rules and procedures.

## Rules

1. **Be careful with the model list.** `models.json` in the project folder is the list of this computer; without one, make it from `docs/models.example.json`, which must stay an example: don't put real models in that. Git ignores `models*.json` in the project folder, so there is no old version to go back to: make a copy before a larger change. Other files with such a name are the user's backups, for example of another computer's list. Never delete any of them or add one to Git.
2. **Ask before closing the app.** Closing it ejects the loaded model and cuts off a reply that is being written. Release can't be linked while `bin\ModelSwitcher.exe` runs.
3. **Ask before loading a model to test something.** It takes most of the memory, ejects the running model and unloads Ollama's models.
4. **Edit the originals** in the project folder, not the copies in `bin` or `build`.
5. **`opencode.json` is outside the project** and can hold API keys and other providers. Change only the `modelswitcher` provider, and don't print the rest. It can start with a UTF-8 BOM, which strict JSON readers reject (in Python use `utf-8-sig`).
6. **Nothing about specific models belongs in the code.** It belongs in the list.
7. Update the documentation with the behavior: `docs/user-guide.md` for what the user sees, `README.md` for the overview, `docs/setup-guide.md` and `docs/setup-prompt.txt` for setting up, `docs/model-lists.md` for fields, `CLAUDE.md` for the architecture.

## Where things are

| Task | File |
|---|---|
| Models, ports, engine arguments | `models.json`; fields in [model-lists.md](model-lists.md) |
| Setup dialog and its prompt | `qml/dialogs/SetupDialog.qml`, `docs/setup-prompt.txt` |
| Loading, ejecting, speed, usage | `src/modelswitcher.cpp` |
| Start, window position, border color, single instance | `src/main.cpp` |
| Layout and height of the window | `qml/Main.qml` |
| Rows of the list, scrolling | `qml/window/ModelList.qml`, `qml/window/ModelRow.qml` |
| Context size columns and labels | `arrangeColumns` and `contextLabel` in `src/modelswitcher.cpp` |
| Colors | `qml/style/Theme.qml`; some are repeated in `src/taskbardot.cpp` |
| When the border lights up | `qml/window/BorderFlash.qml` |
| About dialog | `qml/dialogs/AboutDialog.qml` |
| Version | `project(...)` in `CMakeLists.txt` |
| Build, list of source files, release | `CMakeLists.txt`, `CMakePresets.json` |
| Runtime data, not in Git | `logs\` |

## Add or change a setup

1. Open the list (rule 1) and read the whole entry of a similar model.
2. Edit it. Keep these the same within the setup:
   - ID: `id`, `profile.model_name` and `profile.log` (Strata) or `--alias` (llama.cpp)
   - port: `port` and `--port`
   - context: `context` and the engine's own argument (`--max-context`, `--ctx` or `-c`)
3. Check that IDs and ports are unique in the list, and that the files behind the paths exist on this computer.
4. Make the same change in `opencode.json`; see [opencode.md](opencode.md#what-must-match-the-model-list).
5. Build, so that the list is copied, and have the app restarted (rule 2).
6. Say clearly if you didn't load the model. A valid file doesn't prove that the model starts.

To check a list, use the script in the [setup guide](setup-guide.md#5-check-it).

## Test the app without a real model

Work in a copy, so that the user's logs, speeds and window position stay untouched:

1. Copy `bin` to a temporary folder outside the project. Without a model list in a parent folder, the copy keeps its `logs` in its own folder.
2. Replace its `models.json` (without one, the app shows the setup dialog) with one whose `program` is a small HTTP server, for example in Python. It has to answer `health` with status 200 and `status` with `{"tokens_per_s": 42}`. Let it wait a few seconds first to see the loading state, or exit to see a failure. Give `process` a name that no program has.
3. Start the copy. Only one instance can run, so the user's app must be closed (rule 2).
4. The buttons can be found and clicked through Windows UI Automation. Setup buttons are named `<label>, <speed> tokens per second`.
5. Close the copy and delete the folder.

Loading in the copy still unloads Ollama's models (rule 3).

## Pack a release

After the Release build:

```powershell
cpack --preset release
```

This makes `build\ModelSwitcher-<version>.zip` with the app, Qt, the Visual C++ runtime, `README.md` and `docs`. What goes in comes from the `install` commands in `CMakeLists.txt`, not from `bin`, so the developer's own model list stays out.

The folder `licenses` belongs to the Qt version that is shipped. After a change of the Qt version, update the version and the address in `licenses/README.txt`, and `Qt-third-party.txt` from the pages `*-attribution-*.html` of the documentation of that Qt.

## Diagnose a failure

1. `logs\<id>.log`: output of the server. The status line shows its last line.
2. `logs\<id>.engine.log`: output of Strata's engine.
3. `logs\<id>.profile.json`: the Strata settings with the placeholders filled in. Wrong paths are easy to see here.
4. If the app can't load any model, check the list with the script in the [setup guide](setup-guide.md#5-check-it).
5. The timeouts are at the top of `src/modelswitcher.cpp`: 30 seconds until the memory is free, 5 minutes to load.
