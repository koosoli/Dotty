"""Build a source-verified portable native preview with no bundled Electron.

This does not install or run the preview. Require reviewed host/build proof and
separate verified runtime manifest. All paths are fixed assets; never use a
profile directory, arbitrary folder or previously installed app as input.
"""
from pathlib import Path,PurePosixPath
import argparse,hashlib,json,struct,zipfile,stat,importlib.util,re
ROOT=Path(__file__).resolve().parents[2]
_spec=importlib.util.spec_from_file_location('dotty_runtime_version_proof',ROOT/'native/runtime-core/version_proof.py')
version_proof=importlib.util.module_from_spec(_spec);_spec.loader.exec_module(version_proof)
UI=('avatar.html','avatar.css','avatar.js','sound-presets.js','navigation.js','film.js','scene.js','protocol.js','fonts/DottyPixels.ttf')
# These source assets are intentionally outside the strictly mapped local UI.
NONMAPPED={'fonts/LICENSE.txt':'licenses/DottyPixels-LICENSE.txt','icon.png':'resources/icon.png','print.html':'resources/print.html'}
LICENSE_FILES=('licenses/Blood-MIT.txt','licenses/Blood-THIRD-PARTY-NOTICES.md','licenses/Blood-UNICODE-LICENSE.txt')
def hashbytes(b):return hashlib.sha256(b).hexdigest()
def regular(path,maximum):
 info=path.lstat()
 if not stat.S_ISREG(info.st_mode) or path.is_symlink() or info.st_size>maximum:raise ValueError(f'not bounded regular input: {path.name}')
 data=path.read_bytes()
 if len(data)!=info.st_size:raise ValueError('input changed')
 return data
def native_pe(data):
 if len(data)<256 or data[:2]!=b'MZ':raise ValueError('not PE')
 offset=struct.unpack_from('<I',data,60)[0]
 if offset>len(data)-24 or data[offset:offset+4]!=b'PE\0\0' or struct.unpack_from('<H',data,offset+4)[0]!=0x8664:
  raise ValueError('not regular AMD64 PE')
 return data
def safe_relative(name):
 if not isinstance(name,str) or not name or '\\' in name or ':' in name or '\x00' in name:raise ValueError('unsafe asset name')
 p=PurePosixPath(name)
 if p.is_absolute() or any(v in ('.','..') for v in p.parts) or str(p)!=name or len(name)>240:raise ValueError('unsafe asset path')
 return p
def item(root,name,limit):
 p=safe_relative(name);f=root.joinpath(*p.parts)
 if not f.resolve().is_relative_to(root.resolve()) or f.resolve()!=f.absolute():raise ValueError('asset path redirect')
 return regular(f,limit)
def bound_runtime(executable,proof,receipt_raw,runtime):
 # Host fixture acceptance is separate from build receipt. Exact hash and
 # reviewed runtime binding must agree across the actual host compile, reviewed
 # fixture proof and packaged runtime; two individually valid builds cannot mix.
 if type(proof) is not dict or proof.get('channel')!='native-preview' or proof.get('synthetic_fixture_passed') is not True:raise ValueError('reviewed native preview proof required')
 host_sha=hashbytes(executable)
 if host_sha!=proof.get('sha256'):raise ValueError('host hash mismatch')
 binding=version_proof.validated_runtime(runtime)
 if version_proof.canonical(proof.get('runtime_binding'))!=version_proof.canonical(binding):raise ValueError('reviewed host runtime binding mismatch')
 receipt_sha=hashbytes(receipt_raw)
 if proof.get('host_build_receipt_sha256')!=receipt_sha:raise ValueError('host build receipt hash mismatch')
 receipt=version_proof.json_unique(receipt_raw)
 if type(receipt) is not dict or receipt.get('schema')!='dotty-native-preview-build-v1' or receipt.get('status')!='compiled-only' or receipt.get('host_sha256')!=host_sha:raise ValueError('host build receipt mismatch')
 if version_proof.canonical(receipt.get('runtime_binding'))!=version_proof.canonical(binding):raise ValueError('compiled host runtime binding mismatch')
 core=native_pe(item(runtime,'runtime-core.dll',8*1024*1024))
 if hashbytes(core)!=binding['runtime_sha256'] or len(core)!=binding['runtime_bytes']:raise ValueError('packaged runtime changed')
 return core,binding,receipt_sha
QUIET_SCHEMA='dotty-current-webview-disconnected-quiet-atlas-v1'
QUIET_COMBINED_SCHEMA='dotty-current-webview-disconnected-quiet-combined-atlas-v1'
QUIET_FOLDER='disconnected-quiet-assets/'
QUIET_SUFFIXES=('.scene.pbgra','.hud.pbgra','.alpha','.dom')
QUIET_PROFILES={(135,'de'),(125,'de'),(100,'en'),(75,'en')}
def quiet_ids(profiles):return {f'disconnected-quiet-bunny-{dpi}-{size}-lilac-{lang}-{theme}-webview' for size,lang in profiles for dpi in (96,144) for theme in ('dark','light')}
def quiet_package(root,proof,binding,ui_assets):
 # Optional exact current-source passive atlas, never a generic extra asset folder.
 # Root-reviewed host proof must explicitly pin the closed manifest.
 if root is None:
  if 'quiet_asset_manifest_sha256' in proof:raise ValueError('reviewed quiet atlas missing')
  return {},None
 pin=proof.get('quiet_asset_manifest_sha256')
 if not isinstance(pin,str) or not re.fullmatch(r'[a-f0-9]{64}',pin):raise ValueError('reviewed quiet atlas proof required')
 if root.is_symlink() or not root.is_dir():raise ValueError('bad quiet atlas directory')
 def one(name,limit):
  f=root/name;st=f.lstat()
  if st.st_nlink!=1 or getattr(st,'st_file_attributes',0)&getattr(stat,'FILE_ATTRIBUTE_REPARSE_POINT',0x400):raise ValueError('quiet file not single-link regular')
  return item(root,name,limit)
 raw=one('manifest.json',256*1024)
 if hashbytes(raw)!=pin:raise ValueError('quiet atlas manifest digest')
 m=version_proof.json_unique(raw);pv=m.get('provenance',{});cases=m.get('cases');files=m.get('files')
 schema=m.get('schema');combined=schema==QUIET_COMBINED_SCHEMA
 if schema not in (QUIET_SCHEMA,QUIET_COMBINED_SCHEMA) or pv.get('runtime_sha256')!=binding['runtime_sha256'] or pv.get('runtime_export_count')!=binding['export_count'] or pv.get('source_sha256')!={n:hashbytes(ui_assets['ui-assets/'+n]) for n in UI} or pv.get('reduced_motion_alias_exact') is not True :raise ValueError('quiet atlas source/runtime/motion binding')
 if combined:
  if pv.get('schema')!='dotty-248-quiet-combined-source-proof-v1' or pv.get('profiles')!=[[75,'en'],[100,'en'],[125,'de'],[135,'de']] or pv.get('full_frame_count')!=64 or not isinstance(pv.get('source_receipts'),list) or [r.get('manifest_sha256') for r in pv['source_receipts']]!=['efaea7cdf0f4445e7686c7baa4fb6c8b15a38e693690c5d2a39dba00184bc84e','52582fd8908924735b738e791337e42c10f3752d31c31334f2e92143512a68f7']:raise ValueError('combined quiet provenance')
 elif pv.get('independent_runs')!=2:raise ValueError('quiet independent captures')
 full=not combined and pv.get('profiles')==[[135,'de'],[125,'de'],[100,'en'],[75,'en']]
 if full and (pv.get('full_frame_count')!=64 or not isinstance(pv.get('pixels_compared_per_run'),int) or pv['pixels_compared_per_run']<=0):raise ValueError('full quiet independent proof')
 # Runtime117 adds a globally compiled settings wrapper. Its independent capture must identify the exact reviewed source and receipt, not just the DLL.
 if binding['export_count'] in (117,118):
  count=binding['export_count'];wrapper_dir='settings-u16-host252-verified' if count==117 else 'dps1-host254-verified'
  flags='/DDOTTY_SETTINGS_U16_VERIFIED117=1'+(' /DDOTTY_SETTINGS_DPS1_VERIFIED118=1' if count==118 else '')
  if not full or pv.get('host_wrapper_compile_flag')!=flags or pv.get('host_wrapper_sha256')!={n:hashbytes(regular(ROOT/'native'/wrapper_dir/n,128*1024)) for n in ('native-settings.hpp','settings-u16-abi.hpp')} or pv.get('runtime_receipt_sha256')!=proof.get('runtime_receipt_sha256'):raise ValueError(f'runtime{count} exact wrapper/receipt quiet provenance')
 if not combined and not full and 'profiles' in pv:raise ValueError('unreviewed quiet profile scope')
 allowed=quiet_ids(QUIET_PROFILES if combined or full else {(135,'de')})
 if not isinstance(cases,list) or len(cases)!=len(allowed) or not isinstance(files,dict):raise ValueError('quiet atlas closed case count')
 ids=[]
 for c in cases:
  if not isinstance(c,dict):raise ValueError('quiet case record')
  n=c.get('id');
  if not isinstance(n,str) or n not in allowed or c.get('reducedMotion')!='both' or c.get('sampleOnly') is not True or c.get('animations') is not True:raise ValueError('quiet case scope')
  ids.append(n)
 expected={n+s for n in ids for s in QUIET_SUFFIXES}
 if set(ids)!=allowed or len(ids)!=len(set(ids)) or set(files)!=expected or {f.name for f in root.iterdir()}!=expected|{'manifest.json'}:raise ValueError('quiet atlas closed file list')
 result={QUIET_FOLDER+'manifest.json':raw};size=len(raw)
 for n,sha in files.items():
  if not isinstance(sha,str) or not re.fullmatch(r'[a-f0-9]{64}',sha):raise ValueError('quiet file digest syntax')
  b=one(n,4*1024*1024);size+=len(b)
  if size>16*1024*1024 or hashbytes(b)!=sha:raise ValueError('quiet atlas digest/budget')
  result[QUIET_FOLDER+n]=b
 return result,pin

def package(host,host_proof,runtime,asset_root,asset_manifest,dest,quiet_root=None):
 proof=version_proof.json_unique(regular(host_proof,65536))
 executable=native_pe(regular(host,12*1024*1024))
 receipt_raw=item(host.parent,'host-build-receipt.json',65536)
 core,binding,receipt_sha=bound_runtime(executable,proof,receipt_raw,runtime)
 result={'DottyNativePreview.exe':executable,'runtime-core.dll':core}
 for name in ('preview-state.json','synthetic-presets.json'):
  data=item(host.parent,name,100000)
  if hashbytes(data)!=proof.get('app_asset_sha256',{}).get(name):raise ValueError('unverified source-defined preview asset')
  result[name]=data
 defaults=json.loads(result['preview-state.json'])
 version=defaults.get('appVersion')
 if not isinstance(version,str) or not re.fullmatch(r'[0-9]+\.[0-9]+\.[0-9]+(?:-[A-Za-z0-9.]+)?',version) or len(version)>64:raise ValueError('explicit native preview version required')
 if defaults.get('connected') or defaults.get('ready') or defaults.get('reply') or defaults.get('history') or defaults.get('preferences',{}).get('micApproved'):raise ValueError('preview state must not contain connection/grant/data')
 result['Start-Native-Preview.cmd']=b'@echo off\r\nstart "" "%~dp0DottyNativePreview.exe" --preview\r\n'
 for name in UI:result['ui-assets/'+name]=item(ROOT/'app',name,2*1024*1024)
 for source,dest_name in NONMAPPED.items():result[dest_name]=item(ROOT/'app',source,2*1024*1024)
 if binding['export_count'] in (117,118) and quiet_root is not None:
  if proof.get('runtime_receipt_sha256')!=hashbytes(item(runtime,'verified-runtime.json',1024*1024)):raise ValueError(f"runtime{binding['export_count']} exact quiet runtime receipt")
 quiet_files,quiet_pin=quiet_package(quiet_root,proof,binding,result);result.update(quiet_files)
 atlas=json.loads(regular(asset_manifest,1024*1024))
 if not isinstance(atlas,dict) or len(atlas)>1024:raise ValueError('atlas manifest limit')
 size=0
 for n,sha in atlas.items():
  rel=safe_relative(n)
  if rel.suffix not in ('.rgba','.pbgra','.json','.txt','.bin','.png','.mask','.alpha','.base','.dom') or any(part.lower() in {'profile','profiles','cookies','credentials','reference','captures'} for part in rel.parts):raise ValueError('unexpected atlas content')
  data=item(asset_root,n,16*1024*1024);size+=len(data)
  if size>96*1024*1024 or hashbytes(data)!=sha:raise ValueError('atlas budget or digest mismatch')
  result['atlas/'+n]=data
 for n in ('LICENSE','NOTICE','CHANGELOG.md',*LICENSE_FILES):result[n]=item(ROOT,n,1024*1024)
 result['NATIVE-PREVIEW-CHANGELOG.md']=item(ROOT/'native/preview','CHANGELOG.md',1024*1024)
 result['README.txt']=b'Experimental native Dotty preview; not the stable replacement. Requires installed Microsoft Edge WebView2 Runtime. Double-click Start-Native-Preview.cmd for explicit launch; separate preview data directory. No Electron runtime bundled. Sign in through official UI, no credentials imported. Unverified features remain gated. See native/RELEASE-GATES.md in source.\n'
 contents={name:{'bytes':len(data),'sha256':hashbytes(data)} for name,data in sorted(result.items())}
 manifest={'channel':'native-preview','version':version,'production':False,'runtime':'system WebView2','runtime_binding':binding,'host_build_receipt_sha256':receipt_sha,'contents':contents}
 if quiet_pin is not None:manifest['quiet_asset_manifest_sha256']=quiet_pin
 result['manifest.json']=json.dumps(manifest,indent=2).encode()
 assert set(n for n in result if PurePosixPath(n).suffix.lower() in {'.exe','.dll','.asar'})=={'DottyNativePreview.exe','runtime-core.dll'}
 if dest.exists():raise ValueError('refusing overwrite')
 if not dest.resolve().is_relative_to((ROOT/'dist').resolve()):raise ValueError('preview package must be under ignored dist')
 with zipfile.ZipFile(dest,'x',zipfile.ZIP_DEFLATED) as z:
  for n,b in sorted(result.items()):z.writestr(n,b)
 with zipfile.ZipFile(dest) as z:
  assert z.testzip() is None and set(z.namelist())==set(result)
  assert all(hashbytes(z.read(n))==v['sha256'] for n,v in contents.items())
 return {'package':dest.name,'bytes':dest.stat().st_size,'sha256':hashbytes(dest.read_bytes()),'runtime_executables':2}
if __name__=='__main__':
 p=argparse.ArgumentParser(description=__doc__)
 for name in ('host','host-proof','runtime','asset-root','asset-manifest','dest'):p.add_argument('--'+name,required=True,type=Path)
 p.add_argument('--quiet-root',type=Path)
 a=p.parse_args()
 print(json.dumps(package(a.host.resolve(),a.host_proof.resolve(),a.runtime.resolve(),a.asset_root.resolve(),a.asset_manifest.resolve(),a.dest.resolve(),a.quiet_root.resolve() if a.quiet_root else None)))
