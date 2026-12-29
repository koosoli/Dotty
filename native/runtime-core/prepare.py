"""Assemble pure native runtime from audited source; no duplicate source or device calls."""
from pathlib import Path
import shutil,json,hashlib,sys,subprocess
from version_proof import write_source_proof
root=Path(__file__).resolve().parents[2];scratch=Path(sys.argv[1]).resolve();assert scratch.name.startswith('native-runtime-core-') and scratch.parent==root/'dist' and not scratch.exists()
scratch.mkdir();pkg=scratch/'prototype';shutil.copytree(root/'prototype',pkg)
sources={'audio-gate.blood':'native/audio-gate/prototype/main.blood','mic-gate.blood':'native/mic-gate/prototype/main.blood','settings-snapshot.blood':'native/settings/prototype/main.blood','card-render-plan.blood':'native/card-render-plan/prototype/card-render-plan.blood','visual-model.blood':'native/visual-model/prototype/visual-model.blood','hit-policy.blood':'native/native-hit/prototype/main.blood','reply-media.blood':'native/reply-media/prototype/reply-media.blood','service-gate.blood':'native/service-blood/prototype/main.blood','dynamic-exact.blood':'native/host-controller/prototype/dynamic-exact.blood','wic-media-policy.blood':'native/wic-codec/prototype/wic-media-policy.blood','voice-policy.blood':'native/voice-policy/voice-policy.blood','attachment-picker-wire.blood':'native/picker/prototype/attachment-picker-wire.blood','motion-scheduler.blood':'native/motion-scheduler/motion-scheduler.blood'}
manifest={}
for name,source in sources.items():
 data=(root/source).read_bytes();manifest[source]=hashlib.sha256(data).hexdigest();text=data.decode('utf-8-sig')
 if name=='hit-policy.blood':text=text.replace('namespace dotty','namespace dotty_hit_policy',1)
 (pkg/name).write_text(text,encoding='utf-8',newline='\n')
atlas=scratch/'atlas';shutil.copytree(root/'native/static-atlas/native',atlas)
subprocess.run([sys.executable,str(atlas/'generate_grid.py')],check=True)
generated=(atlas/'prototype/main.blood').read_text(encoding='utf-8-sig');assert 'namespace dotty' in generated
(pkg/'avatar-raster.blood').write_text(generated.replace('namespace dotty','namespace dotty_avatar_raster',1),encoding='utf-8',newline='\n')
package=pkg/'package.blood';s=package.read_text(encoding='utf-8');assert 'symbols: ["dotty_*" ]' in s
package.write_text(s.replace('symbols: ["dotty_*" ]','symbols: ["dotty_*", "mic_*", "settings_snapshot_valid", "voice_*" ]'),encoding='utf-8',newline='\n')
(scratch/'input-manifest.json').write_text(json.dumps(manifest,indent=2),encoding='utf-8')
# After ALL pure modules and generated avatar source are assembled, fingerprint
# exact compiler inputs, including copied root prototype and package manifest.
# Generated build-info itself is excluded to avoid circular identity; generator
# source digests and the expected export inventory are included.
generators={
 'native/runtime-core/prepare.py':Path(__file__).resolve(),
 'native/runtime-core/version_proof.py':Path(__file__).with_name('version_proof.py').resolve(),
 'native/runtime-core/build-test.ps1':Path(__file__).with_name('build-test.ps1').resolve(),
 'native/static-atlas/native/generate_grid.py':root/'native/static-atlas/native/generate_grid.py',
}
write_source_proof(pkg,scratch,generators)
print(scratch)
