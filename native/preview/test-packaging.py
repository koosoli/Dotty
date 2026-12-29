import re
"""Synthetic packaging/proof guard tests. Fake PE bytes NEVER loaded or executed."""
import copy,importlib.util,json,struct,tempfile,zipfile,os
from pathlib import Path
spec=importlib.util.spec_from_file_location('packer',Path(__file__).with_name('package-preview.py'));m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m)
v=m.version_proof
def rejects(call,label):
    try:call()
    except (ValueError,OSError,KeyError,TypeError):return
    raise AssertionError("accepted "+label)
for name in ['../bad','/abs','a/../../b','C:/x','a\\b','x:ads','a//b','./b','\x00bad']:
    rejects(lambda:m.safe_relative(name),name)
assert str(m.safe_relative('generated/idle-frame.rgba'))=='generated/idle-frame.rgba'
for data in [b'',b'Electron',b'MZ'+b'\0'*300]:rejects(lambda:m.native_pe(data),'malformed/non-native binary')
def fake_pe(marker):
    b=bytearray(512);b[:2]=b'MZ';struct.pack_into('<I',b,60,128);b[128:132]=b'PE\0\0';struct.pack_into('<H',b,132,0x8664);b[200:200+len(marker)]=marker
    return bytes(b)
def write_json(path,value):path.write_bytes(v.canonical(value))
# Test fixture only: fabricated PE/header/source/receipt; no build-info or DLL
# execution. Expected proof structure is exercised, production trust still
# requires reviewed real build/test receipt; never use these files for release.
with tempfile.TemporaryDirectory(prefix='runtime-proof-synthetic-') as td:
    root=Path(td);runtime=root/'runtime';pkg=runtime/'prototype';pkg.mkdir(parents=True)
    (pkg/'package.blood').write_text('Package { name: "dotty" }',encoding='utf8')
    (pkg/'main.blood').write_text('namespace dotty\n@export("dotty_fixture") pub fn fixture()->u32 { 0 }\n',encoding='utf8')
    gen=root/'generator.txt';gen.write_text('synthetic generator',encoding='utf8')
    desc=v.write_source_proof(pkg,runtime,{'native/runtime-core/generator.txt':gen})
    assert len(v.info_record(desc))==120 and v.info_record(desc)[:8]==b'DTBINFO1'
    (runtime/'runtime-core.dll').write_bytes(fake_pe(b'fake runtime'))
    (runtime/'runtime-core.h').write_text('extern uint32_t dotty_fixture(void);\nextern uint64_t dotty_runtime_build_info(uint8_t *p, size_t n);\n',encoding='utf8')
    (runtime/'runtime-core.lib').write_bytes(b'fake import lib')
    art=v.artifacts(runtime);binding=v.binding_for(desc,art)
    manifest={'schema':v.PROOF_SCHEMA,'compiler_archive_sha256':v.PIN,'verified_fixture_suite':True,'verified_build_info':True,'artifacts':art,'runtime_binding':binding,'synthetic_test_fixture':True}
    manifest_path=runtime/'verified-runtime.json';write_json(manifest_path,manifest)
    assert v.validated_runtime(runtime)==binding
    host=fake_pe(b'fake host')
    receipt={'schema':'dotty-native-preview-build-v1','status':'compiled-only','host_sha256':v.sha(host),'runtime_binding':binding}
    receipt_raw=v.canonical(receipt)
    proof={'channel':'native-preview','synthetic_fixture_passed':True,'sha256':v.sha(host),'runtime_binding':binding,'host_build_receipt_sha256':v.sha(receipt_raw)}
    assert m.bound_runtime(host,proof,receipt_raw,runtime)[1]==binding
    # Exact staged copy check before/after build.
    staged=root/'staged';staged.mkdir()
    for n in ('runtime-core.dll','runtime-core.h','runtime-core.lib'):(staged/n).write_bytes((runtime/n).read_bytes())
    assert v.verify_copy(runtime,staged)==binding
    (staged/'runtime-core.lib').write_bytes(b'wrong')
    rejects(lambda:v.verify_copy(runtime,staged),'staged import lib mismatch')
    # Reviewed host proof and compiled receipt must both bind exact same artifact.
    guards=0
    for field in ('runtime_binding','host_build_receipt_sha256','synthetic_fixture_passed','sha256'):
        bad=copy.deepcopy(proof);bad.pop(field);rejects(lambda:m.bound_runtime(host,bad,receipt_raw,runtime),'missing proof '+field);guards+=1
    for field in binding:
        bad=copy.deepcopy(proof);bad['runtime_binding'][field]='mismatch'
        rejects(lambda:m.bound_runtime(host,bad,receipt_raw,runtime),'proof binding mismatch '+field);guards+=1
    for field,value in [('schema','bad'),('status','fixture-passed'),('host_sha256','0'*64),('runtime_binding',{})]:
        bad=copy.deepcopy(receipt);bad[field]=value;br=v.canonical(bad);bp=copy.deepcopy(proof);bp['host_build_receipt_sha256']=v.sha(br)
        rejects(lambda:m.bound_runtime(host,bp,br,runtime),'receipt mismatch '+field);guards+=1
    duplicate=b'{"schema":"bad",'+receipt_raw[1:]
    bp=copy.deepcopy(proof);bp['host_build_receipt_sha256']=v.sha(duplicate)
    rejects(lambda:m.bound_runtime(host,bp,duplicate,runtime),'duplicate receipt key');guards+=1
    for field,value in [('schema','legacy'),('verified_fixture_suite',False),('verified_fixture_suite',1),('verified_build_info',False),('compiler_archive_sha256','0'*64),('runtime_binding',{})]:
        bad=copy.deepcopy(manifest);bad[field]=value;write_json(manifest_path,bad)
        rejects(lambda:v.validated_runtime(runtime),'manifest '+field);guards+=1
    for field in ('verified_fixture_suite','verified_build_info','runtime_binding'):
        bad=copy.deepcopy(manifest);bad.pop(field);write_json(manifest_path,bad)
        rejects(lambda:v.validated_runtime(runtime),'missing manifest '+field);guards+=1
    write_json(manifest_path,manifest)
    # Runtime hash/length mismatches and source descriptor changes.
    for name in ('runtime-core.dll','runtime-core.h','runtime-core.lib',v.SOURCE_FILE):
        path=runtime/name;old=path.read_bytes();path.write_bytes(old+b'!')
        rejects(lambda:v.validated_runtime(runtime),'artifact changed '+name);guards+=1
        path.write_bytes(old)
    # Same export count but different name, with artifact hashes/binding
    # recomputed: source inventory still rejects disagreement.
    header=runtime/'runtime-core.h';old=header.read_bytes();header.write_bytes(old.replace(b'dotty_fixture',b'dotty_changed'))
    badart=v.artifacts(runtime);bad=copy.deepcopy(manifest);bad['artifacts']=badart;bad['runtime_binding']=v.binding_for(desc,badart);write_json(manifest_path,bad)
    rejects(lambda:v.validated_runtime(runtime),'same-count different export names');guards+=1
    header.write_bytes(old);write_json(manifest_path,manifest)
    # Valid independently changed artifact binding cannot be paired with the old
    # reviewed host receipt/proof (even though the new fake manifest is coherent).
    path=runtime/'runtime-core.dll';old=path.read_bytes();path.write_bytes(fake_pe(b'other fake runtime'))
    other=v.artifacts(runtime);bad=copy.deepcopy(manifest);bad['artifacts']=other;bad['runtime_binding']=v.binding_for(desc,other);write_json(manifest_path,bad)
    assert v.validated_runtime(runtime)==bad['runtime_binding']
    rejects(lambda:m.bound_runtime(host,proof,receipt_raw,runtime),'mix independently valid different runtime with host proof');guards+=1
    path.write_bytes(old);write_json(manifest_path,manifest)
    # Copied generated source identity changes detected even if original private
    # input-manifest omitted a source; canonical source manifest covers all.
    original_source=(pkg/'main.blood').read_bytes();(pkg/'main.blood').write_bytes(original_source+b'// change\n')
    rejects(lambda:v.verify_assembled(pkg,desc),'compiled source changed');guards+=1
    (pkg/'main.blood').write_bytes(original_source)
    info=pkg/v.INFO_FILE;original_info=info.read_bytes();info.write_bytes(original_info+b'// change\n')
    rejects(lambda:v.verify_assembled(pkg,desc),'generated build-info changed');guards+=1
    info.write_bytes(original_info)
    # The real native port recursively refuses ANY mapped extra file. Compare
    # the packager's mapped set to the actual compiled C++ declaration.
    port=(m.ROOT/'native/webview2/local-preview-port.hpp').read_text(encoding='utf-8')
    match=re.search(r'local_files\[\]\s*=\s*\{([^}]+)\}',port)
    assert match, 'native mapped asset declaration missing'
    native_ui=set(re.findall(r'L"([^"]+)"',match.group(1)))
    assert len(native_ui)==9 and set(m.UI)==native_ui
    assert set(m.NONMAPPED).isdisjoint(native_ui)
    # Exact full synthetic archive with fake PE and source-only placeholder UI
    # assets. Zip metadata must carry the runtime binding and receipt digest.
    repo=root/'repo';(repo/'dist').mkdir(parents=True);(repo/'app').mkdir()
    for n in (*m.UI,*m.NONMAPPED):
        f=repo/'app'/n;f.parent.mkdir(parents=True,exist_ok=True);f.write_bytes(b'synthetic asset')
    for n in ('LICENSE','NOTICE','CHANGELOG.md',*m.LICENSE_FILES):
        f=repo/n;f.parent.mkdir(parents=True,exist_ok=True);f.write_bytes(b'synthetic')
    (repo/'native/preview').mkdir(parents=True);(repo/'native/preview/CHANGELOG.md').write_bytes(b'synthetic')
    hostdir=root/'host';hostdir.mkdir();hostpath=hostdir/'DottyNativePreview.exe';hostpath.write_bytes(host)
    (hostdir/'host-build-receipt.json').write_bytes(receipt_raw)
    state=v.canonical({'appVersion':'0.14.0-preview.2.2.1','connected':False,'ready':False,'reply':None,'history':[],'preferences':{'micApproved':False}})
    presets=v.canonical({'en':[],'de':[]});(hostdir/'preview-state.json').write_bytes(state);(hostdir/'synthetic-presets.json').write_bytes(presets)
    proof['app_asset_sha256']={'preview-state.json':v.sha(state),'synthetic-presets.json':v.sha(presets)}
    proofpath=hostdir/'host-proof.json';write_json(proofpath,proof)
    atlas=root/'atlas';atlas.mkdir();asset=b'synthetic rgba';(atlas/'a.rgba').write_bytes(asset);atlasmanifest=root/'atlas.json';write_json(atlasmanifest,{'a.rgba':v.sha(asset)})
    m.ROOT=repo;dest=repo/'dist'/'test.zip'
    packed=m.package(hostpath,proofpath,runtime,atlas,atlasmanifest,dest)
    assert packed['runtime_executables']==2
    with zipfile.ZipFile(dest) as z:
        outer=json.loads(z.read('manifest.json'))
        assert outer['version']=='0.14.0-preview.2.2.1' and outer['runtime_binding']==binding and outer['host_build_receipt_sha256']==v.sha(receipt_raw)
        assert {n.removeprefix('ui-assets/') for n in z.namelist() if n.startswith('ui-assets/')}==native_ui
        assert set(m.NONMAPPED.values())<=set(z.namelist())
        assert set(m.LICENSE_FILES)<=set(z.namelist())
        assert set(n for n in z.namelist() if n.endswith(('.dll','.exe')))=={'DottyNativePreview.exe','runtime-core.dll'}
    bad=copy.deepcopy(proof);bad['runtime_binding']['export_count']+=1;write_json(proofpath,bad)
    faildest=repo/'dist'/'bad.zip'
    rejects(lambda:m.package(hostpath,proofpath,runtime,atlas,atlasmanifest,faildest),'full archive mismatch rejected before write');guards+=1
    assert not faildest.exists()
print(f'PASS native preview package path/PE guards, {guards} runtime/source/host binding rejection cases, exact synthetic two-runtime-file archive; no actual host/DLL execution')
