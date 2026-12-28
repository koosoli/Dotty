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
| C++ | 372 | Windows host |
| JavaScript | 281 | build-time bridge 28, shared Dot DOM helpers through status 240, history 13 |

The JavaScript count includes shared helper definitions conservatively even where only part is serialized. Build, profiling and fixture scripts are separate tooling. Physical lines measure neither memory nor feature completeness.

## Optional speech evaluation

The [upstream guide](https://github.com/KittenML/KittenTTS/blob/main/docs/kitten-tts-2-tiny.md) requires ONNX Runtime 1.20+ for int4. Public Apache-2.0 repository metadata gives these actual byte sizes for weights plus a language voice pack.

| Model | German | English |
|---|---:|---:|
| [Pico](https://huggingface.co/KittenML/kitten-tts-2-pico/tree/a5632deac7d92f6178db814d933eba746a97f2dc) | 3,967,605 + 2,089,942 | 3,969,655 + 2,089,952 |
| [Nano](https://huggingface.co/KittenML/kitten-tts-2-nano/tree/0843ae614780b04e4260c91b601e374c4b81250d) | 8,832,665 + 2,089,942 | 8,832,023 + 5,224,846 |
| [Mini](https://huggingface.co/KittenML/kitten-tts-2-mini/tree/8e89ae2a718ee4bb893c67d67657e520e6112faf) | shared 47,468,831 + 6,792,294 | same graph + 5,747,328 |

These are file inventories only. They exclude the runtime, frontend, dictionary and additional models. The English pipeline uses a lexicon and fallback G2P (3,011,692-byte BART weights in Pico). German uses eSpeak NG and Misaki processing. Audit GPL obligations for eSpeak NG and check lexicon, processing and voice rights independently before distribution. No game source, weights or engines are bundled. Windows voices remain the default. British pronunciation, quality, total footprint and first-audio latency are unverified.

Next isolate a CPU-only Pico/Nano harness with a narrow ONNX Runtime C API and a compatible licensed frontend. Verify hashes and compare reference phonemes on German dates, compounds and English accents. Measure cold and warm first PCM, private bytes, working set, CPU and idle unload against Windows voices. Offer a per-language download and explicit preview only after these gates. Mini needs a measured quality benefit to justify its shared graph.
