# Native ports and release gates

Windows x64 is the only tested desktop target. Follow README.md to build with Blood 0.0.25. The application, view tree, selection and timeout policy live in Blood. platform.blood defines the host ABI, implemented on Windows by windows.cpp. This is a development target. Stable Electron continues to use its own profile.

## Host contract

Calls use uint32 values and borrowed UTF-8 byte spans (pointer plus size_t), valid during the call only. Copy results into caller buffers and return a byte count. Never retain a Blood pointer or expose the host ABI to remote content.

* shell(1/2/3) initializes, changes the shortcut pair and closes tray resources. shell(0) drains an activation (1 chat, 2 official window, 3 settings). shell(4) explicitly requests dictation for the focused composer. A host must decline if focus cannot be verified. Do not start capture on activation.
* voices, name, speak and preference enumerate system voices, speak on demand and remember an opaque platform voice ID. Blood selects the language fallback and encodes the provider. Unknown voices revert to automatic selection.
* consent(2) queries the per-user preference. 0 revokes and 1 approves eligibility. Never use this as a blanket web permission. Require the exact HTTPS origin, bound personal route, microphone, explicit short-lived arm and a current gesture. OS denial wins.
* open creates a separate persistent official browser profile on demand. request(1..7) binds the current Dot, reads status, reads history, sends, requests official read aloud, arms call permission or hands off attachment selection. poll returns completion, result reads UTF-8 data. Disable web-to-native messaging and popup creation. Revalidate the origin and Dot ID for each operation. Do not move profiles across engines.
* memory requests a lower background memory target. No suspension or session destruction. Treat unrecognized call state as protected. Keep checking for replies when connected.
* Autostart and OS notifications have no implementation yet. Require explicit separate opt-ins, with startup registration and removal scoped to the user. Native reply notifications must use the reducer and avoid speaking or revealing private text on a locked screen.

## Pop!_OS and macOS

First run the pure model using the official platform compiler with Blood 0.0.25 from native/model via `blood test dotty_native_model --engine vm`. No full non-Windows desktop build is available yet. Plan a platform library implementing the above symbols and add a target Link to package.blood. Keep system labels, shortcut formatting and dictation hints platform-specific before enabling another target.

* On Pop!_OS, prototype WebKitGTK 4.1 with a private per-app data manager and GLib loop integration. Test official sign-in, secure origin permission handling and file chooser on both Wayland and X11. Probe desktop portal GlobalShortcuts support and status notifier availability. Fall back to explicit launcher activation when absent. Evaluate Speech Dispatcher and desktop notifications. No synthetic global keystrokes on Wayland.
* On macOS use WKWebView with a dedicated website data store, navigation and media permission delegates, AppKit main-loop integration, NSStatusItem and AVSpeechSynthesizer. Microphone access requires the usage description, entitlement where applicable and OS approval. Test signed builds and activation before enabling SMAppService login items.

Validate the exact official page selectors and account isolation on each engine. Disable unsupported capabilities rather than silently relaxing a security check. These are evaluation targets only.