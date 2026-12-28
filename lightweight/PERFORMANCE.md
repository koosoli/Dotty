# Resource and speech notes

## Windows observations

Short measurements on OliTower. CPU is normalized over logical processors. Working set sums can count shared pages repeatedly. Private bytes include committed memory outside the working set. GPU is the sum of sampled Windows GPU engine percentages, not Task Manager's busiest engine metric. Run ./lightweight/profile.ps1 -ProcessId PID from the root. It follows only the selected DottyBlood process and its WebView2 descendants.

| Scenario | Working MiB | Private MiB | CPU % | GPU engine sum |
| --- | ---: | ---: | ---: | ---: |
| Before opening WebView2, 10 s | 141.4 | — | 0.02 | — |
| Official sign-in open, native process, 13 s | 150.1 | 188.7 | 0.007 | 0 |
| Same interval, eight WebView2 children | 590.5 | 321.0 | 2.363 | 3.2 |
| Idle timer removed, separate collapsed test, 14 s | 166.4 | 207.3 | 0 rounded | 0 |
| Repeat after platform split, 12 s | 141.5 | 186.2 | 0.008 | 0 |

These samples do not establish a memory improvement. The UI now waits for desktop events while disconnected with no timeout. Active transfers and connected polling retain their clocks. Eco requests WebView2's low memory target only when hidden and safe. It can increase resume latency. Unknown call status, pending work and drafts block the hint. No browser eviction or notification suspension. Compare like-for-like signed-in chat, waiting, calls, and prolonged inactivity with user approval before release.

Handwritten implementation lines excluding blank lines, line comments, tests, 35 sprite grids, 64 palette entries, generated headers, manifests, dependencies and retained Electron code:

| Language | Lines | Scope |
|---|---:|---|
| Blood | 675 | main 220, voice 163, platform 20, reading 29, drawing 46, model 197 |
| C++ | 383 | Windows host |
| JavaScript | 292 | build-time bridge 39, shared Dot DOM helpers through status 240, history 13 |

The JavaScript count includes shared helper definitions conservatively even where only part is serialized. Build, profiling and fixture scripts are separate tooling. Physical lines measure neither memory nor feature completeness.

## Optional speech evaluation

The [upstream guide](https://github.com/KittenML/KittenTTS/blob/main/docs/kitten-tts-2-tiny.md) requires ONNX Runtime 1.20+ for int4. Public Apache-2.0 repository metadata gives these actual byte sizes for weights plus a language voice pack.

| Model | German | English |
|---|---:|---:|
| [Pico](https://huggingface.co/KittenML/kitten-tts-2-pico/tree/a5632deac7d92f6178db814d933eba746a97f2dc) | 3,967,605 + 2,089,942 | 3,969,655 + 2,089,952 |
| [Nano](https://huggingface.co/KittenML/kitten-tts-2-nano/tree/0843ae614780b04e4260c91b601e374c4b81250d) | 8,832,665 + 2,089,942 | 8,832,023 + 5,224,846 |
| [Mini](https://huggingface.co/KittenML/kitten-tts-2-mini/tree/8e89ae2a718ee4bb893c67d67657e520e6112faf) | shared 47,468,831 + 6,792,294 | same graph + 5,747,328 |

These are file inventories only. They exclude the runtime, frontend, dictionary and additional models. The English pipeline uses a lexicon and fallback G2P (3,011,692-byte BART weights in Pico). German uses eSpeak NG and Misaki processing. Audit GPL obligations for eSpeak NG and check lexicon, processing and voice rights independently before distribution. No game source, weights or engines are bundled. Windows voices remain the default. British pronunciation, quality, total footprint and first-audio latency are unverified.

## Native Nano probe on Windows x64

The isolated benchmark loaded the actual German and English int4 graphs and voice packs at the pinned Nano revision above. Files were checked against the upstream revision's Git blob hashes or LFS SHA-256 values. The native executable uses the ONNX Runtime 1.22.1 C API, two CPU threads, no spinning and no CPU arena. It never opens an audio device. Python only prepares the local numeric fixture, with a fixed short phoneme string and one style vector. These are complete untimed PCM buffers before endpoint trimming. This excludes phonemization, user text, device initialization, rendering and language quality evaluation.

| Fixture | Cold to buffer | Warm range (3) | PCM samples at 24 kHz | Peak working MiB | Warm private MiB | Working MiB after release |
|---|---:|---:|---:|---:|---:|---:|
| German, Anna | 964 ms | 213–217 ms | 44,400 | 83.0 | 39.5 | 10.7 |
| English, Eleanor | 883 ms | 192–194 ms | 34,200 | 82.9 | 40.5 | 10.5 |

Cold includes DLL and graph load. The two local runtime DLLs total 14,876,784 bytes. With one int4 language and matching voice pack the subtotal is 25,799,391 bytes for German or 28,933,653 for English before frontend, metadata, dependencies and notices. No playback or listening test was performed. The two models both produced finite non-silent samples. Neither arbitrary text support nor British voice quality is established.

To repeat, create an isolated directory containing the verified vocab.json, language graph and voices_LANG.npz from the pinned Nano repository. Place the Microsoft 1.22.1 onnxruntime_c_api.h there. Install the official onnxruntime==1.22.1 and psutil==7.0.0 wheels under runtime with NumPy available. Use PowerShell in that directory and set $src to the absolute lightweight source directory.

```powershell
$env:PYTHONPATH = "$PWD/runtime"
clang-cl /nologo /std:c++20 /EHsc /O2 /MD /I. "$src/benchmark_nano.cpp" /link psapi.lib /OUT:probe.exe
python "$src/benchmark_nano.py" de --fixture
./probe.exe de
```

Use en for English. Keep the probe and all benchmark dependencies separate from the product. Next verify an independently licensed pronunciation frontend and compare samples with Windows speech before considering automatic selection. Require a matching verified language and voice, preserve explicit choices, and keep the current system fallback when eligibility is not established.
