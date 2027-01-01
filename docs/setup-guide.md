# Setup guide for AI agents

For an AI agent that sets up ModelSwitcher on a user's computer: it writes the model list and connects OpenCode. It is also the guide for later changes, such as adding a model. The user normally starts this with the prompt from the **Copy Prompt** button ([setup-prompt.txt](setup-prompt.txt)), which names the application's folder.

People can follow it too: the steps are the same by hand.

## Rules

1. **Look, don't guess.** Every path in the list must exist, and every engine option must be in the `--help` of the installed version.
2. **Ask before** downloading or installing anything, loading a model, closing a program, or changing a file outside the application's folder.
3. **Copy an existing file before changing it**, for example to `opencode.json.bak`. If there is a copy already, choose another name.
4. **Keep private things private.** `opencode.json` can hold API keys: don't print the file.
5. **Suggest first, write second.** Show the user the models and context sizes you suggest, and wait for the answer.
6. Don't change `docs\models.example.json`; a new version of the app replaces it.

## 1. Find the right folder

| The folder has | It is | Put the model list | Afterwards |
|---|---|---|---|
| `ModelSwitcher.exe` | The app | Next to `ModelSwitcher.exe` | Restart the app |
| `CMakeLists.txt` | The source code | Next to `CMakeLists.txt` | Build, then restart the app; see [CLAUDE.md](https://github.com/bveyseloglu/ModelSwitcher/blob/main/CLAUDE.md) |

If you are in the `bin` folder of the source code, go one folder up: the next build replaces the list in `bin`.

The name of the list is `models.json`. If it exists already, the user has a setup. Add to it or change it instead of starting over, and make a copy of it first. If it was made for another computer, the paths, engines and settings in it may not fit this one: check each of them.

## 2. Look at the computer

Processor, memory and graphics cards. `Win32_VideoController` is wrong above 4 GB, so this reads the registry:

```powershell
Get-CimInstance Win32_Processor | ForEach-Object { "$($_.Name): $($_.NumberOfCores) cores" }
'{0:N0} GB RAM' -f ((Get-CimInstance Win32_ComputerSystem).TotalPhysicalMemory / 1GB)
Get-ItemProperty 'HKLM:\SYSTEM\CurrentControlSet\Control\Class\{4d36e968-e325-11ce-bfc1-08002be10318}\0*' -ErrorAction SilentlyContinue |
    Where-Object 'HardwareInformation.qwMemorySize' |
    ForEach-Object { '{0}: {1:N1} GB' -f $_.DriverDesc, ($_.'HardwareInformation.qwMemorySize' / 1GB) }
```

Then find:

- **Engines:** `llama-server.exe` (llama.cpp) or Strata. Look in `PATH` and the usual program folders, or ask the user. Run `llama-server --version`, `--list-devices` and `--help`: the build must support the graphics card (CUDA for NVIDIA, Vulkan or ROCm for AMD).
- **Models:** `.gguf` files. Ask the user where they keep them before searching whole disks. Files split into parts (`-00001-of-00003.gguf`) belong together; the engine gets the first part. A `mmproj` file next to a model adds vision.
- **OpenCode:** `opencode.json` or `opencode.jsonc` in `%USERPROFILE%\.config\opencode`.

If there is no engine or no model, tell the user what would suit the hardware, with the size of the download and the official source, and let them decide.

## 3. Choose the settings

ModelSwitcher runs one model at a time, so each may use almost all of the memory.

- **Context sizes:** choose what suits each model; they don't need the same ones. The window has one column for each size that any model has, so use **at most three different sizes in the whole list**. More sizes work too, but make the window wider. 128K and 256K are usual for coding, but use smaller ones if the models or the memory need it. Never go above the model's own limit; the engine prints it when it loads the model (`n_ctx_train` in llama.cpp).
- **Memory:** the model file, the context and some working memory must fit. The context can take many gigabytes. Leave about 1 GB of graphics memory for Windows, more if the screen is large.
- **Model larger than the graphics memory:** put a part of it in the RAM. For mixture-of-experts models, keep all layers on the card and move experts to the processor (`--n-cpu-moe` in llama.cpp); for others, lower `-ngl`.
- **Same model, two sizes:** the larger context often needs more of the model in the RAM, so the two setups can need different values.
- **`-np 1`** for llama.cpp, always: the app reads only the first slot.
- **`--jinja`** for llama.cpp, so that OpenCode's tools work.

For Strata, start from a setup that already works on this computer, or from the file that Strata wrote for the model; [Strata](model-lists.md#strata) says where it is and what to change. The `profile` belongs to one engine and one model; don't make one up.

## 4. Write the model list

Start from [models.example.json](models.example.json), a complete list with a llama.cpp model (two setups) and a Strata model (one setup). Keep only what you need. [Model list](model-lists.md) explains every field. These matter most:

- `process` is the file name of the program that holds the model in memory. If it is wrong, two models can end up in memory.
- `id`, `port` and the context size appear in the fields **and** in `args`. They must agree.
- Every setup needs its own `id` and its own `port`. The range from 11440 to 11499 is a good choice; avoid 11434 (Ollama) and 11436 (the app stops a `llama-server` there).
- `--host` is `127.0.0.1`, so that other computers can't reach the model.
- `size` is a number in GB (10^9 bytes); `speed` is `0`, as the app measures it.
- Write paths with `/`, and save the file as UTF-8. In Windows PowerShell 5.1, `>` can write UTF-16, which the app can't read.

## 5. Check it

Run this in the folder of the list. It lists the setups, then every problem it finds:

```powershell
$list = Get-Content models.json -Raw -Encoding UTF8 | ConvertFrom-Json
$setups = $list | ForEach-Object { $_.configs }
$setups | Format-Table id, context, port, label
function Get-Argument($setup, $name) { $i = [array]::IndexOf($setup.args, $name); if ($i -ge 0) { $setup.args[$i + 1] } }
function Expand-Name($text) { [regex]::Replace($text, '\$\{(\w+)\}', { param($m) [Environment]::GetEnvironmentVariable($m.Groups[1].Value) }) }
$setups | Group-Object id | Where-Object Count -gt 1 | ForEach-Object { "ID used twice: $($_.Name)" }
$setups | Group-Object port | Where-Object Count -gt 1 | ForEach-Object { "Port used twice: $($_.Name)" }
if (@($setups.context | Select-Object -Unique).Count -gt 3) { 'More than three context sizes: the window gets wider' }
foreach ($setup in $setups) {
    if ((Get-Argument $setup '--port') -ne "$($setup.port)") { "--port differs: $($setup.id)" }
    if (-not (Get-Command (Expand-Name $setup.program) -ErrorAction SilentlyContinue)) { "Program not found: $($setup.id)" }
    if ($setup.profile) {
        if ($setup.profile.model_name -ne $setup.id) { "model_name differs: $($setup.id)" }
    } else {
        if ((Get-Argument $setup '--alias') -ne $setup.id) { "--alias differs: $($setup.id)" }
        if ((Get-Argument $setup '-c') -ne "$($setup.context)") { "-c differs: $($setup.id)" }
        $model = Get-Argument $setup '--model'
        if (-not $model -or -not (Test-Path (Expand-Name $model))) { "Model file not found: $($setup.id)" }
    }
}
```

It expects the long names `--model`, `--alias` and `--port`, and `-c`, as in the example.

## 6. Connect OpenCode

Follow [OpenCode](opencode.md): one entry in the `modelswitcher` provider for each setup. The key is the setup's `id`, and its `baseURL` has the setup's port.

- Copy the file first, then add or change **only** the `modelswitcher` provider. Keep all other providers and settings.
- An existing file can start with a UTF-8 BOM or have comments (JSONC). Strict JSON readers reject both. Edit such a file as text, so that the comments stay.
- Follow the field names that the installed OpenCode version uses. If the file already has a provider in another style, use that style.
- Change the default model (`model` at the top) only if the user wants it.
- Afterwards, check that the file can still be read and that every `id` and port matches the model list.

If OpenCode isn't installed, skip this step and say so. Any program that can use an OpenAI-compatible server works with the address `http://127.0.0.1:<port>/v1`.

## 7. Test it

A valid file doesn't prove that a model starts. Ask the user to do this, or to let you do it, as it fills the memory:

1. Restart ModelSwitcher. The models are in the window now.
2. Click a setup and wait until its button is green.
3. Ask for a short answer (replace the port and the ID):

   ```powershell
   $body = @{ model = 'example-128k'; max_tokens = 200; messages = @(@{ role = 'user'; content = 'Say hello.' }) } | ConvertTo-Json -Depth 5
   (Invoke-RestMethod http://127.0.0.1:11460/v1/chat/completions -Method Post -ContentType 'application/json' -Body $body).choices[0].message
   ```

4. Test the largest context of each model too: it needs the most memory. If it fails or is very slow, the reason is usually in `logs\<id>.log`; put less on the graphics card.
5. Select the same model and context size in OpenCode and ask something.

## 8. Report

Tell the user which models and sizes are set up and why, which files you changed and where the copies are, what you tested and what you didn't, and what is left to do. Mention that closing ModelSwitcher ejects the model, and that selecting a model in OpenCode doesn't load it.
