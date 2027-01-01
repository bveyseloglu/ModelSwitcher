# User guide

ModelSwitcher starts one local AI model at a time, with settings made for your computer, so that OpenCode can use it. Only one model fits in memory, so loading a model first removes the previous one.

## Set it up

Without a model list, the window says "No models available", and the app shows a dialog when it starts. The easiest way is to let a frontier AI such as Claude do it. Click **Copy Prompt** and paste the prompt into an AI agent that can work with files, such as Claude Code. The prompt says where the app is, so the agent can be open in any folder. The AI looks at your computer, suggests settings, and writes the model list and the OpenCode configuration. Then start the app again. The dialog comes back at every start until there is a model; **Exit** closes the app, which reads the model list only when it starts.

You can ask the AI again later, for example to add a model or to change a context size. Restart the app after each change.

To do it by hand, follow the [setup guide](setup-guide.md) yourself. **Open Docs** in the dialog opens the folder with these pages.

## First use

1. Start `ModelSwitcher.exe`.
2. Click a speed button next to a model. Each button is one context size (such as 64K, 128K or 1M tokens): how much text the model can take into account at once.
3. Wait until the status line says that the model is ready and its button is green.
4. Pick the same model and context size in OpenCode. If they aren't there yet, see [OpenCode](opencode.md).

Keep the window open (minimized is fine) while you use the model. **Closing it ejects the model without asking.**

## The window

- **Model list:** shows the model you used last. **Expand all** shows the others. With more than five models, scroll the list with the mouse wheel or the bar on its right edge, which appears while you scroll or point at it.
- **Speed buttons:** one column for each context size. A dash means that the model isn't set up for that size. The number is the average writing speed in tokens per second in that setup's last session, from loading the model to ejecting it. Only the time spent writing counts, and a session needs at least about 3 seconds of it. Before the first session it is a measured or estimated value from the model list; 0 means that it is not known yet. A silver outline marks the setup you used last.
- **Graph:** the writing speed over the last 3, 5, 10 or 30 minutes. It is 0 while the model reads your prompt or waits.
- **CPU, GPU, Memory:** what all programs on the computer use together. A dash means that there is no reading.
- **Status line:** what the app is doing, or why something failed. Point at it to read a text that doesn't fit.
- **Eject:** removes the model from memory. If the model is running, the app asks first. The green button of the running model does the same.
- **Info button** (the i in the title bar): shows the version, the build date and the model list in use (**Config**, relative to the folder of the program), and the processor, graphics card and graphics memory of the **PC**. **Licenses** opens the folder with the licenses of the app and of Qt. **GitHub** opens the project's page in the browser.

The window opens where you last left it.

The app keeps its data in the folder `logs`: the output of each model server, the last speeds, the setup you used last and the position of the window.

## Colors

The window's border is yellow for as long as a model is loading or ejecting, and flashes for a second when the model is ready or has failed. The dot next to the status line and the dot on the taskbar button keep showing it.

| Status | Border | Dot in the window | Dot on the taskbar |
|---|---|---|---|
| Preparing, loading or ejecting | Yellow, stays on | Yellow, blinking | Yellow while loading, otherwise red |
| Ready | Green flash | Green | Green |
| Failed | Red flash | Red | Red |
| No model loaded | No flash, the yellow fades | Gray | Red |

## When you load a model

1. **Preparing:** the app stops its previous model, unloads the models of Ollama and waits until no other model program is running. Ollama itself keeps running. A `llama-server` on port 11436 is stopped too.
2. **Loading:** the model's server starts and reads the model into memory. The status line counts the seconds. To cancel, click **Eject**.
3. **Ready:** the server answers. The model stays loaded until you eject it or close the app.

## When something goes wrong

Your AI can help here too: open the application's folder in it and give it the message.

| Message or problem | What to do |
|---|---|
| "Another model is still running: ..." | A model program that this app didn't start is still open. Close it, then try again. The app waits 30 seconds for it. |
| "Port ... is already used by another program." | Close the program that uses the port, or [change the port](model-lists.md#change-a-port-or-an-id). |
| "The model server could not start: ..." | The path in `program` is probably wrong. Check the [model list](model-lists.md). |
| "... stopped. ..." | The server closed by itself. The message ends with the last line of its log; the rest is in `logs\<id>.log` and, for Strata, `logs\<id>.engine.log`. Often a model file is missing or there isn't enough memory. |
| "... did not finish loading in 5 minutes." | Look in the same logs. |
| "...models.json could not be read. ..." | The model list has a mistake. See [Check your changes](model-lists.md#check-your-changes). |
| "... could not be written." | The app needs to write to the folder `logs` next to it. Move the app to a folder where you can create files. |
| OpenCode reports a connection error | The model selected in OpenCode isn't the one that is loaded. Select the same model **and** context size in both. |
| The wrong speed is remembered | Close the app and delete `logs\speeds.json`. All buttons go back to the speeds of the model list. |
| The window should go back to the default place | Close the app and delete `logs\window-position.txt`. |
