# Dotty native application model (Blood 0.0.25)

This is the actual typed native logic for the upcoming Blood desktop host, not a JavaScript/WASM wrapper. It decides which panel opens, preserves unread replies, guards outside dismissal during drafts/calls/dialogs, computes eco polling intervals and hover visibility, and keeps avatar scale independent of panel dimensions.

Verified against official Blood 0.0.25 on Linux x86-64:
- seven native-engine tests passed
- blood check passed
- blood lint: zero findings
- native executable linked with Clang 19.1.7 and ran (175 KiB)

It contains no account, browser, or operating-system integration yet; the Windows-native Blood GUI and one minimal WebView2 adapter must consume this state model. The same source can be built with the Windows experimental compiler and MSVC/Clang SDK. Do not confuse this module with a feature-complete desktop app.
