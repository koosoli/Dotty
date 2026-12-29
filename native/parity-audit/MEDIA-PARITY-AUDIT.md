# Media, visual and output function parity audit

Baseline: e43a28d (last working Blood.16). Native source audit snapshot: 5f27c1c, before hotfix/dispatcher integration. The retained legacy app files are byte-identical across this range; this does NOT mean their native host functions work. Original source included in the running local WebView can be exact while its host callbacks are disabled. `media-function-audit.csv` maps all 186 image-owned inventory rows plus 114 relevant shared/scene rows; `inventory_row_number` is physical CSV row including header (first data row = 2). 73 exact (pure kernel or unchanged actual JS source only), 127 partial, 99 regressed, 1 missing. Image-owned only: 50 exact / 124 partial / 11 regressed / 1 missing; 88 additional shared callbacks are regressed. Never treat a synthetic fixture as live parity.

## Urgent UI regression (separate from features)

Preview2.2 shipped 12 entries below ui-assets while native/webview2/local-preview-port.hpp accepts exactly nine, recursively. Extra fonts/LICENSE.txt, icon.png and print.html prevented all seven local panel routes from initializing. Root moved those three resources outside the mapped tree. Independent read-only ZIP validation of Preview2.2.1 passes exact nine-member whitelist, all seven panel routes, eight HTML/CSS dependency references and 16 negative mutations. This proves production package shape, not mouse interaction or end-to-end live UI. The guard source is in adjacent ignored scratch agent-preview-package-guard-20261229.

## Highest-impact feature gaps

| Legacy capability | Actual current native path | Proof/gap |
|---|---|---|
| Reply image, modal and image save | local-ui-bridge.js replyImage request; preview-main.cpp reply_image returns null | Native strict PNG base64/CRC, crop rectangle and exact hidden DOM image modal separately tested, but not wired. No native explicit CapturePreview fallback. |
| Attachment chooser, chip, removal, local PNG preview, remote upload | local-ui-bridge.js denies chooser/removal, pngPreview nil; text-only send | Blood bounded picker wire and 560 synthetic attachment checks; actual selected-file reader compile-only PNG, no live chooser/reader/CDP file transfer. Old exact 45s posted confirmation and no retry on ambiguity must remain. |
| PDF/TXT/CSV/XLSX/PPTX save, image conversion, workspace | menu/copyReply/preview/external noop; mascot menu opens settings | 15 fixed OOXML exact output cases; 272 direct synthetic checks/37 output files; 65 typed checks/7 files; bound batch 63 actual synthetic checks; hidden WebView PDF five-page raster/text geometry exact. Actual menu/provider/consent/reveal/root workflow absent. |
| Image recipes | no native live workflow | Typed recipe validity, ordered conversion and receipt proofs; old saved recipe JSON load/validate/path containment missing, picker/reuse UI missing. |
| Vision/source choice/screenshot/clipboard | local vision/source/capture/share denied; native default permissions deny | Capture geometry and permission intent pure proof only. Actual source chooser, frame read, stream stop, preview/discard, explicitly approved clipboard/paste absent. |
| Declarative visual/card and film | Original JS assets retained; local card display can run after package fix | Native pure visual model 2018 exact cases; render plan 26 synthetic, 16 hidden DOM. Actual native UI still original JS. Old native scene raster now nil, fallback JS available; nine exact Blood frames proven separately. Film frame PNG unavailable. Bloodshot was never invoked in working legacy app; real Bloodshot renderer is a distinct future capability. |

## Codec parity and limits

The WIC direct zero-Electron backend is not equivalent to Skia bytes. Strict source policy: 36 of 46 old codec fixtures supported, 10 refused (unsupported profile/CMYK/16-bit/interlace/APNG and related cases). Premul BGRA Lanczos3 resize: 64/72 exact, remainder max 1 channel difference. Verified standard-profile fixtures and 22 profile guards; JPEG quality/color differences remain (max 5 in tested fixtures). Source JPEG selected-file path absent. Preserve explicit crop/edge/format, alpha, and color semantics; refuse unsupported rather than silently flatten/misconvert. Native WIC may block owner thread (~200ms for tested larger inputs); actual production async lifecycle remains pending. Old optional guarded one-shot opaque PNG helper/pixel check not used in zero-Electron runtime.

## Required integration sequence

1. Verify fixed packaged local UI route access and maintain no-focus/no-double-window behavior; attach regression guard to package validation.
2. Wire validated direct reply PNG and scene raster requests to current owner/controller/reply generation; retain original JS fallback and explicit consent for optional capture. No remote arbitrary URLs.
3. Connect explicit native attachment picker/reader/preview to combined local dispatcher, enforce source/directory identity and stale-generation cancellation; block text send with pending selected files. Add separate actual user-approved exact remote file transfer, never silently send or retry uncertain posts.
4. Implement exact old output menu and trusted raw reply/card/frame provider, bound ordered preview/review/consent, workspace root selection/reset, real PNG/JPEG reader; recipe JSON load/validation and full create/reuse flow; explicit reveal. Direct image/PDF/Office services already staged but do not claim feature complete until actual UI invokes them.
5. Implement isolated user-approved Vision device/source chooser and bounded capture/preview/discard/clipboard semantics. No broad permission or automatic remote paste.
6. Track actual native Bloodshot render/export as a separate enhancement; do not inflate legacy parity by claiming unimplemented original capability.

The pending private-local-services candidate (ignored scratch) has 29 C++ integration checks and three original avatar JS synthetic tests for typed attachment/image and export lifecycle. This source is not evidence that the audited installed preview executes these routes.
