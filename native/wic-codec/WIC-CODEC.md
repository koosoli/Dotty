# Native zero-Electron Windows WIC codec adapter, staged

The native implementation is C++/Windows WIC linked to the existing unified
Blood runtime plus wic-media-policy.blood. No Electron/Chromium dependency.
Electron 45.8.2 is used only as previous synthetic Skia oracle, never loaded
by native implementation. Exact Microsoft PNG/JPEG CLSIDs; no arbitrary
file paths, profile discovery, browser capture or codecs chosen by page input.
Requires process COM and registered Blood runtime thread. Input<=12,000,000
bytes, dimensions<=8192, pixels<=12,000,000, output encode<=16MiB; caller
buffers disjoint. Output encoded through bounded in-memory IStream and copied
to caller only on success. Direct raw premultiplied BGRA path uses bounded
scratch and exposes no partial bytes.

## Eligibility / semantics
Pure Blood rejects unsupported or ambiguous PNG/JPEG framing/color:
CMYK/Adobe APP14, ICC APP2/iCCP, unknown/non-sRGB gamma/chromaticity,
16-bit, animated/interlaced/unsupported PNG, CRC/trailing/chunk errors.
No embedded profile color transform attempted. Even sRGB ICC is conservatively
refused because an arbitrary profile cannot be identified as sRGB by name.
RGB/gray baseline/progressive JPEG and ordinary 8-bit PNG/palette/tRNS
tested; ordinary EXIF JPEG orientation matches current decoder ignoring it.

Status1: exact geometry, supported native decoder/encoder, tested
premultiplied pixel equality. No claim of compressed byte equivalence.
Alpha PNG custom integer unpremultiply straight RGB may differ <=1 channel
while recomposited premultiplied visible pixels exact on tested inputs.
JPEG uses explicit black premultiplied matte matching prior Skia.
Status2: explicitly opted native opaque resize, geometry exact, WIC HQ cubic
kernel differs from old Skia (measured opaque mean roughly 2-4 channel values;
max varies by fixture). Actual crop alpha all255 verified bounded 16-row
scan for RGBA/palette sources before resizing. Transparent resize refuses
status4; no guess at alpha-weighted resampling equivalence.
Status3 unsupported source, status4 requires native-resample policy or
unsupported transparent resample; no output data. User-facing native host
should report clear unsupported color/resize reason; it must never silently
backdoor Electron or claim byte parity. Current Electron app unchanged;
this is a native-host adapter.

## Evidence
Raw 9/9 supported synthetic source classes exact PBGRA, 6 unsupported denied.
46 previous successful Skia operations: 26 status1 exact-family premultiplied
encodes, 9 status2 opaque native resamples, 11 safely refused. Truncated PNG
rejected. All failure metadata/output buffers unchanged except length=0.
Audit-only unguarded APIs built only with DOTTY_WIC_AUDIT; guarded final build
exports exactly dotty_native_image_pixels and dotty_native_image_convert.
Native direct warm 7-run medians: opaque PNG full8.11ms/raw1.98ms;
large crop256 PNG25.11ms/raw9.49ms; baseline JPEG full5.00ms/raw2.54ms;
large preview1280 PNG116.71ms/raw11.04ms. Not same benchmark machine-state
as previous Skia timings; no speedup claimed. No runtime Electron RAM.

## Reproduce
Compile wic-media-policy.blood alongside verified unified core (namespace dotty)
using pinned Blood0.0.26 archive/compiler, BLOOD_JOBS=1, check/test/lint,
build native DLL with generated runtime-core.h/lib. Use existing Windows SDK
and clang-cl /std:c++20 /EHsc /utf-8 /O2 /MD /LD wic-codec.cpp, link
runtime-core.lib windowscodecs.lib ole32.lib oleaut32.lib; include winrt SDK
WRL header. Production compile omits DOTTY_WIC_AUDIT.
generate-wic-fixtures.py uses only earlier generated synthetic image-audit
corpus; raw-oracle.cjs loads pinned Electron nativeImage hidden/no
BrowserWindow for the raw oracle only. guarded-compare.py and bench-native.py
exercise guarded native DLL with synthetic bytes. compare.py/raw-compare.py
are audit-only standalone tests when built with DOTTY_WIC_AUDIT. Generated
runtime, WIC DLL/lib/obj, oracle inputs/outputs/test profiles excluded from
source manifest. PNG/JPEG output publication remains separately owner-approved
native bound directory service, not part of codec API.
