from pathlib import Path
import hashlib,importlib.util,json,tempfile,zipfile
spec=importlib.util.spec_from_file_location('stage',Path(__file__).with_name('stage-native-preview.py'));m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m)
def expect_fail(fn):
    try:fn()
    except (ValueError,KeyError,FileExistsError):return
    raise AssertionError('unsafe package or staging accepted')
for n in ('../escape','C:/x','/abs','a//b','a/../b','a\\b','CON','AUX.txt','a/last.','a/trailing ','cookies/x'):
    expect_fail(lambda:m.rel(n))
with tempfile.TemporaryDirectory() as t:
    r=Path(t);data={n:b'synthetic only' for n in ('DottyNativePreview.exe','runtime-core.dll',*[f'ui-assets/{n}' for n in m.UI])};v='0.14.0-preview.9';
    def package(name,d,*,wrong=False):
        p=r/name;contents={k:{'bytes':len(x),'sha256':m.digest(x)} for k,x in d.items()};manifest={'channel':'native-preview','production':False,'version':v,'runtime_binding':{'schema':'dotty-runtime-binding-v1','export_count':91,'runtime_bytes':len(d['runtime-core.dll']),'runtime_sha256':m.digest(d['runtime-core.dll'])},'host_build_receipt_sha256':'0'*64,'contents':contents}
        with zipfile.ZipFile(p,'w') as z:
            for k,x in d.items():z.writestr(k,x if not wrong or k!='runtime-core.dll' else x+b'bad')
            z.writestr('manifest.json',json.dumps(manifest))
        return p,m.digest(p.read_bytes())
    p,sha=package('ok.zip',data);version,files=m.checked_archive(p,sha,v);assert version==v
    out=r/('DottyNativePreview-'+v);m.stage(out,files);m.verify_tree(out,files)
    expect_fail(lambda:m.stage(out,files));expect_fail(lambda:m.checked_archive(p,'0'*64,v));expect_fail(lambda:m.checked_archive(p,sha,'0.14.0-preview.8'))
    bad,bs=package('bad.zip',data,wrong=True);expect_fail(lambda:m.checked_archive(bad,bs,v))
    bad,bs=package('extra.zip',{**data,'ui-assets/icon.png':b'extra'});expect_fail(lambda:m.checked_archive(bad,bs,v))
    bad,bs=package('other.zip',{**data,'extra.exe':b'extra'});expect_fail(lambda:m.checked_archive(bad,bs,v))
    (out/'unexpected').write_bytes(b'extra');expect_fail(lambda:m.verify_tree(out,files))
print('PASS native archive staging/verification synthetic positive and strict rejection tests; no launch')
