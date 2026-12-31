# OpenCode

Every setup runs its own OpenAI-compatible server at `http://127.0.0.1:<port>/v1`. OpenCode needs one entry for each setup. ModelSwitcher doesn't write this file, so change it whenever the model list changes.

## The file

`%USERPROFILE%\.config\opencode\opencode.json`

If you already have one, add only the `modelswitcher` part to its `providers`. Make a copy of the file first.

```json
{
  "$schema": "https://opencode.ai/config.json",
  "model": "modelswitcher/qwen4-iq4xs-128k",
  "providers": {
    "modelswitcher": {
      "name": "ModelSwitcher",
      "package": "@ai-sdk/openai-compatible",
      "settings": {
        "baseURL": "http://127.0.0.1:11441/v1"
      },
      "models": {
        "qwen4-iq4xs-128k": {
          "name": "Qwen4 35B UD-IQ4_XS 128K (Strata)",
          "settings": {
            "baseURL": "http://127.0.0.1:11441/v1"
          },
          "capabilities": {
            "tools": true,
            "input": ["text", "image"],
            "output": ["text"]
          },
          "limit": {
            "context": 131072,
            "output": 8192
          }
        },
        "qwen4-iq4xs-256k": {
          "name": "Qwen4 35B UD-IQ4_XS 256K (Strata)",
          "settings": {
            "baseURL": "http://127.0.0.1:11442/v1"
          },
          "capabilities": {
            "tools": true,
            "input": ["text", "image"],
            "output": ["text"]
          },
          "limit": {
            "context": 262144,
            "output": 8192
          }
        }
      }
    }
  }
}
```

## What must match the model list

| In `opencode.json` | In the model list |
|---|---|
| Key under `models`, such as `qwen4-iq4xs-128k` | `id` of the setup |
| Port in the model's `settings.baseURL` | `port` |
| `limit.context` | `context` |
| `capabilities.input` | `"image"` only if the setup has vision (`profile.vision` in Strata, `--mmproj` in llama.cpp) |

The other fields:

- `name` is what OpenCode shows, for the provider and for each model.
- The `baseURL` of the provider is only the default. Each model has its own, because each setup has its own port.
- `limit.output` is the longest reply in tokens.
- `model` at the top is the default model, written as `modelswitcher/<id>`.

These field names are those of current OpenCode versions. Older instructions use `provider`, `npm` and `options` instead of `providers`, `package` and `settings`; don't mix the two. See the [OpenCode documentation](https://opencode.ai/docs/providers/).

## Use it

1. Load a setup in ModelSwitcher and wait until it is ready.
2. In OpenCode, select the same model and context size. OpenCode normally notices changes to the file by itself; if a new model doesn't show up, restart it.

Selecting a model in OpenCode does **not** load it. If another setup is loaded, you get a connection error, never an answer from the wrong model.

## Check the connection

With a setup loaded, this shows the ID that the server uses (replace the port):

```powershell
(Invoke-RestMethod http://127.0.0.1:11441/v1/models).data.id
```

It should be the same as the key in `opencode.json`. If this works but OpenCode doesn't, the mistake is in `opencode.json`.
