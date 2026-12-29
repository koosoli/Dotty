# SAPI in-memory render capability (fixture only)

This is not a distributable playback worker. prototype/main.blood accepts one
selector byte: D/E = fixed German/English fixture at 0/100, d/e = the same fixed
phrases at -2/70 and +2/60, and T = 1200ms non-audio wait fixture. It accepts no
user text, voice name, file path, OS command, device choice, or arbitrary SSML.
The C adapter creates ISpVoice only after a bounded memory output buffer and
IStream/ISpStream exist, calls SetOutput(memory stream, FALSE) before and after
selecting the exact known local token, verifies stream format, and calls Speak
with SPF_IS_NOT_XML only on successful setup. Audio remains PCM in memory. All
test processes were hidden; no playback, microphone, recording, real chat or
default audio endpoint was requested.

The comparison uses identical selected Desktop token, phrase, rate, volume
and WAV format in System.Speech.SetOutputToWaveStream (memory output configured
before SelectVoice/Speak). Exact PCM format is 22050Hz 16-bit mono, 18-byte fmt
chunk and 46-byte complete RIFF/WAV header. All profiles matched sample count
and peak.

| Profile | Rate/volume | Samples | PCM correlation | Normalized RMSE | Different samples | System.Speech median | Native median |
|---|---|---:|---:|---:|---:|---:|---:|
| Hedda DE | 0/100 | 82878 | 0.9998014 | 1.969% | 952 | 1306.68ms | 161.29ms |
| David EN | 0/100 | 69768 | 0.9999567 | 0.925% | 409 | 529.56ms | 137.71ms |
| Hedda DE | -2/70 | 103196 | 0.9998271 | 1.837% | 877 | 766.88ms | 393.62ms |
| David EN | +2/60 | 54796 | 0.9998931 | 1.452% | 375 | 625.47ms | 225.18ms |

Three paired repeats at default rate/volume, two at alternatives. Each provider
is internally byte-deterministic across repeats, but their PCM bytes differ in
small distributed spans, not just a header or leading/trailing sample shift.
No audible quality equivalence is asserted. Timing includes process startup and
synthetic in-memory generation, not audio device playback. Results vary with
current system load.

Offline lifecycle (lifecycle.test.cjs): 5/5 passed. Already-aborted signal
starts no process; 100ms non-audio wait timeout closed in 112.8ms; 60ms abort
closed in 76.1ms; fixed memory-render abort closed in 29.2ms. Every PID was
verified gone, no PCM is exposed after cancellation. Normal memory render
returned valid bounded RIFF and exited. This does not establish graceful
cancellation of a third-party out-of-process SAPI engine or actual speaker
playback.

## Proposed production boundary (not implemented)

Use an on-demand worker with a fixed, versioned and bounded binary stdin
protocol. Keep arbitrary user text off argv, logs, file names and shell commands.
The request could encode a validated voice label/locale or exact token ID
mapped to the existing verified System.Speech voice list, signed rate [-10,10],
volume [0,100], bounded UTF-16 plain text, output mode and maximum output bytes.
No SSML or arbitrary COM/device objects, no network and no microphone. Prefer
UTF-16 so the existing text/provider contract survives; reject embedded NUL or
invalid input rather than truncating it. Existing sapi-list same-account
parity and helper-integrity gate should remain authoritative.

For a real memory worker replace the prototype's HGlobal stream with a bounded
IStream or sufficiently short bounded segments so a voice engine may not
allocate an arbitrarily large PCM stream before the final size check. Derive
the exact same safe PCM format as the existing voice; do not assume 22050Hz for
every installed voice, and never query/open the physical audio device merely to
obtain a format. Return a bounded WAV or explicit error with no silent
partial output. On abort close/kill the exact child and wait for process exit;
do not replay speech after a partially played utterance.

A separate local playback path may consume the memory result only after the
existing read-aloud user gesture/auto-read opt-in is satisfied. It requires a
later explicitly authorized physical quality/volume/stop/device test and
old/new comparison, then fallback to System.Speech on unsupported voices
without duplicate playback. Actual device and microphone adapters are outside
this fixture. Retain the current production System.Speech playback and
dictation until those tests are complete. No user-data migration warranted.
