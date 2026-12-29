# Portable standalone native preview packaging

No actual production host is installed by this script. It accepts a reviewed standalone host executable, fresh synthetic fixture pass receipt, one verified combined runtime DLL and a closed asset manifest. Source-defined local UI is whitelisted; generated atlas is source-only paint assets, never user screenshots/profiles. Package contains exactly two runtime executables/DLLs (native host and unified Blood kernel). Requires system-installed Edge WebView2; no Electron, Node executable, packaged Chromium or app.asar.

Run test-packaging.py for path/PE guard tests. Once the native host entrypoint and hidden fixture pass, build the package with package-preview.py --host ... --host-proof ... --runtime ... --asset-root ... --asset-manifest ... --dest <new dist/NativePreview.zip>. The host proof is a reviewed fixture receipt retaining exact hash, not a way to bypass release gates. Archive never runs/installs itself. Actual native preview must use dedicated user data, require explicit UI login, and never read existing credentials or simulate a successful operation.

The checked-in atlas/ is 112 source-generated runtime layers and one exact manifest, not full reference screenshots. The manifest SHA256 ea1b34c5b7abe2f099c1e39d53d597f41ed58874651c08c78f658f2276f66240 is compiled into the preview visual host; each runtime asset is independently hash verified. atlas-manifest.json is the separate packager whitelist including the exact manifest. This permits portable preview builds without Electron, and unsupported source/DPI/phase keys fall back to the original local system-WebView renderer rather than a distorted native pet.

Preview package adds only verified static preview-state.json and compiled-from-source synthetic-presets.json plus a click-to-launch CMD using fixed executable name and --preview. This is not a hidden autostart or installer.

Exact tested German 135% native idle is now included; source PBGRA hashes match all 164,706 tested pixels, exact hit masks. Unsupported/active visual states still need transparent composition and visible user acceptance. Preview2.1 is not installed.

Exact 300ms native source hover, six original typed hit intents and reversible idle selection are verified at 96/144 DPI. Continuous animation and local composition integration remain pending.
