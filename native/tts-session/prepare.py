"""Stage canonical TTS native sources in a new ignored build directory only."""
from pathlib import Path
import hashlib,json,shutil,sys
root=Path(__file__).resolve().parents[2]
out=Path(sys.argv[1]).resolve();assert out.parent==root/'dist' and out.name.startswith('native-tts-session-') and not out.exists()
files={
 'voice-host.hpp':'native/voice-policy/voice-host.hpp',
 'win-nano-pack.cpp':'native/voice-policy/win-nano-pack.cpp',
 'adapters/audio_job.c':'native/native-audio/prototype/audio_job.c',
 'adapters/sapi_list.c':'native/native-audio/prototype/sapi_list.c',
 'adapters/audio_sink.h':'native/wasapi-sink/prototype/audio_sink.h',
 'adapters/fake_sink.c':'native/wasapi-sink/prototype/fake_sink.c',
 'adapters/wasapi_sink.c':'native/wasapi-sink/compile-only/wasapi_sink.c',
 'worker/package.blood':'native/native-audio/worker/package.blood',
 'worker/main.blood':'native/native-audio/worker/main.blood',
 'worker/sapi_render.c':'native/native-audio/worker/sapi_render.c',
}
for name in ['tts-session.hpp','memory-adapters.hpp','fixture.cpp','fixture-test.py','build-fixture.ps1','NOTES.md']:
    files[name]='native/tts-session/'+name
assert (root/'native/wasapi-sink/prototype/audio_sink.h').read_bytes()==(root/'native/wasapi-sink/compile-only/audio_sink.h').read_bytes(), 'Sink ABI headers differ'
assert 'DOTTY_NANO_MAX_PCM' in (root/files['adapters/audio_sink.h']).read_text(), 'Dual-rate sink patch not applied'
out.mkdir();manifest={}
for dest,source in files.items():
    p=root/source;data=p.read_bytes();target=out/dest;target.parent.mkdir(parents=True,exist_ok=True);target.write_bytes(data);manifest[source]=hashlib.sha256(data).hexdigest()
(out/'input-manifest.json').write_text(json.dumps(manifest,indent=2),encoding='utf-8');print(out)
