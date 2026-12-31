# Model lists

All models and their settings are in a JSON file. The app has no settings window. A frontier AI such as Claude can write and change the file for you: see the [setup guide](setup-guide.md).

## Which file is used

1. `models.<computer name>.json`, if there is one for this computer
2. otherwise `models.json`

Without either, or with an empty list (`[]`), the app shows how to set it up when it starts.

To see the computer's name, run `echo %COMPUTERNAME%` in a command prompt. Don't copy settings between computers without checking them: paths, engines and graphics settings differ.

The app reads the file **next to `ModelSwitcher.exe`** when it starts, so restart it after a change. Keep a copy of your list somewhere else.

If you build the app yourself, keep the list in the project folder instead. The build copies it next to the program; a change made only in `bin` is lost with the next build. Git ignores the lists, so it can't bring them back. The [example](models.example.json) isn't used by the app.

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
| `env` | Optional: extra environment variables |
| `profile` | Strata only: its settings. The app writes them to `logs\<id>.profile.json` before each start. |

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

Copy a setup of the same model family from this computer's list and change it, because `profile` has many settings that belong to one engine and one model. These values must agree within a setup:

| Value | Places |
|---|---|
| ID | `id`, `profile.model_name`, file name in `profile.log` |
| Port | `port`, the entry after `--port` in `args` |
| Context size | `context`, the entry after `--max-context` (Qwen4) or `--ctx` (Mistral 5 Nano) in `profile.args`, and in `profile.user_args` if it is there too |

`profile.port` is not the port in use; `--port` in `args` is. Leave it as it is. Keep `profile.idle_unload_s` at `0`, or Strata unloads the model by itself.

## Common changes

### Add a model

1. Find out which list this computer uses.
2. Copy a model with the same engine and change its fields. Set `process` to the program that holds the model.
3. Give every setup a new `id` and a port that no other setup in the list uses.
4. [Check the file](#check-your-changes) and restart the app; with the source code, build first.
5. Add the setups to [OpenCode](opencode.md).

### Change a port or an ID

Change it in all places of the table above (for llama.cpp: `--alias` and `--port` in `args`), then in [`opencode.json`](opencode.md). After a new ID, the recorded speed starts again and new log files are used.

### Remove a model

Delete its entry from the list and its setups from `opencode.json`. The model files stay on the disk.

### Add a computer

1. Copy [models.example.json](models.example.json), or the list of a similar computer, and name the copy `models.<computer name>.json`.
2. Change the paths and graphics settings for that computer.
3. Restart the app; with the source code, build first.

## Check your changes

In PowerShell, in the folder of the list. It prints every setup, or an error if the JSON has a mistake. The [setup guide](setup-guide.md#5-check-it) has a longer check that also finds wrong ports, IDs and paths.

```powershell
(Get-Content "models.$env:COMPUTERNAME.json" -Raw -Encoding UTF8 | ConvertFrom-Json) | ForEach-Object { $_.configs } | Format-Table id, context, port
```

Then load the setup once in the app. If it fails, see the [user guide](user-guide.md#when-something-goes-wrong).
