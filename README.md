# ModelSwitcher

A small Windows app for running local AI models with [OpenCode](https://opencode.ai). Click a button to load a model with the settings that suit your PC, and click again to free the memory.

![The ModelSwitcher window with Mistral 5 Nano loaded: model list, write speed graph, and CPU, GPU and memory use](docs/screenshot.png)

A good local model fills most of a graphics card, so only one fits at a time, and each needs its own long command to run well. ModelSwitcher keeps those commands in one file and makes sure that the old model is gone before the next one starts.

- **One click** loads a model with the context size you choose, such as 64K, 128K or 1M tokens. Each model can have its own sizes.
- **One model at a time:** it stops its previous model, unloads those of Ollama, and waits until the memory is free.
- **Live speed:** a graph of the tokens per second, and the last speed of every model on its button.
- **CPU, GPU and memory use** at a glance, with NVIDIA and AMD cards.
- **Set up by your AI:** the app gives you a prompt, and your AI agent writes the configuration for your computer.

The current version is 1.0.

## Easy to configure with AI

You don't have to write the configuration yourself. ModelSwitcher is made to be set up by a frontier AI such as [Claude](https://claude.com/claude-code): everything is in one JSON file, and the app comes with a prompt and with documentation written for AI agents.

Paste the prompt, and the AI looks at your hardware, engines and models and suggests context sizes and settings. Once you agree, it writes the model list and connects OpenCode. You can go back to it later to add a model, change a setting or find out why a model doesn't start.

## What you need

- Windows 10 or 11, 64-bit
- An engine that runs the models: [llama.cpp](https://github.com/ggml-org/llama.cpp) (`llama-server`) or [Strata](https://github.com/Niko1221/Strata)
- At least one model for it, such as a `.gguf` file for llama.cpp
- [OpenCode](https://opencode.ai), or another program that can use an OpenAI-compatible server
- Recommended: an AI agent that can work with files, such as Claude Code, for the setup

ModelSwitcher doesn't include or download engines and models.

## Get started

1. **Get the app.** Download the zip from the [latest release](https://github.com/bveyseloglu/ModelSwitcher/releases/latest) and extract it to a folder where you can create files, such as one in your user folder. You can also [build it](#build) yourself; the finished app is then the folder `bin`.
2. **Start `ModelSwitcher.exe`.** While it has no models, it shows how to set it up.
3. **Let your AI set it up.** Click **Copy Prompt** in the app and paste the prompt into your AI agent; you can exit the app then. The prompt says where the app is, so the agent can be open in any folder. The AI looks at your hardware and models, suggests settings, and writes the model list and the OpenCode configuration.
4. **Start the app again** (if you built it yourself, build it once more before that). Your models are in the window now.

No AI at hand? Follow the [setup guide](docs/setup-guide.md) yourself, starting from the [example](docs/models.example.json).

## Use it

1. Click a button next to a model. Each button is one context size; the number on it is the speed in tokens per second, or 0 if it isn't known yet. A dash means that the model isn't set up for that size.
2. Wait until the button is green.
3. Select the same model and context size in OpenCode.
4. Click **Eject** when you are done.

Good to know:

- **Closing the window ejects the model without asking.** Minimize it instead.
- Selecting a model in OpenCode doesn't load it. If another one is loaded, you get a connection error, never an answer from the wrong model.
- With the recommended settings, other computers can't reach the model servers.

## Documentation

| Page | Contents |
|---|---|
| [User guide](docs/user-guide.md) | The window, the colors, and what to do when something goes wrong |
| [Setup guide](docs/setup-guide.md) | Setting up the app, written for AI agents |
| [Model list](docs/model-lists.md) | Every field of the configuration file, with an example |
| [OpenCode](docs/opencode.md) | Connecting OpenCode to the models |
| [Agent guide](docs/agent-guide.md) | For AI agents that work on the source code |

The same pages are in the `docs` folder next to the program.

## Build

You need:

- Visual Studio 2022 or newer with **Desktop development with C++**, which includes CMake
- Qt 6.10 or newer for MSVC x64 (`msvc2022_64`)

Open **Developer PowerShell for VS** from the Start menu, go to the project folder and run these, with the path of your own Qt:

```powershell
cmake --preset default -DCMAKE_PREFIX_PATH=C:/Qt/6.10.1/msvc2022_64
```

```powershell
cmake --build --preset release
```

The app, the Qt files and the documentation go to `bin`. The first command is needed only once. Visual Studio, Qt Creator and VS Code can also open the folder directly.

Keep your model list in the project folder, not in `bin`: each build copies it there. Git ignores it, so back it up yourself.

| Folder | Contents |
|---|---|
| `src` | The C++ code: switching models, speed, usage, the taskbar dot |
| `qml` | The window |
| `resources` | The icon and the properties of the exe |
| `docs` | The documentation, also shipped with the app |
| `licenses` | The licenses of Qt and its parts, also shipped with the app |
| `cmake` | A helper script of the build |

## License

ModelSwitcher is under the [MIT License](https://github.com/bveyseloglu/ModelSwitcher/blob/main/LICENSE). It uses [Qt](https://www.qt.io) under the LGPL v3; the [licenses](licenses) folder has the texts and the notices of the code in Qt.
