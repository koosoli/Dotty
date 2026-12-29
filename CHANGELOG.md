# Changelog

## 0.13.0-dev.34-blood.16 (experimental)

- Port bounded media metadata, PNG preview header and reply-capture rectangle policy to Blood; existing host permission, consent, Unicode and decoder checks stay authoritative.

## 0.13.0-dev.33-blood.15 (experimental)

- Add optional hidden asynchronous Blood worker for explicitly approved local opaque RGB8 PNG copies and crops, preserving exact decoded pixels and original encoded bytes on fallback. No resize, JPEG, alpha, colour-profile or attachment path changes.

## 0.13.0-dev.32-blood.14 (experimental)

- Port pure session status and redacted diagnostic categories to Blood to prepare a portable native host. Existing route/profile/permission checks remain authoritative; native cannot authorize readiness inconsistent with JS guards.

## 0.13.0-dev.31-blood.13 (experimental)

- Add an optional native Blood/Win32 SAPI installed-voice enumeration helper with reproducible pinned offline build, bounded binary protocol and package-specific integrity checks. System.Speech remains authoritative on cold start, changed lists, expired parity, or failures.
- Faster repeated voice list and selected-voice lookups without changing playback, mic permission or voice quality; no helper is required for portable/source builds when the pinned compiler is unavailable.

## 0.13.0-dev.30-blood.12 (experimental)

- Port bounded local patch diff preview to Blood with exact BOM/CRLF, UTF-8 validation, unique whole-line replacement, offset and error parity. Actual path, approval, reread, atomic write and undo remain protected by the established host.
- Independently recompute the original reference before any approved apply/undo; reject cloned or mismatching plans. Hidden smoke previews synthetic source without applying changes.

## 0.13.0-dev.29-blood.11 (experimental)

- Port semantic plain document formatting for seven validated visual card types to Blood with exact UTF-16, punctuation, numeric conversion, and surrounding text. The existing hidden PDF print path receives identical text.

## 0.13.0-dev.28-blood.10 (experimental)

- Port complete dynamic PowerPoint slide XML parts to Blood: original box layout, titles, bullets, theme colours, page numbering and Unicode/escape handling. Keep existing declarative schema and static package parts.
- Full editable presentation bytes remain identical to prior output. Native slide XML is portable; end-to-end export time is approximately unchanged.

## 0.13.0-dev.27-blood.9 (experimental)

- Port UTF-16 speech text segmentation and German Nano eligibility rules to Blood with exact previous normalization and segmentation. Keep actual audio, permissions and voice selection unchanged.
- Hidden package checks verify text preparation without playing audio or accessing a microphone.

## 0.13.0-dev.26-blood.8 (experimental)

- Port the 360 x 200 analytic 3D raster kernel to Blood. Keep the original axis/label and control drawing, exact RGBA output, bounded local-only frame IPC, asynchronous orbit request coalescing and JavaScript fallback.
- Extend hidden regression checks with nine actual canvas frames (four orbits and resets), preserving focus and keeping compact screenshot evidence.

## 0.13.0-dev.25-blood.7 (experimental)

- Move dynamic Excel worksheet XML rows, cell references, Unicode validation and literal OOXML escape handling into Blood. Keep the existing validated table schema and static package templates unchanged.
- Independently developed in isolated scratch and revalidated against the exact former XML and complete workbook bytes. No UI change.

## 0.13.0-dev.24-blood.6 (experimental)

- Port bounded CSV output to Blood: byte-identical UTF-8 BOM, CRLF, quotation, Unicode formula-prefix protection and unchanged number formatting.
- Include actual hidden CSV save/cancel visual smoke and the living module map.

## 0.13.0-dev.23-blood.5 (experimental)

- Port the bounded stored ZIP archive writer and CRC32 used by editable XLSX and PPTX exports to Blood. Byte-for-byte parity, including Unicode, unchanged formula protection and fixed relationships.
- Preserve the Electron host and the established pixel interface; document the benchmark and rollback checkpoint.

## 0.13.0-dev.22-blood.4 (experimental)

- Bounded Blood PNG/JPEG header validation and centered crop geometry; benchmarked and optimized shared WASM reads.
- Includes stable fixes for monitor-seam dragging, displaced panel hops and reply joy hops.

## 0.13.0-dev.22 (local testing)

- Animate the full viewport-clamped avatar displacement when any panel, including mini-chat, opens at the screen edge.
- A small joyful hop accompanies new replies even when automatic speech bubbles are disabled.
- Drag the avatar across monitor boundaries using the cursor-selected work area, including negative monitor coordinates.

## 0.13.0-dev.21 (local testing)

- Show a visible work laptop while a new user turn awaits the official reply or an explicit working indicator is present, even when no stop button is shown.
- Animate an opening speech bubble with a small hop even if the current position already fits; animate real anchor displacement when needed.

## 0.13.0-dev.20-blood.3 (experimental)

- Blood 0.0.26: window geometry, speech-bubble metrics, numeric settings and panel timing/dismissal.
- Keeps the established desktop shell, pixel-art UI and JavaScript reference fallbacks. Experimental Windows build only.

## 0.13.0-dev.20 (local testing)

- Ctrl+Alt+Shift toggles the mini chat without losing the draft; reopen focuses the input.
- Bubble displacement hops across the full distance, remaining visible above the expanding bubble.

## 0.13.0-dev.19 (local testing)

- Focus the mini-chat input every time the chat shortcut is invoked, even when the chat is already open.
- Show a tiny typing laptop during work and a brief hop when an expanding speech bubble moves Dotty; respect animation settings.

## 0.13.0-dev.18 (local testing)

- Reserve vertical space in image replies so the caption and reply controls remain visible, rather than letting text-only adaptive sizing collapse the panel.

## 0.13.0-dev.17 (local testing)

- Optional Windows Ctrl+Alt+Shift-only chat shortcut fires after all modifiers are released within 1.5 seconds, without another key. No keys are suppressed or logged; the small helper is started only if selected and exits with Dotty. Other shortcuts retain normal registration.

## 0.13.0-dev.16 (local testing)

- Recognise a single authorised, displayed image in the latest Dot response. Show a local thumbnail when readable; otherwise offer a deliberate preview or the original chat. No external URL fetching; zoom opens inside Dotty.

## 0.13.0-dev.15 (local testing)

- Follow the original conversation's jump-to-latest button only while its window is hidden; do not identify historical virtualized rows as new replies. Never interrupt a visible conversation's scroll position.

## 0.13.0-dev.14 (local testing)

- Recognise question-labelled native toggle groups as observed in the live official Dot chat, including card-only rows; approval groups still require the official UI.
- Detect card controls and selection changes in the event observer. Bound the fallback polling interval to five seconds (one second during active requests).

## 0.13.0-dev.13 (local testing)

- Show compact incoming replies first, expand the composer on click, fade only the new-replies label and keep the unread count; double-click the mascot to open mini chat.
- Default Coding requests to normal-chat patch proposals with explicit local review; Work/Codex is a separate opt-in.
- Show recognised question choices in the compact reply. Setup/consent cards require the official chat; real widget coverage remains to be verified.

## 0.13.0-dev.12 (local testing)

- Open and rotate bounded local 3D diagrams from dotty-visual v1 replies. Includes optional German and English presets.

## 0.13.0-dev.11 (local testing)

- Save and reuse bounded local crop, resize and conversion recipes with a fresh input review on every run.

## 0.13.0-dev.10 (local testing)

- Save centered crops or convert selected PNG/JPEG images through Local files with explicit confirmation.

## 0.13.0-dev.9 (local testing)

- Export bounded dotty-slides v1 decks as editable widescreen PPTX via Local files.

## 0.13.0-dev.8 (local testing)

- Export a validated table as a local XLSX file through the existing confirmation dialog. No new runtime dependencies.

## 0.13.0-dev.7 (local testing)

- Replace simulated Windows hotkeys with explicit, cancellable offline recognition for a single utterance. Insert the result in the focused draft only.
- Label the full-chat draft review link more clearly. No automatic draft removal or sending.
- German synthetic speech passed the isolated Windows composer checks. Physical microphone validation is pending.


## 0.13.0-dev.6 (local testing)
- Open the official sign-in and Dot picker from the mini-chat status line. Add opt-in local diagnostics without chat content.

- Distinguish an isolated test profile from first-time Dot setup. Keep the normal persistent partition and saved route.
- Reject stale connection results and guard sending on target, editor readiness, drafts, attachments and active calls.


## 0.13.0-dev.5 (local testing)

- Preview bounded 2D motion tracks with pause, scrubbing and explicit PNG frame export.
- Add an encrypted private text board with opt-in pinning and deletion.
- Preview selected local PNGs and request a rendered image from a compatible latest reply.
- Prepare an explanation draft from explicitly selected text inside Dotty. No automatic sending.
- Continue using the existing Electron UI. No external Bloodshot launch or video export.

## 0.13.0-dev.4 (local testing)

- Add five kinds of local interactive cards and keep inputs between peek and reply.
- Choose a local workspace, confirm text, PDF and CSV exports and resize selected PNG copies.
- Extend approved local checks to modules, JSON and erasable TypeScript. Retain up to five changes for undo.
- Keep the installed application and active test profiles separate from the development build.

## 0.13.0-dev.3 (local testing)

- Add explicit review and undo for a single selected JS file. Require approval before sending a coding request and make path sharing opt-in.
- Show the exact local syntax command and require confirmation. Capture bounded output and support cancellation.
- Render a validated version 1 bar chart in the existing bubble. Other input stays text.
- Restrict local IPC to the main frame, limit stdio framing and pin the verified Electron archive hash.

## 0.13.0-dev.2 (local testing)

- Split long German replies for Nano, show the selected playback voice and provide explicit Anna selection.
- Recheck text focus before Windows voice typing and remove verbose success messages. Physical transcription remains under test.
- Keep existing full-chat drafts intact and offer an independent local JavaScript syntax check.
- Provide opt-in developer diagnostics over authenticated stdio with fixed offline checks.

## 0.13.0-rc.1 - 2026-12-28

- Keep the original Electron desktop, pixel art, themes and personal Dot profile.
- Add local Windows voice selection, one-shot playback, stop, voice samples and synchronized auto-read controls. Automatic reading remains opt-in.
- Auto uses Windows by default on public installations. Optional German Nano support requires a separately verified pack. The release contains no model or voice pack.
- Add optional remembered microphone consent scoped to the selected Dot and explicit call initiation. Clear it in Settings to revoke future access.
- Mirror recognized language buttons in mini chat and replies. Revalidate the original controls before a single selection.
- Candidate limitations include unverified live calling, actual language cards and live send/receive. Keep 0.12.2 for rollback and test with the portable package before updating.

## 0.12.2 - 2026-12-28

- Click outside an explicitly opened reply to collapse it without taking focus back.
- Preserve drafts, attachments, sends, calls, dictation and open dialogs. Automatic bubbles keep their timers.

## 0.12.1 — 2026-12-28

- Click a new reply to see that reply instead of opening an empty mini chat.
- Open recent conversation history directly from the reply bubble, with Back returning to the appropriate composer.
- Keep unread responses discoverable after their bubbles fade.
- Controls, resize grip and nameplate now reveal on hover or keyboard focus by default; disable in Settings to keep them visible.
- History messages follow the selected dark palette.
- 61 automated tests pass.

## 0.12.0 — 2026-12-28

Initial public release of Dotty.

- Personal ChatGPT Dot mini chat, adaptive manga speech bubbles, recently loaded conversation history and native Windows draft dictation.
- Seven animated characters, theme choices, original pixel font, petting and working animations, call handset, optional speech and configurable notification sounds.
- Resizable, movable and pinnable mascot; independently resizable panels; keyboard shortcuts, startup and optional Eco mode.
- Guarded file attachment, still-image preview, editable instructions and coding-task handoff.
- German and English interface, sponsor links and MITNC-1.0 license.
- 59 automated tests pass. Voice calls and mini sends were tested on Windows; official Read Aloud was not available on the tested Dot web interface.

