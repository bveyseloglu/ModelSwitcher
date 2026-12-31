# ModelSwitcher

Starts one tuned local model at a time for OpenCode. Run `bin\ModelSwitcher.exe`.

![The ModelSwitcher window with Mistral 5 Nano loaded: model list, write speed graph, and CPU, GPU and memory use](docs/screenshot.png)

More in [docs](docs/README.md): a user guide, all settings of the model lists, connecting OpenCode, and a guide for AI agents.

- **128K / 256K buttons** load that model. While a model is loaded, the other buttons are off, and its own button ejects it, just like **Eject**. The one you used last has a silver outline while no model is loaded.
- The list shows only the model you used last. **Expand all** shows the others, five at a time: scroll with the mouse wheel to see more. Loading a model closes the list again.
- **Eject** frees the memory. If a model is running, it asks first. Closing the window also ejects the model, without asking. It is off when no model is loaded.
- **Graph:** the write speed over the last 3, 5, 10 or 30 minutes (pick one under the graph), the speed right now, and the average over the time spent writing in that time. It drops to 0 while the model reads a prompt or waits.
- **CPU, GPU, Memory:** how much of the processor, the graphics card (NVIDIA or AMD) and the RAM is in use by all programs. These and the graph are updated every second.
- The window opens where you last left it. If that place is no longer on a screen, it opens in the default place.
- **Border:** yellow while a model is loading or ejecting. Then it flashes for a second: green when the model is ready, red when it failed. After ejecting, it just fades.
- **Info button** in the title bar: shows the version, the build date, the model list in use (as a path relative to the program), and the processor, graphics card and graphics memory of the PC. Its **GitHub** button opens the project's page in the browser.
- **Taskbar dot:** green while a model is running, yellow while one is loading, red otherwise. It can also show the average write speed of the last 3 minutes; that is off, set `kSpeedInDot` in `main.cpp` to turn it on.
- A loaded model stays loaded until you eject it. Idle unloading is set to off.
- In OpenCode, pick the same model under the ModelSwitcher provider. Each setup has its own port, so picking one that isn't loaded gives a connection error instead of an answer from the wrong model.

Loading a model also stops a server started by the old `start-...cmd` files (port 11436) and unloads Ollama's models. Ollama itself keeps running.

The speed on each button is the average write speed of that setup's last session, from loading the model to ejecting it. Only the time spent writing counts, and a session needs at least about 3 seconds of it. Until there is one, it is the `speed` from `models.json`: the average of three 512-token replies with the model's normal sampling and a prompt of about 1,000 tokens. For Swift-Qwen4 it is the 256K benchmark with normal sampling (128K was not measured), and for Mistral 5 Nano Ultra the speed in an OpenCode coding task.

The size under each model name is that of its model files in GB (10^9 bytes), including the lookup table for Qwen4. It is the `size` in `models.json`, typed in by hand. The small helper files (draft model, tokenizer, expert pack) are not counted.

## Model lists

Each computer can have its own model list, because the models, folders and graphics settings differ. When it starts, the app looks for `models.<computer name>.json` and uses `models.json` if there is none. `models.PDXII.json` is for the PC with the AMD card, `models.json` for the one with the NVIDIA card.

To add a computer, copy one of the lists, put the computer's name in the file name (`echo %COMPUTERNAME%` in a command prompt shows it), change the settings and build. Where this page says `models.json`, it means the list that the computer uses.

## Files

| Path | Contents |
|---|---|
| `models.json` | Everything about the models: names, sizes, speeds, ports, server commands, Strata's settings (`profile`) and the engine's program name (`process`). Each build copies it to `bin`. |
| `models.<computer name>.json` | The same for one computer, used there instead of `models.json`. |
| `bin\models*.json` | The copies the app reads when it starts. A change here works after a restart, but the next build replaces them, so make lasting changes in the originals. |
| `models\qwen4-q4` | Only on the PC with the NVIDIA card: extra files Strata needs for `qwen4:latest`. The large files are hard links, so they take no extra space. |
| `logs` | Output of each model server, the last speed of each setup (`speeds.json`; delete it to go back to the original speeds), the last used setup (`last-used.txt`) and the position of the window (`window-position.txt`) |

If a port or a model ID changes, change it in `%USERPROFILE%\.config\opencode\opencode.json` too.

## Build

Open `ModelSwitcher.sln` in Visual Studio 2022 or newer with the v143 build tools and the Qt VS Tools extension and build Release x64. It uses the default Qt version set in the extension (**Extensions > Qt VS Tools > Qt Versions**); that must be an MSVC x64 one, such as 6.10.1 `msvc2022_64`. The build also copies the Qt files into `bin`.
