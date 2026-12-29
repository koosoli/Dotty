# Shared native Blood core (Windows, verified synthetic)

Reuse the current project prototype/ package without source duplication. Pinned Blood 0.0.26 compiles the same source used by the installed Blood.16 WASM into a native Windows DLL with generated C ABI. Root verified 24 Blood tests, lint clean and 1,139 exact native/WASM calls across all 36 exports; outputs checked by complete initialized-buffer SHA-256, exact scalar return (including f64 byte representation), native trap record clean. Includes actual semantic document/Office/patch frames, 9 exact 3D frames, speech segmentation, media limits and geometry. No browser, profile, filesystem work or physical audio accessed by tested exports.

Run build-test.ps1 -Toolchain <absolute pinned toolchain directory> with existing verified archive/compiler, Node and Python. It uses unique ignored dist scratch and exact current WASM as reference. No generated library/header/actual user payload tracked. Use one process-owned DLL and explicitly register threads; never unload native runtime dynamically. Host retains all independent permission checks and bounded input/ownership. This is native core reuse proof, not integrated app or full native host deployment.

## Kernel measurements, preallocated caller buffers

Seven-run medians, 40 raster or 1,500 small data calls per run; current Node WASM versus Python ctypes native calls, therefore different ABI overhead and no direct CPU-compiler comparison. One additional optimized native build (--release --opt 3) preserved all 1,139 exact ABI results. Default DLL 139,776 B; opt3 DLL 140,288 B. WASM 59,255 B.

| Kernel | WASM µs | Native default µs | Native opt3 µs |
|---|---:|---:|---:|
| Scene frame | 1060.50 | 1418.96 | 1248.07 |
| Office archive | 8.74 | 9.70 | 9.69 |
| CSV table | 0.27 | 1.06 | 1.40 |
| XLSX rows | 0.49 | 0.90 | 1.67 |
| PPTX slides | 1.19 | 1.30 | 1.93 |
| Document text | 0.27 | 0.91 | 0.85 |
| Patch preview | 0.70 | 1.67 | 1.47 |

No general kernel speedup demonstrated. Native shared core removes WASM/Node dependency in future host and preserves one source of truth; dormant desktop engine saving is the major resource benefit, not these microbenchmarks.

Typed C++ host-view adapter compiled against the same generated C header/DLL: 2,936 exact synthetic status/diagnostic/geometry cases, reference remains authoritative, no permission can be granted by display state.
