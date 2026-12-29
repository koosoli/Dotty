"""Stage combined mic host from canonical source into new ignored scratch."""
from pathlib import Path
import hashlib,json,sys
root=Path(__file__).resolve().parents[2];out=Path(sys.argv[1]).resolve();assert out.parent==root/'dist' and out.name.startswith('native-mic-coordinator-') and not out.exists()
files={n:'native/webview2/'+n for n in ('permission_policy.hpp','webview_permission.cpp')}
for n in ('mic-coordinator.hpp','fixture.cpp','settings-fixtures.cjs','fixture-test.py','build-fixture.ps1','NOTES.md','adapters/recognizer_adapter.h','adapters/transcript_policy.h','adapters/sapi_recognizer.cpp','adapters/fake_recognizer.c'):files[n]='native/mic-coordinator/'+n
assert 'combined_policy' in (root/files['webview_permission.cpp']).read_text(), 'Shared Policy patch missing'
out.mkdir();manifest={}
for target,source in files.items():
 p=root/source;data=p.read_bytes();dest=out/target;dest.parent.mkdir(parents=True,exist_ok=True);dest.write_bytes(data);manifest[source]=hashlib.sha256(data).hexdigest()
(out/'input-manifest.json').write_text(json.dumps(manifest,indent=2),encoding='utf-8');print(out)
