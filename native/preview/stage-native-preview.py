"""Verify a reviewed native preview archive and optionally stage a fresh versioned directory.
Developer/test install utility only. Never starts, stops, updates or deletes an app,
never touches a profile; caller must explicitly launch the verified candidate.
"""
from pathlib import Path,PurePosixPath
import argparse,hashlib,json,re,stat,zipfile,os
MAX_FILE=32*1024*1024
MAX_TOTAL=128*1024*1024
VERSION=re.compile(r'[0-9]+\.[0-9]+\.[0-9]+(?:-[A-Za-z0-9.]+)?\Z')
SHA=re.compile(r'[a-f0-9]{64}\Z')
UI={'avatar.html','avatar.css','avatar.js','sound-presets.js','navigation.js','film.js','scene.js','protocol.js','fonts/DottyPixels.ttf'}
EXE={'DottyNativePreview.exe','runtime-core.dll'}
REPARSE=getattr(stat,'FILE_ATTRIBUTE_REPARSE_POINT',0x400)

def require(v,msg):
    if not v:raise ValueError(msg)

def digest(b):return hashlib.sha256(b).hexdigest()

def regular(path):
    st=path.lstat();require(stat.S_ISREG(st.st_mode) and not path.is_symlink() and st.st_nlink==1 and not getattr(st,'st_file_attributes',0)&REPARSE,'not a regular single-link non-reparse file');return st

def directory(path):
    st=path.lstat();require(stat.S_ISDIR(st.st_mode) and not path.is_symlink() and not getattr(st,'st_file_attributes',0)&REPARSE,'not a regular directory')

def rel(name):
    require(isinstance(name,str) and 0<len(name)<=240 and not any(c in name for c in ('\\',':','\x00')),'unsafe member name')
    p=PurePosixPath(name);require(not p.is_absolute() and p.as_posix()==name and not any(x in ('.','..') for x in p.parts),'unsafe member path')
    require(not any(x.rstrip(' .')!=x or re.fullmatch(r'(?i)(CON|PRN|AUX|NUL|COM[1-9]|LPT[1-9])(?:\..*)?',x) for x in p.parts),'unsafe Windows member name')
    require(not any(x.lower() in ('profile','profiles','cookies','credentials','reference','captures') for x in p.parts),'private or unexpected member')
    return p

def pairs(items):
    result={}
    for k,v in items:
        require(k not in result,'duplicate manifest key');result[k]=v
    return result

def read_manifest(arc):
    info=arc.getinfo('manifest.json');require(info.file_size<=1024*1024,'manifest cap')
    m=json.loads(arc.read(info),object_pairs_hook=pairs)
    require(type(m) is dict and m.get('channel')=='native-preview' and m.get('production') is False,'not reviewed native preview manifest')
    version=m.get('version');require(isinstance(version,str) and VERSION.fullmatch(version) and len(version)<=64,'invalid explicit version')
    binding=m.get('runtime_binding');require(type(binding) is dict and binding.get('schema')=='dotty-runtime-binding-v1' and type(binding.get('export_count')) is int and binding['export_count']>0,'missing runtime binding')
    require(isinstance(m.get('host_build_receipt_sha256'),str) and SHA.fullmatch(m['host_build_receipt_sha256']),'missing reviewed host receipt hash')
    contents=m.get('contents');require(type(contents) is dict and 1<len(contents)<=1024,'bad contents')
    return m,version,contents

def checked_archive(path,expected_sha,expected_version):
    st=regular(path);require(st.st_size<=MAX_TOTAL and st.st_size>0,'archive cap')
    require(SHA.fullmatch(expected_sha) and digest(path.read_bytes())==expected_sha,'archive SHA mismatch')
    with zipfile.ZipFile(path) as arc:
        entries=arc.infolist();names=[i.filename for i in entries]
        require(len(names)==len(set(n.casefold() for n in names)) and len(names)<=1025,'duplicate or too many archive entries')
        require(sum(i.file_size for i in entries)<=MAX_TOTAL,'expanded archive cap')
        for i in entries:
            rel(i.filename);require(not i.is_dir() and i.file_size<=MAX_FILE and not stat.S_ISLNK(i.external_attr>>16),'invalid archive member')
        m,version,contents=read_manifest(arc);require(version==expected_version,'version mismatch')
        require(set(names)==set(contents)|{'manifest.json'},'archive/manifest member mismatch')
        require({n.removeprefix('ui-assets/') for n in names if n.startswith('ui-assets/')}==UI,'mapped local UI mismatch')
        require({n for n in names if PurePosixPath(n).suffix.lower() in {'.exe','.dll','.asar'}}==EXE,'unexpected runtime executable')
        data={}
        for name,expected in contents.items():
            rel(name);require(type(expected) is dict and type(expected.get('bytes')) is int and expected['bytes']>=0 and isinstance(expected.get('sha256'),str) and SHA.fullmatch(expected['sha256']),'bad content digest')
            b=arc.read(name);require(len(b)==expected['bytes'] and digest(b)==expected['sha256'],'archive member mismatch');data[name]=b
        require(digest(data['runtime-core.dll'])==m['runtime_binding']['runtime_sha256'] and len(data['runtime-core.dll'])==m['runtime_binding']['runtime_bytes'],'runtime binding mismatch')
        quiet_prefix='disconnected-quiet-assets/'
        quiet_names={n for n in data if n.startswith(quiet_prefix)}
        quiet_pin=m.get('quiet_asset_manifest_sha256')
        if quiet_names or quiet_pin is not None:
            require(isinstance(quiet_pin,str) and SHA.fullmatch(quiet_pin) and quiet_prefix+'manifest.json' in quiet_names,'quiet atlas pin/manifest missing')
            raw=data[quiet_prefix+'manifest.json'];require(digest(raw)==quiet_pin and len(raw)<=256*1024,'quiet atlas pin mismatch')
            qm=json.loads(raw,object_pairs_hook=pairs);require(type(qm) is dict and qm.get('schema') in ('dotty-current-webview-disconnected-quiet-atlas-v1','dotty-current-webview-disconnected-quiet-combined-atlas-v1'),'quiet atlas schema');combined=qm['schema']=='dotty-current-webview-disconnected-quiet-combined-atlas-v1'
            pv=qm.get('provenance');require(type(pv) is dict and pv.get('runtime_sha256')==m['runtime_binding']['runtime_sha256'] and pv.get('runtime_export_count')==m['runtime_binding']['export_count'] and pv.get('source_sha256')=={n:digest(data['ui-assets/'+n]) for n in UI} and pv.get('reduced_motion_alias_exact') is True,'quiet atlas binding mismatch')
            full=not combined and pv.get('profiles')==[[135,'de'],[125,'de'],[100,'en'],[75,'en']]
            if full:require(pv.get('full_frame_count')==64 and type(pv.get('pixels_compared_per_run')) is int and pv['pixels_compared_per_run']>0,'full quiet independent proof')
            if m['runtime_binding']['export_count'] in (117,118):
                count=m['runtime_binding']['export_count'];flags='/DDOTTY_SETTINGS_U16_VERIFIED117=1'+(' /DDOTTY_SETTINGS_DPS1_VERIFIED118=1' if count==118 else '')
                settings_hash='8dcea509985a21f3d536a3e4a8e311487aa2578ae22c1e9fdbbc803d0ddf8e29' if count==117 else '4aa8c34d6870bd3173ef6548bc9cfca50264f086ee903c19f0cc1dc3a24d9f54'
                receipt='31087336cc2ba92ba1ed4ad69c287cc1d40bf62a1d8df629d411874b283efcad' if count==117 else 'e69ec167cbc89a3c318e7eb2c4ff080470578894260874a5df3035e169ed9602'
                require(full and pv.get('host_wrapper_compile_flag')==flags and pv.get('host_wrapper_sha256')=={'native-settings.hpp':settings_hash,'settings-u16-abi.hpp':'ad1fcac03d0f6263c5b8098af0cdc19cfc6f0678d172d28a85c4e9a31cd2a28f'} and pv.get('runtime_receipt_sha256')==receipt,f'runtime{count} exact wrapper/receipt quiet provenance')
            if not combined and not full:require('profiles' not in pv,'unreviewed quiet profile scope')
            profiles={(75,'en'),(100,'en'),(125,'de'),(135,'de')} if combined or full else {(135,'de')}
            allowed={f'disconnected-quiet-bunny-{dpi}-{size}-lilac-{lang}-{theme}-webview' for size,lang in profiles for dpi in (96,144) for theme in ('dark','light')}
            if combined:require(pv.get('schema')=='dotty-248-quiet-combined-source-proof-v1' and pv.get('profiles')==[[75,'en'],[100,'en'],[125,'de'],[135,'de']] and pv.get('full_frame_count')==64 and isinstance(pv.get('source_receipts'),list) and [r.get('manifest_sha256') for r in pv['source_receipts']]==['efaea7cdf0f4445e7686c7baa4fb6c8b15a38e693690c5d2a39dba00184bc84e','52582fd8908924735b738e791337e42c10f3752d31c31334f2e92143512a68f7'],'combined quiet source receipts')
            else:require(pv.get('independent_runs')==2,'quiet independent captures')
            cases=qm.get('cases');files=qm.get('files');require(type(cases) is list and len(cases)==len(allowed) and type(files) is dict and len(files)==len(allowed)*4,'quiet atlas closed case/file count')
            ids=[]
            for c in cases:
                require(type(c) is dict and isinstance(c.get('id'),str) and c['id'] in allowed and c.get('reducedMotion')=='both' and c.get('sampleOnly') is True and c.get('animations') is True,'quiet case scope')
                ids.append(c['id'])
            expected={n+s for n in ids for s in ('.scene.pbgra','.hud.pbgra','.alpha','.dom')}
            require(set(ids)==allowed and len(set(ids))==len(ids) and set(files)==expected and quiet_names=={quiet_prefix+n for n in expected}|{quiet_prefix+'manifest.json'},'quiet atlas closed members')
            for n,h in files.items():require(isinstance(h,str) and SHA.fullmatch(h) and digest(data[quiet_prefix+n])==h,'quiet member digest mismatch')

        data['manifest.json']=arc.read('manifest.json')
        return version,data

def verify_tree(target,data):
    directory(target);existing=set()
    for f in target.rglob('*'):
        if f.is_dir():directory(f);continue
        regular(f);n=f.relative_to(target).as_posix();require(n in data,'unexpected staged file');require(digest(f.read_bytes())==digest(data[n]),'extracted file hash mismatch');existing.add(n)
    require(existing==set(data),'staged file missing')

def stage(target,data):
    require(not target.exists(),'destination already exists; refusing overwrite')
    directory(target.parent);target.mkdir()
    for name,b in data.items():
        path=target.joinpath(*rel(name).parts);path.parent.mkdir(parents=True,exist_ok=True)
        require(path.parent.resolve().is_relative_to(target.resolve()),'destination redirected')
        with path.open('xb') as f:f.write(b);f.flush();os.fsync(f.fileno())
    verify_tree(target,data)

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--package',type=Path,required=True);p.add_argument('--sha256',required=True);p.add_argument('--version',required=True);p.add_argument('--directory',type=Path,required=True);p.add_argument('--verify-only',action='store_true');a=p.parse_args()
    require(VERSION.fullmatch(a.version),'invalid version');version,data=checked_archive(a.package,a.sha256.lower(),a.version)
    target=a.directory.absolute();require(target.name=='DottyNativePreview-'+version,'expected explicit named versioned directory')
    if a.verify_only:verify_tree(target,data)
    else:stage(target,data)
    print(json.dumps({'version':version,'verified_files':len(data),'mode':'verify' if a.verify_only else 'fresh-stage'}))
