# Optional native Blood opaque PNG worker
This helper is optional on Windows x64 only and never used for automatic attachment previews.
The fixed cache path is toolchain/opaque-png-worker/<tested SHA256>/dotty-opaque-worker.exe.
The runtime and packager independently verify exact bytes. Missing/different binary means
the original Electron nativeImage encoder; source and regular builds require no new network.
No executable, archive, compiler SDK, upstream checkout or build directory belongs in Git or the source ZIP.

## Explicit source acquisition and review
1. Download the official v0.0.26 Windows compiler archive from
   https://github.com/anomalyco/blood/releases/tag/v0.0.26, verify the SHA-256 in source-lock.json.
2. git clone --depth 1 --branch v0.0.26 https://github.com/anomalyco/blood.git <new-local-checkout>
3. powershell -File tools/opaque-png-worker/build.ps1 -OfficialCheckout <checkout> -CompilerArchive <zip> -BuildDirectory <new-scratch-directory>
   Build verifies immutable Git commit, tree hashes, source hashes and compiler archive/exe.
   BLOOD_JOBS=1, no network in build. PE is not bit-reproducible: a fresh semantic build
   must not be copied blindly or used to change the hash. For the original reviewed binary,
   python build-opaque-png.py --cache-tested <path-to-exact-reviewed-exe> stages it explicitly.
4. For a new binary: rerun the synthetic opaque PNG and Electron pixel parity suite, compare
   reference and fallback outputs, test framing and pressure bounds, confirm no visible windows,
   benchmark end-to-end including spawn and exact raster validation; review source/lock/hash,
   update reviewed SIZE/SHA256 in build-opaque-png.py and app/opaque-png.cjs together, then stage.
   NativeImage reference pixel equality remains mandatory for each actual image.

The initial reviewed v2 artifact passed 190 full synthetic codec fixtures, 28 exclusions and
5 malformed framing rejections, 733 pixel comparisons over full/crop across eligible inputs.
Integrated Electron test: 208 previous successes, all exact pixels; 3 selected, 205
byte-identical fallbacks. 720p noise full 115.30 to 65.51 ms; crop 60.71 to 47.94 ms;
1MP noise 108.69 to 56.32 ms. A separate pinned-source build differed in PE bytes but
passed all 190+28+5 protocol tests. It was not substituted in the exact allow-list.
