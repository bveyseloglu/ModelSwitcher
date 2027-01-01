# Model list

All models and their settings are in a JSON file. The app has no settings window. A frontier AI such as Claude can write and change the file for you: see the [setup guide](setup-guide.md).

## Where the file is

The file is `models.json`. Without it, or with an empty list (`[]`), the app shows how to set it up when it starts.

The app reads the file **next to `ModelSwitcher.exe`** when it starts, so restart it after a change. Keep a copy of your list somewhere else.

If you build the app yourself, keep the list in the project folder instead. The build copies it next to the program; a change made only in `bin` is lost with the next build. Git ignores the list, so it can't bring it back. The [example](models.example.json) isn't used by the app.

## Structure

The file is a list of models. Each model has one setup in `configs` for each context size.

```json
[
  {
    "name": "Example 12B",
    "variant": "Q4_K_M",
    "size": 7.4,
    "engine": "llama.cpp",
    "process": "llama-server.exe",
    "configs": [
      { "id": "example-128k", "context": 131072, "port": 11460 },
      { "id": "example-256k", "context": 262144, "port": 11461 }
    ]
  }
]
```

The setups are shortened here; [below](#example-llamacpp) is a complete one.

### Model

| Field | Meaning |
|---|---|
| `name` | Name in the list and in the status line |
| `variant` | Quantization or version, shown under the name |
| `size` | Size of the model files in GB (10^9 bytes), a number typed in by hand |
| `engine` | Name of the engine, only shown |
| `process` | File name of the program that holds the model in memory, such as `strata.exe`. The app waits until no program with this name is running before it loads a model. **If it is wrong, two models can end up in memory.** |
| `configs` | The setups. The window has one column for each context size that any model has, smallest first. The models can have different sizes; where one doesn't have a size, it shows a dash. |

### Setup

| Field | Meaning |
|---|---|
| `id` | Unique name without spaces, such as `qwen4-iq4xs-128k`. Also the name of its log files and the model ID in OpenCode. |
| `label` | Full name, shown in the question before ejecting |
| `speed` | Tokens per second shown until the app has measured it; `0` if unknown |
| `context` | Context size in tokens: 131072 is shown as 128K, 1048576 as 1M and 200000 as 200K. This is only for display; the engine gets it from its own arguments. |
| `port` | Port of the server. Every setup needs its own. |
| `health` | Path that answers without an error once the model is loaded: `/v1/models` for Strata, `/health` for llama.cpp |
| `status` | Path with the writing speed: `/status` for Strata, `/slots` for llama.cpp |
| `program` | The program to start |
| `args` | Its arguments, one list entry each. `"--port", "11441"` are two entries. |
| `env` | Optional: extra environment variables for the program, such as `"env": { "CUDA_VISIBLE_DEVICES": "0" }`. All values are text in quotes. |
| `profile` | Strata only: [its settings](#strata). The app writes them to `logs\<id>.profile.json` before each start. |

## Placeholders

| Placeholder | Becomes | Works in |
|---|---|---|
| `${NAME}` | The environment variable `NAME`, such as `${LOCALAPPDATA}` or `${USERPROFILE}`, with `/` instead of `\` | `program`, `args`, `env`, `profile` |
| `${APP}` | The folder that contains `logs`: that of the program, or the project folder if you build the app yourself | `program`, `args`, `env`, `profile` |
| `${PROFILE}` | The path of the written profile file | `args` |
| `${PATH}` | The search path, with its backslashes | `env`. Not in `profile`, where the backslashes break the JSON. |

Write paths with `/`. A `\` in JSON has to be doubled (`\\`).

## Example: llama.cpp

A complete setup, the first one in [models.example.json](models.example.json). Replace the paths, and set the performance options for your graphics card.

```json
{
  "id": "example-128k",
  "label": "Example 12B Q4_K_M 128K",
  "speed": 0,
  "context": 131072,
  "port": 11460,
  "health": "/health",
  "status": "/slots",
  "program": "C:/llama.cpp/llama-server.exe",
  "args": [
    "--model", "D:/models/example-12b-q4_k_m.gguf",
    "--alias", "example-128k",
    "--host", "127.0.0.1",
    "--port", "11460",
    "--jinja",
    "-c", "131072",
    "-np", "1",
    "-ngl", "99"
  ]
}
```

`-np 1` matters: the app reads the speed of the first slot only. Some versions of `llama-server` need `--slots` before `/slots` answers; without it, the model works but the graph stays at 0.

## Strata

The second model in [models.example.json](models.example.json) is a Strata setup for an AMD graphics card. `profile` has many settings that belong to one engine, one model and one computer, so don't type them in by hand:

- If this computer's list has a setup of the same model family, copy that one and change it.
- Otherwise use the file that Strata wrote for the model on this computer: `%LOCALAPPDATA%\Strata\launch\<model>-<context>.json`, after the model was started once with `strata launch`, or `%LOCALAPPDATA%\Strata\install\strata-<model>.json` from its installation. Its content is the `profile`.

In a copy of Strata's file:

1. Set `model_name` to the setup's `id` and `log` to `${APP}/logs/<id>.engine.log`.
2. Set `idle_unload_s` to `0` and `open_browser` to `false`.
3. In `cwd`, write `terminal/current` instead of `terminal/<version>`, so that it still works after an update of Strata.
4. Write the paths with `/`. Leave out `args_written` and `args_derived`, notes by Strata about its own options, and an `api_key` if there is one: the app doesn't send a key.

Take the other fields of the setup (`program`, `args`, `env`, `health`, `status`) from the example.

These values must agree within a setup:

| Value | Places |
|---|---|
| ID | `id`, `profile.model_name`, file name in `profile.log` |
| Port | `port`, the entry after `--port` in `args` |
| Context size | `context`, the entry after `--max-context` (Qwen4) or `--ctx` (Mistral 5 Nano) in `profile.args`, and in `profile.user_args` if it is there too |

`profile.port` is not the port in use; `--port` in `args` is. Leave it as it is. Keep `profile.idle_unload_s` at `0`, or Strata unloads the model by itself.

### Fields of `profile`

The app only fills in the placeholders; Strata reads the fields. This table was made from Strata 0.1.95 and has the fields that appear in setups for Qwen4 and Mistral 5 Nano. Other versions and models can differ.

| Field | Meaning |
|---|---|
| `exe` | The engine: `component:<name>` for one that Strata installed, or a path |
| `args` | Options of the engine, one list entry each; see below |
| `user_args` | Options that you set by hand. They win over `args` at every start. |
| `cwd` | Folder in which the engine starts |
| `lib_dirs` | Extra folders with libraries for the engine; usually empty |
| `backend` | Kind of graphics card: `cuda` (NVIDIA), `hip` (AMD) or `sycl` (Intel) |
| `arch`, `family` | The model family. It decides how Strata starts the engine. |
| `tokenizer` | Folder with the model's tokenizer |
| `model_name` | Name of the model in the API; the setup's `id` |
| `log` | Log file of the engine |
| `host`, `port` | Used only if `--host` and `--port` are missing in the setup's `args` |
| `open_browser` | `false`: Strata doesn't open its chat page |
| `idle_unload_s` | Unloads the model after this many seconds without a request; `0` is never |
| `sampling` | Values for requests that don't have their own: `temperature`, `top_p`, `top_k`, `min_p` |
| `effort` | Qwen4: how much the model thinks if the request doesn't say: `off`, `low`, `high` or `xhigh` |
| `thinking`, `ui_thinking_written` | Qwen4: both `off` if `effort` is `off`, otherwise both `on`. Change them together with `effort`. |
| `drafting` | Which drafter Strata uses to guess the next tokens, so that it writes faster: `auto`, `mtp`, `dflash2` or `off`. Not every model has each of them, so keep the value from Strata's file. |
| `qwen4_mtp` | Qwen4: path of the model's own drafter (MTP). Without it, MTP is off. |
| `qwen4_mtp_mode` | `on`, or `auto` to let Strata decide at the start |
| `qwen4_mtp_spec` | The drafter's `--spec` value, 3 by default. It replaces the one in `args`. |
| `nemochonk_dmtp5` | Mistral 5 Nano: path of its drafter. Strata makes `--dmtp5` from it at every start; without it, the drafter is off. |
| `vision` | Reads pictures, together with `--vision` in `args`: `exe` (the reader; its path has the engine's version and the backend in it), `mmproj` and `model` (files), `gpu` (`false` uses the processor), `max_tokens` (the most tokens for a picture) and `threads` (of the processor) |
| `state_epoch` | Which generation of Strata's defaults the file was made with. Keep it. |
| `shape_title`, `nemochonk_plan`, `launch_set`, `ui_effort_base` | Notes by Strata: a name for error messages, the planned use of memory, and what its launcher was told. They can be left out. |

The engine options in `profile.args` that you are most likely to change for Qwen4:

| Option | Meaning |
|---|---|
| `--max-context` | Context size in tokens |
| `--vram-reserve-mib` | Graphics memory in MiB that stays free for other programs. Strata can raise a low value in `args`; to set it yourself, put it in `user_args`. |
| `--kv` | Format of the conversation memory. `int8` needs half the memory of `fp16`, `q4_0` half of `int8`, with slightly lower precision. |
| `--kv-resident` | Keeps only this many tokens of the conversation memory on the graphics card and all of it in the RAM, which leaves more room for the model |

Mistral 5 Nano has other options, such as `--ctx` for the context size. `strata.exe --help` in the engine's folder under `%LOCALAPPDATA%\Strata\components` lists the options for Qwen4.

## Common changes

### Add a model

1. Copy a model with the same engine and change its fields. Set `process` to the program that holds the model.
2. Give every setup a new `id` and a port that no other setup in the list uses.
3. [Check the file](#check-your-changes) and restart the app; with the source code, build first.
4. Add the setups to [OpenCode](opencode.md).

### Change a port or an ID

Change it in all places of the table above (for llama.cpp: `--alias` and `--port` in `args`), then in [`opencode.json`](opencode.md). After a new ID, the recorded speed starts again and new log files are used.

### Remove a model

Delete its entry from the list and its setups from `opencode.json`. The model files stay on the disk.

### Use another computer

Each computer needs its own `models.json`, because paths, engines and graphics settings differ.

1. Copy [models.example.json](models.example.json), or the list of a similar computer, to the other computer and name the copy `models.json`.
2. Change the paths and graphics settings for that computer.
3. Restart the app; with the source code, build first.

## Check your changes

In PowerShell, in the folder of the list. It prints every setup, or an error if the JSON has a mistake. The [setup guide](setup-guide.md#5-check-it) has a longer check that also finds wrong ports, IDs and paths.

```powershell
(Get-Content models.json -Raw -Encoding UTF8 | ConvertFrom-Json) | ForEach-Object { $_.configs } | Format-Table id, context, port
```

Then load the setup once in the app. If it fails, see the [user guide](user-guide.md#when-something-goes-wrong).
