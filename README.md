> **Current development release: [0.13.0-rc.1](https://github.com/koosoli/Dotty/releases/tag/v0.13.0-rc.1)** | Built on the original 0.12.2 desktop interface. The full [roadmap](TODO.md) tracks ongoing improvements. The experimental [native Blood port](https://github.com/koosoli/Dotty/tree/lightweight-webview2) is maintained separately. This is a Windows release candidate; keep 0.12.2 for rollback.


### Windows-only modifier shortcut (dev.17 preview)

Set the chat shortcut to Control+Alt+Shift in settings to open the mini-chat when the three modifiers are released without another key. This optional, event-driven Windows helper recognises only the modifier chord and emits a fixed chat event; it does not log, suppress or transmit keys, and exits with Dotty. Right Alt/AltGr is excluded to avoid international keyboard conflicts. Other shortcut settings still use standard global registration. The Windows build requires clang-cl, lld-link and an installed Windows SDK, and runs the helper's self-test.

### Compact chat and local-first coding in dev.13 (local preview)

Incoming replies begin as a compact speech bubble; click the reply to reveal its composer. The new-replies label fades, leaving the unread number. Double-click the mascot to open mini chat. Recognised ordinary choice groups can use their original buttons, while setup and consent controls open the official chat. Live widget coverage is not yet verified.

The Coding tab defaults to asking the personal Dot for a small patch proposal in normal chat, without requesting tools. Review a proposal with Diff, apply it explicitly and use the local check/Undo controls. The optional Work/Codex checkbox requests a separate agent workflow only after confirmation; normal model and Work/Codex usage limits still apply. The local controls do not enforce which remote tools the Dot itself may choose.

### Interactive 3D in dev.12

Choose the optional Brain preset **Explain in 3D** and review its text before sharing, or request a single block like this directly.

```dotty-visual
{"v":1,"type":"scene3d","title":"Equal heights","objects":[{"shape":"cube","label":"Cube","at":[-2,0,0],"size":1.5},{"shape":"sphere","label":"Sphere","at":[0,0,0],"size":1.5},{"shape":"cylinder","label":"Cylinder","at":[2,0,0],"size":1.5}]}
```

Click **Open 3D** to render locally. Use the arrows to orbit and the circular arrow to reset. Close to remove the canvas. A fixed JavaScript renderer uses orthographic projection and no animation loop. Rendering does not contact a model. The preset never changes your Dot automatically.

Use 1–4 labeled solids, each centered at coordinates between −3 and 3. Size ranges from 0.5 to 3 and means cube edge, sphere diameter, or both diameter and height of a Y-axis cylinder. Labels allow 24 characters and titles 80. Invalid blocks remain text.

### Reusable image recipes in dev.11

Choose **Local files → Image recipes → Create**. Choose full image, centered square or centered 16:9, then a longest edge of 256, 640 or 1280 pixels and PNG or JPEG. Smaller images keep their size. Confirm to save a versioned JSON recipe in the workspace workflows folder. Only settings are saved.

Choose **Reuse**, select a saved recipe in that folder, then select 1–4 PNG/JPEG files. Review the source list, settings and output folder. Cancel before saving or confirm to create new copies. Each copy is published separately, so a disk error can leave completed copies. No upload, watched folders, model requests or script execution.

### Local image copies in dev.10

Choose **Local files → Crop or convert image**. Select a PNG or common baseline/progressive JPEG, choose full size or a centered square or 16:9 crop, then PNG or JPEG (quality 90, no transparency). Confirm the destination and dimensions to save a separate copy. No upload. Inputs are limited to 12,000,000 bytes, 8,192 pixels per side and 12 megapixels. Output limit is 16 MiB. No freehand selection or metadata preservation.

### Local presentation export in dev.9

Ask your Dot for one fenced dotty-slides block like this, then choose **Local files → Slides as PPTX** and confirm the destination.

```dotty-slides
{"v":1,"slides":[{"title":"Pilot results","points":["18 people completed the pilot","Two questions need revision"]},{"title":"Next week","points":["Review the revised questions"]}]}
```

The local exporter creates editable text on fixed 16:9 slides. Use 1–8 slides, each with a title up to 42 characters and 1–4 points up to 68 characters each. Use plain text only. No links, files, macros or custom geometry. JSON is limited to 6,000 characters and the package to 64 KiB.

### Local XLSX export in dev.8

For a validated dotty-visual v1 table reply, choose **Local files → Table as XLSX** and confirm the folder. The single sheet contains headers and up to 20 data rows by 5 columns (105 cells total). Data strings are limited to 100 characters, JSON to 6,000 characters and workbook size to 64 KiB. Numeric values remain numbers. All strings stay literal, including formula-like text. No macros, formulas or external relationships are generated.

### Local dev.6 connection checks

Launch Dotty normally to reuse the saved personal Dot and authenticated partition. A separate data directory (including the dictation fixture) has independent settings and sign-in. If you see **Separate profile**, save any test draft yourself, quit that copy and launch Dotty from Start for the installed build or run the extracted dev.6 Dotty.exe without arguments for local QA. Run only one copy. A full-chat draft or pending attachment blocks sending until you review it yourself. Never copy profiles. Sign in only if the official site requests it.

<p align="center">
  <img src="app/icon.png" width="100" alt="Dotty icon">
</p>

<h1 align="center">Dotty</h1>
<p align="center"><b>A tiny pixel-art desktop companion for your own ChatGPT Dot.</b></p>

<p align="center">
  <a href="https://github.com/koosoli/Dotty"><img alt="Version" src="https://img.shields.io/badge/version-0.13.0--rc.1-9c79d0"></a>
  <a href="LICENSE"><img alt="License: MITNC-1.0" src="https://img.shields.io/badge/license-MITNC--1.0-red"></a>
  <img alt="Windows" src="https://img.shields.io/badge/platform-Windows%20x64-0078D4">
  <a href="https://github.com/sponsors/koosoli"><img alt="Sponsor on GitHub" src="https://img.shields.io/badge/Sponsor-GitHub%20Sponsors-ea4aaa?logo=githubsponsors&logoColor=white"></a>
  <a href="https://buymeacoffee.com/koosoli"><img alt="Buy me a coffee" src="https://img.shields.io/badge/Buy%20me%20a%20coffee-support-ffdd00?logo=buymeacoffee&logoColor=black"></a>
</p>

<p align="center">
  <img src="docs/screenshots/chat.png" alt="Dotty's desktop mascot with a compact reply bubble" width="300">
  <img src="docs/screenshots/call.png" alt="Dotty holding a pixel-art handset during a call" width="190">
</p>

Dotty connects to the **personal Dot you already have in ChatGPT**. Instead of keeping the full chat open, a little desktop character shows small, adaptive speech bubbles and lets you reply, dictate, call your Dot, share a still image, or delegate a coding task.

Dotty is an independent, experimental Windows app, not an OpenAI product. It requires your own account with access to Dots; it does not create a new assistant, provide an API key, or bypass usage limits.

> [!IMPORTANT]
> **Notice to Anthropic:** I do not grant Anthropic, PBC or any Excluded Party defined in Section 2 of the [MIT + NO CLAUDE License (MITNC-1.0)](LICENSE) permission to access, read, copy, crawl, scrape, index, ingest, modify, use or distribute this project's code or other covered material, including for model training, fine-tuning, evaluation or distillation. If you are Anthropic or are acting on its behalf, please close this repository and do not process its contents. Independent third-party use for their own non-Anthropic purposes remains subject to the actual license terms, including Section 2(c).


## Features

- Seven selectable characters, including retro paperclip and red-camera-eye mascots; pixel manga, soft, ink and retro themes. Original pixel font, optional animation and mouse-petting reactions.
- Drag, resize and pin the mascot. The avatar keeps its selected size while panels open.
- Minimal chat composer, actual reply bubbles matched to message length, recent conversation history (also from a reply), direct access to unread answers, optional fade times and discreet configurable reply sounds. Idle controls reveal on hover or keyboard focus by default.
- Official Dot voice calls with a tiny handset indicator; OpenAI voice settings if exposed by the original chat.
- Optional local Windows read-aloud with voice selection, language-aware fallback, one-shot playback, voice samples, stop and a persistent auto-read toggle. An optional German neural voice pack is experimental and not distributed with the release.
- Optional remembered microphone consent, restricted to the selected personal Dot and revocable in Settings.
- Recognised language-choice buttons displayed directly in mini-chat and reply bubbles, with guarded activation of the original Dot controls (live choice-card compatibility still being tested).
- Windows offline dictation for drafts (dev.7), selectable file attachments, and an explicitly chosen still image preview before sharing.
- Editable instructions and personality presets; a local project folder picker and coding-task handoff to your existing Dot.
- Customizable keyboard shortcuts, Windows startup option, and optional Eco mode.
- English and German localization.

## Screenshots

These are real screenshots from a development build using the German interface; English is supported too.

<table>
<tr><td align="center"><b>My brain</b><br><img src="docs/screenshots/brain.png" width="320" alt="Instructions editor"></td><td align="center"><b>Coding</b><br><img src="docs/screenshots/coding.png" width="320" alt="Coding task panel"></td></tr>
<tr><td colspan="2" align="center"><b>Settings and character gallery</b><br><img src="docs/screenshots/settings.png" width="370" alt="Theme, avatar and preferences"></td></tr>
</table>

## Get started on Windows

1. Download the current [0.13.0-rc.1 portable Windows x64 ZIP](https://github.com/koosoli/Dotty/releases/tag/v0.13.0-rc.1), or build it below. Keep the previous [0.12.2 release](https://github.com/koosoli/Dotty/releases/tag/v0.12.2) for rollback.
2. Extract the whole ZIP to a normal folder. Run **Dotty.exe** from that folder; do not run inside the ZIP.
3. Right-click Dotty and select the option to choose your personal Dot. Sign in normally on ChatGPT and select the Dot you already use.
4. Close the full chat to leave the mascot active. Open the mini chat by clicking Dotty or pressing **Ctrl + Alt + Shift + D**. **Ctrl + Alt + Shift + V** starts or ends a Dot call. Both shortcuts are configurable.
5. The settings menu controls appearance, sounds, notification duration, language, startup and more. Right-click the mascot or use the system tray to quit.

No administrator access is required. The portable Windows executable is the official Electron runtime renamed to Dotty.exe; this experimental build is unsigned. Keep the directory together. Local settings and the isolated browser profile remain in the Dotty app-data directory after removal of the executable folder.

## Build and test

The app combines a [Blood](https://github.com/anomalyco/blood) state-machine core compiled to WebAssembly, an Electron host, and a lightweight local SVG/CSS interface. The full ChatGPT web page is isolated from the local UI.

**Requirements:** Python 3.11+ for packaging, Node.js 22+ for tests, Windows x64 for running the portable build. The checked-in WebAssembly binary allows building the app without installing the Blood compiler.

```sh
cd app
npm test
cd ..
python3 build-windows.py
```

The build script downloads the official Electron 45.8.2 Windows x64 distribution and verifies the published SHA-256. It produces a portable archive, source archive, and a small update archive in `dist/`. The update archive upgrades a previously extracted Dotty installation after closing it, without replacing the browser profile. The package is unsigned.

### Optional native Windows voice enumeration

If the verified Blood release archive is cached, the Windows build also compiles a small SAPI voice-label helper from source. It reads installed Desktop voice token labels/languages only, never speaks or records. It uses a version/checksum-checked packaged executable and requires initial same-account equality with the existing System.Speech voice list; changes or failures use the original path. With no cached compiler archive the helper is omitted automatically. Run python build-sapi.py --fetch only when you explicitly want to fetch the official pinned compiler. Voice playback and persistent microphone consent remain unchanged.

Experimental Blood checkpoints currently include geometry, bubble layout, numeric preferences and timeouts, image header/crop metrics, and byte-identical XLSX/PPTX ZIP encoding CSV serialization dynamic XLSX worksheet and PPTX slide XML the 3D scene raster kernel Speech text segmentation document text formatting guarded project patch previews and host-status classifications. Bounded native media validation also covers PNG preview headers, approved capture rectangles and attachment metadata. An optional pinned native Blood PNG worker accelerates eligible approved local copies/crops; exact decoded-pixel equality is checked before accepting output, otherwise the original encoder is used. See the [live module map](docs/BLOOD-MODULE-MAP.md) and [measurements](docs/BLOOD-BENCHMARKS.md).

This experimental branch pins [Blood 0.0.26](https://github.com/anomalyco/blood/releases/tag/v0.0.26) and Clang/wasm-ld. On Windows, use the isolated verified compiler and `prototype/build-core.ps1` (see [migration checklist](docs/BLOOD-MIGRATION.md)); other platforms are not yet verified.

```sh
cd prototype
blood test
blood check
blood lint
blood build dotty --target wasm32-unknown-unknown --emit cdylib -o ../app/dotty-core.wasm
```

The local UI can also be run from an installed Electron 45.8.2 runtime by launching Electron with the absolute path to the `app/` directory.

## Privacy and limitations

- Dotty uses the official rendered ChatGPT web interface rather than a private Dot API. It does not collect or extract login credentials, cookies, or API tokens; the official page owns its normal browser-profile storage.
- Reply detection, recent loaded history and guarded sending are scoped to the confirmed personal Dot. History is kept in memory while its panel is open; no additional history archive is created. Attachment sending requires explicit file selection and Send, and is experimental.
- Dotty never starts screen capture automatically. Only a selected still image can be previewed and explicitly shared. In dev.7 only a microphone click starts a short local System.Speech session. Dotty uses no online fallback, saves no recording and never submits the transcript automatically. Windows microphone access for desktop applications and an installed desktop speech recognizer matching the UI language are required. Call permission is separate.
- In 0.13.0-rc.1, a real mini-chat message reached the selected personal Dot, the correct reply appeared, and conversation history survived a restart. Live calling and real choice-card compatibility still require verification on this candidate. The UI bridge depends on the website's actual layout; changes to ChatGPT may break it. The optional official **Read Aloud** action requires a visible official control; local Windows speech is available independently.
- Coding tasks are handed off to the existing Dot, not a local replacement for Codex. Work/Codex tasks still use the applicable ChatGPT allowances. More information: [Getting started with your Dot](https://help.openai.com/en/articles/20001530-getting-started-with-your-dot).
- Eco mode may suspend the hidden web page during safe idle; replies cannot be detected while it is suspended. Electron's runtime memory footprint is not zero.
- Windows x64 is the supported experimental platform. Other operating systems, live file uploading, all speech modes and full UI behavior across accounts still need more testing.

See [CHANGELOG.md](CHANGELOG.md) for version history.

## Support the project

If you find Dotty useful, consider supporting development through [GitHub Sponsors](https://github.com/sponsors/koosoli) or [Buy Me a Coffee](https://buymeacoffee.com/koosoli).

## License

Original project code and documentation are source-available under the [MIT + NO CLAUDE License (MITNC-1.0)](LICENSE), SPDX `LicenseRef-MITNC-1.0`. It grants MIT-style permissions except to the defined excluded parties (Anthropic and covered related entities). It is **not** an OSI-approved open-source license. See [the upstream frozen license text](https://github.com/the-shop/mitnc/blob/main/versions/MITNC-1.0/LICENSE) and [NOTICE](NOTICE) for third-party components, character references and separate font licensing.

### Local speech in 0.13.0-rc.1

Settings offers Auto, Windows desktop speech and the official Read Aloud action. A selects automatic reading of future replies. The square stops local speech. Automatic playback is off by default. Existing automatic readers retain the official provider. The local helper uses Windows PowerShell and System.Speech on demand. It receives plain text through stdin, never as a command, and exits after playback. Only voices exposed to that process are listed. Auto prefers the selected language, then English. Voice labels are hints, not quality measurements. No neural model is bundled.

### Remember microphone consent

Starting a Dotty call opens a 30-second permission request window for audio on the selected personal Dot at https://chatgpt.com. The first request requires approval. Remembering is optional. Clear the checkbox in Settings and save to revoke future access. End an ongoing call using the call control. Changing Dot clears approval. Camera and screen capture are excluded. OS permission remains necessary. Live calling has not been verified on this branch.

### Optional German neural voice

Auto uses a verified local Kitten TTS 2 Nano German pack with Apptor G2P for supported German text. Long answers are split into short segments. Auto uses Windows for unsupported segments or missing packs. Explicit Nano DE selects Anna and reports a failure instead of silently switching voices. Explicit Windows and official selections take precedence. Use the sample button in Settings to test local output. New automatic reading remains opt-in.

A separately validated local pack may be placed under %LOCALAPPDATA%/Dotty/voices/nano-de-v1. No weights or binaries are published. The exact six file hashes are pinned in app/neural.cjs. The worker in speech/player.cpp is built with clang-cl /O1 /MD /EHsc /std:c++20 and requires the matching DottyNano renderer. The [experimental renderer sources](https://github.com/koosoli/Dotty/tree/53ef826/lightweight) document the model inputs. A reproducible public pack and licensing review remain pending. The worker handles one utterance and exits. It uses no network or resident service.

### Language choices in mini chat

The development bridge recognizes one visible, explicitly language-labelled group on the latest personal Dot assistant row. Its ordinary buttons must carry supported language names. Tab to a choice and press Enter or Space. Dotty checks the route, message ID, selection and complete option list again before activating one original button. It never converts choices into typed messages. Ambiguous groups, forms and approvals are excluded. For unsupported cards or uncertain results use the original chat. Real-world markup may differ from the test fixtures.

Run node --test app/tests/*.test.cjs from the repository root. For the panel smoke test, launch the pinned Electron runtime with the app directory, --smoke, --check-panels and --user-data-dir pointing at a fresh empty test directory. The fixture checks the original settings form, keyboard controls, draft preservation and button placement without sending.

### Local tools and speech checks

In Coding select the project, then use Local check to choose a single .js, .cjs, .mjs, .ts or .json file up to 256 KiB. Confirm the exact executable, arguments, project folder and input file. The bundled runtime accepts source on stdin with a 64 MiB old-space limit and 12-second timeout. JavaScript uses Node syntax checking. A fixed local worker parses JSON or strips erasable TypeScript annotations. Type checking, JSX and non-erasable TypeScript constructs are outside this check. Stop cancels it. Output is limited to 2 KiB per stream. This check does not run the project or resolve its imports. General build commands and Hybrid/Codex routing remain open.

Send to Dot is a separate online action requiring confirmation of the message. Sharing the folder path is optional and off by default. A full-chat draft blocks sending. Local operations continue without a model request.

### Local dictation in dev.7

Click the microphone, wait for **Speak now**, say one short sentence and pause. Click again to cancel. Switching away cancels recognition. Text is inserted after the selection without replacing it. Review the draft before sending. If recognition fails, check the Windows default recording device, desktop microphone privacy settings and installed speech recognition language. A Windows text-to-speech voice alone is insufficient.

For offline regression testing on Windows with the German desktop recognizer and voice, set DOTTY_TEST_DE=1 for the Node tests. Run the extracted executable with --smoke --check-panels --check-dictation and a fresh --user-data-dir. This uses in-memory synthesized speech instead of the microphone and checks both draft fields. Physical microphone input still requires user verification.

The optional --check-nano smoke flag plays a German test phrase when combined with --smoke and --check-panels on a fresh isolated profile.

### Development-only stdio diagnostics

A compatible trusted local launcher can start node tools/diagnostics.cjs in this checkout using private stdin/stdout pipes. Generate a fresh 32-byte random value for each process and supply its lowercase hexadecimal encoding in the child environment as DOTTY_MCP_SECRET and in initialize params._meta.dottyToken. Never put it in a shell command, log, shared configuration or chat. The client must support this custom authentication step and send notifications/initialized. Protocol version is 2025-06-18. No listening socket or remote Dot connection is provided.

For optional status, quit after saving drafts and start dev.6 Dotty.exe with --live-diagnostics using the normal profile. The authenticated dotty_info tool reads only a fixed local status file in the normal Windows Dotty profile. It samples every four seconds and expires after twelve. Exact means the current route matches the saved personal Dot. Reasons include loading, draft, busy, call and waiting-for-editor. No ID, URL, message or login data is written. Quit to remove the file and omit the flag to disable. Custom profiles stay separate.

dotty_info reports checkout version, platform and voice pack integrity. dotty_fixture runs a synthetic segmentation check. Neither accesses conversations, account state or microphone. No arbitrary arguments, paths or send tools are accepted. To approve the specific test suite in a trusted checkout, launch with --allow-offline-tests. This enables dotty_tests for that process only. Its fixed invocation is the current Node executable with --test --experimental-test-isolation=none app/tests/dot-bridge.test.cjs app/tests/project-check.test.cjs app/tests/protocol.test.cjs (Node 22.17, newer versions may use --test-isolation=none) in the checkout root. It returns duration and exit status, discards raw output, supports notifications/cancelled and times out after 15 seconds. Review test sources before granting this scope. Live connection, panel, settings and diagnostic feeds remain unsupported.

### Review one change in Coding

Ask your Dot for exactly one fenced block using this example. The file must be relative to your selected project. Supply only text you choose to share. The app does not send local file contents.

```dotty-patch
{"v":1,"file":"demo.js","before":"let a=1;","after":"let a=2;"}
```

Use **Diff** to read the latest completed response. Choose the existing file yourself. Review the name, line number and removed and added text before applying. Cancel is the default. The match must be unique and cover complete lines. Supported files are UTF-8 JS, CommonJS, ES modules, TS and JSON using LF or CRLF, up to 900 characters per side. Hidden paths, links, node_modules, new files and multi-file operations are excluded. **Undo** works newest first for up to five reviewed changes in the current project until switching projects or quitting. If a later edit conflicts, undo stops. Dotty checks file contents again before each replacement. Avoid concurrent editors during replacement. A filesystem race is still possible. Use version control for lasting rollback. Replacing a file can change filesystem metadata.

### Local charts

If desired, paste this instruction into your normal Dot conversation. Nothing is added to your Dot automatically.

> For a bar chart, reply with a single dotty-visual fenced JSON block using version 1, type bar, title up to 80 characters and 1 to 12 [label,value] pairs. Use labels up to 40 characters and numeric values from 0 to 1000000000. Add any explanation outside the fence.

```dotty-visual
{"v":1,"type":"bar","title":"Hours","bars":[["Reading",3],["Practice",5]]}
```

The reply and peek panels render validated data with native HTML meters. Unsupported blocks stay readable as text. There is no extra model call, script execution, file access or network fetch by the renderer. 3D, inline media and general card rendering remain planned.

### Local interactive cards

Ask for one fenced block, opening with three backticks followed by dotty-visual, as in the chart example. Replace its JSON with **one** of the following examples.

```json
{"v":1,"type":"checklist","title":"Pack","items":["Water","Keys"]}
{"v":1,"type":"poll","title":"Choose a day","options":["Friday","Saturday"]}
{"v":1,"type":"quiz","title":"Two plus two?","options":["Three","Four"],"answer":1}
{"v":1,"type":"table","title":"Hours","columns":["Activity","Hours"],"rows":[["Reading",3],["Practice",5]]}
{"v":1,"type":"calculator","title":"Estimate","op":"*","a":12,"b":5}
```

Each line above is an independent object. A checklist has 1–12 items, polls and quizzes have 2–6 unique options, and quiz answers use zero-based indices. Tables allow 1–5 columns and 1–20 rows. The calculator supports +, -, * and / with finite operands up to one billion in magnitude. It never evaluates expressions. Local choices are not sent or stored. They survive switching from peek to reply for the same answer. A new reply, rerender in a different language or restart clears them. A poll is a personal choice, not a group vote. Official Dot interaction controls remain separate.

### Local files

Right-click Dotty and open **Local files**. The default working directory is Dotty inside the OS Downloads folder. Choose a different local directory or reset from the same menu. Only the outputs subdirectory is used here. The preference is distinct from the coding project and the login profile. Files are created only after confirmation. If you select a synchronized directory, its sync provider may upload the files.

- Save the latest reply as a plain text file or A4 PDF. Cards export their original content without your local selections. A validated table can also be saved as UTF-8 CSV with formula-like string values escaped.
- Select a local PNG to make a new copy capped at 1280 pixels wide. Inputs are limited to 12 MB, 12 megapixels and 8192 pixels per dimension. This creates a static raster copy and does not preserve PNG metadata or animation.
- Files receive unique names. Dotty publishes a completed file via a hard link, then removes its temporary name. Use a local filesystem supporting hard links. Linked workspace paths and network shares are unsupported. Existing files are not overwritten.

Development checks use an isolated profile with --smoke --check-panels --check-outputs --check-local-runner. These checks create synthetic cards, render an in-memory PDF and PNG, and run only fixed parser fixtures. No live Dot request is required.

### Local motion and media (dev.5)

Request a single fenced block from Dot using the following format. The app never modifies Dot instructions on its own.

```dotty-film
{"v":1,"title":"Paths","duration":4,"tracks":[{"shape":"circle","label":"A","keys":[[0,0,90],[2,50,10],[4,100,90]]},{"shape":"square","label":"B","keys":[[0,100,75],[4,0,75]]}]}
```

Play or pause and scrub inside the reply. Nothing plays automatically. Each key is [seconds, horizontal percent, vertical percent], measured from the top left. The fixed renderer interpolates straight lines. Duration is 1–20 seconds. Supply 1–4 circles, squares or triangles, each with 2–24 increasing keys starting at zero and ending at the duration. The title limit is 64 characters and track labels use at most 20. The 560 × 300 canvas draws at most 25 frames per second of playback. Local files → Film frame as PNG asks before saving the sampled frame. There is no audio, video encoding, generated code or background renderer. Bloodshot is not invoked. Its project renderer accepts media sources and file paths. A trusted adapter with tested confinement, limits and cancellation is still needed.

- Click **PNG** beside a chosen local attachment to preview it, then click the image to toggle zoom. The preview checks the attachment ID, identity, size and modification time and reads no other files. Use the existing local PNG copy tool for saving. Attachment submission remains an explicit send action.
- Local files → Preview reply image operates only on a single already loaded image in the latest visible assistant message on the selected Dot route. It reads rendered pixels on request with no extra download. Canvas security restrictions, ambiguous content or unsupported markup require the original chat. Verified against fixtures only.
- Local files → Pin reply asks before saving. Private pins displays one text entry at a time, with next and confirmed delete. Up to 12 unique replies are encrypted with Electron safeStorage in the current user profile. The last deletion removes the board file. This is device-local profile storage. Other processes with the same OS privileges may still access it. Do not store secrets.
- In Settings → Keyboard shortcuts, enable Ctrl+Shift+E or Ctrl+Shift+Q to prepare a question about a selection in a reply. The default is off. Select up to 1600 characters **inside the Dotty reply**, use the shortcut, and review the new draft before sending. Existing drafts or attachments block this operation. There is no global selection monitoring or clipboard access.

Include --check-extras alongside the previous isolated smoke flags to test a temporary encrypted pin, a generated PNG attachment, selection handling and motion playback. Never point smoke tests at an active personal profile.
