"""Synthetic package-only optional quiet atlas regression. Never installs or launches."""
import argparse,hashlib,importlib.util,json,uuid,zipfile
from pathlib import Path
HERE=Path(__file__).resolve().parent
ROOT=HERE.parents[1]
def load(name,path):
 spec=importlib.util.spec_from_file_location(name,path);m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m);return m
def digest(b):return hashlib.sha256(b).hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__)
 for n in ('candidate','quiet-root','runtime','legacy-archive'):p.add_argument('--'+n,type=Path,required=True)
 a=p.parse_args();candidate=a.candidate.resolve();quiet=a.quiet_root.resolve();runtime=a.runtime.resolve();legacy=a.legacy_archive.resolve();pack=load('pack',HERE/'package-preview.py');stage=load('stage',HERE/'stage-native-preview.py')
 uid=uuid.uuid4().hex;out=ROOT/'dist'/('quiet-package-test-only-'+uid);out.mkdir()
 proof=json.loads((candidate/'root-host-proof.json').read_bytes());proof['quiet_asset_manifest_sha256']=digest((quiet/'manifest.json').read_bytes());
 if proof.get('runtime_binding',{}).get('export_count') in (117,118):proof['runtime_receipt_sha256']=digest((runtime/'verified-runtime.json').read_bytes())
 proof_file=out/'proof.json';proof_file.write_text(json.dumps(proof),encoding='utf-8');z=out/'fixture.zip'
 r=pack.package(candidate/'DottyNativePreview.exe',proof_file,runtime,candidate/'atlas',HERE/'atlas-manifest.json',z,quiet)
 version=json.loads((candidate/'preview-state.json').read_bytes())['appVersion'];v,data=stage.checked_archive(z,r['sha256'],version);expected=139+len(json.loads((quiet/'manifest.json').read_bytes())['files'])+1;assert len(data)==expected and v==version
 _,old=stage.checked_archive(legacy,digest(legacy.read_bytes()),version);assert len(old)==139 or (len(old) in (156,204) and 'disconnected-quiet-assets/manifest.json' in old)
 with zipfile.ZipFile(z) as f:raw={n:f.read(n) for n in f.namelist()}
 for i in range(6 if proof.get('runtime_binding',{}).get('export_count') in (117,118) else 3):
  entries=dict(raw);meta=json.loads(entries['manifest.json'])
  if i==0:meta.pop('quiet_asset_manifest_sha256')
  elif i==1:meta['quiet_asset_manifest_sha256']='0'*64
  elif i==2:
   n=next(n for n in entries if n.startswith('disconnected-quiet-assets/') and n.endswith('.dom'));entries[n]+=b'x';meta['contents'][n]={'bytes':len(entries[n]),'sha256':digest(entries[n])}
  else:
   n='disconnected-quiet-assets/manifest.json';qm=json.loads(entries[n]);pv=qm['provenance'];pv.pop(('host_wrapper_compile_flag','host_wrapper_sha256','runtime_receipt_sha256')[i-3]);entries[n]=json.dumps(qm).encode();meta['quiet_asset_manifest_sha256']=digest(entries[n]);meta['contents'][n]={'bytes':len(entries[n]),'sha256':digest(entries[n])}
  entries['manifest.json']=json.dumps(meta).encode();bad=out/(f'bad-{i}.zip')
  with zipfile.ZipFile(bad,'x',zipfile.ZIP_DEFLATED) as f:
   for n,b in entries.items():f.writestr(n,b)
  try:stage.checked_archive(bad,digest(bad.read_bytes()),version)
  except ValueError:continue
  raise AssertionError('bad quiet archive accepted')
 print(f'prior {len(old)} and optional {expected} archive files exact; missing/mismatched pin and mutated quiet data denied. Fixture ZIP only, never staged/launched.')
if __name__=='__main__':main()
