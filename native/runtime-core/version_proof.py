"""Deterministic pure runtime source/ABI proof. Build/review tooling only; no profile/device/project execution."""
from pathlib import Path, PurePosixPath
import ctypes as C
import hashlib, json, os, re, stat, struct, sys

PIN = "99ce754484151e748bb0a02d67c5e2889c25ba56f1b1a805a28bc4d96d3f3cbb"
COMPILER = "0.0.26"
SOURCE_SCHEMA = "dotty-runtime-source-v1"
PROOF_SCHEMA = "dotty-runtime-proof-v1"
BINDING_SCHEMA = "dotty-runtime-binding-v1"
ABI_VERSION = 1
INFO_MAGIC = b"DTBINFO1"
INFO_EXPORT = "dotty_runtime_build_info"
INFO_FILE = "runtime-build-info.blood"
SOURCE_FILE = "runtime-source-manifest.json"
INFO_BYTES = 120
EXPORT_RE = re.compile(r'@export\s*\(\s*"([A-Za-z_][A-Za-z0-9_]*)"\s*\)')
HEADER_RE = re.compile(r"(?m)^extern\s+[^;\r\n]+?\s+([A-Za-z_][A-Za-z0-9_]*)\(")
HASH_RE = re.compile(r"[0-9a-f]{64}\Z")
NAME_RE = re.compile(r"[A-Za-z_][A-Za-z0-9_]*\Z")
LIMITS = {"runtime-core.dll": 8*1024*1024, "runtime-core.h": 512*1024,
          "runtime-core.lib": 2*1024*1024, SOURCE_FILE: 1024*1024}
REPARSE = getattr(stat,"FILE_ATTRIBUTE_REPARSE_POINT",0x400)

def sha(data): return hashlib.sha256(data).hexdigest()
def canonical(value): return (json.dumps(value,sort_keys=True,separators=(",",":"),ensure_ascii=True,allow_nan=False)+"\n").encode("ascii")
def require(value,message):
    if not value: raise ValueError(message)
def unique_object(pairs):
    out={}
    for k,v in pairs:
        require(k not in out,"duplicate JSON key")
        out[k]=v
    return out
def json_unique(data):
    return json.loads(data,object_pairs_hook=unique_object,parse_constant=lambda _: (_ for _ in ()).throw(ValueError("nonfinite JSON")))
def hash_ok(value): return isinstance(value,str) and HASH_RE.fullmatch(value) is not None
def safe_relative(name):
    require(isinstance(name,str) and name and len(name)<=240 and "\\" not in name and ":" not in name and "\x00" not in name,"unsafe manifest path")
    path=PurePosixPath(name)
    require(not path.is_absolute() and all(v not in (".","..") for v in path.parts) and str(path)==name,"unsafe manifest path")
    return path
def read_regular(path,limit):
    path=Path(path); before=path.lstat()
    require(stat.S_ISREG(before.st_mode) and not path.is_symlink() and not (getattr(before,"st_file_attributes",0)&REPARSE) and before.st_nlink==1 and 0<=before.st_size<=limit,"not bounded single-link regular input")
    with path.open("rb") as f:
        opened=os.fstat(f.fileno())
        require((opened.st_dev,opened.st_ino,opened.st_size,opened.st_mtime_ns)==(before.st_dev,before.st_ino,before.st_size,before.st_mtime_ns),"file identity changed")
        data=f.read(limit+1); after=os.fstat(f.fileno())
    latest=path.lstat()
    require(len(data)==before.st_size and (after.st_dev,after.st_ino,after.st_size,after.st_mtime_ns)==(before.st_dev,before.st_ino,before.st_size,before.st_mtime_ns) and (latest.st_dev,latest.st_ino,latest.st_size,latest.st_mtime_ns)==(before.st_dev,before.st_ino,before.st_size,before.st_mtime_ns),"input changed")
    return data
def artifact_path(root,name):
    root=Path(root).resolve(); relative=safe_relative(name); path=root.joinpath(*relative.parts)
    require(path.resolve()==path.absolute() and path.resolve().is_relative_to(root),"artifact path redirect")
    return path
def entry(name,data):
    return {"name":name,"bytes":len(data),"sha256":sha(data)}
def inventory(names):
    names=list(names)
    require(0<len(names)<=512 and len(set(names))==len(names) and all(NAME_RE.fullmatch(n) and not n.startswith("blood_") for n in names),"invalid export inventory")
    return sorted(names)
def inventory_sha(names):
    names=inventory(names)
    return sha(("\n".join(names)+"\n").encode("ascii"))
def header_inventory(data):
    text=data.decode("utf-8-sig")
    return inventory(n for n in HEADER_RE.findall(text) if not n.startswith("blood_"))

def assembled_files(pkg):
    pkg=Path(pkg).resolve()
    files=[]
    paths=[p for p in pkg.rglob("*.blood") if p.relative_to(pkg).as_posix()!=INFO_FILE]+[pkg/"package.blood"]
    # package.blood itself is in *.blood; retain one entry.
    paths=sorted(set(paths),key=lambda p:p.relative_to(pkg).as_posix())
    for p in paths:
        name=p.relative_to(pkg).as_posix()
        data=read_regular(artifact_path(pkg,name),16*1024*1024)
        files.append(entry(name,data))
    require(any(e["name"]=="package.blood" for e in files),"no package manifest")
    return files

def source_inventory(pkg):
    names=[]
    for f in assembled_files(pkg):
        if f["name"]=="package.blood":continue
        text=read_regular(artifact_path(pkg,f["name"]),16*1024*1024).decode("utf-8-sig")
        names.extend(EXPORT_RE.findall(text))
    require(INFO_EXPORT not in names,"reserved build-info export")
    return inventory(names+[INFO_EXPORT])

def source_manifest(pkg,generators):
    pkg=Path(pkg)
    require(not (pkg/INFO_FILE).exists(),"reserved generated runtime build-info already exists")
    package=read_regular(pkg/"package.blood",1024*1024).decode("utf-8-sig")
    # This schema covers the existing pure Blood package only. A future native
    # C/C++/library input must be fingerprinted explicitly, not silently omitted.
    require(not re.search(r"\b(c_sources|cpp_sources|c_flags|libs|library_paths)\s*:",package),"non-Blood package input needs explicit source-proof schema")
    provenance=[entry(name,read_regular(path,16*1024*1024)) for name,path in sorted(generators.items())]
    require(bool(provenance),"generator provenance required")
    desc={"schema":SOURCE_SCHEMA,"abi_version":ABI_VERSION,"compiler_archive_sha256":PIN,
          "compiler_version":COMPILER,"target":"x86_64-pc-windows-msvc","emit":"cdylib",
          "build_flags":["--emit","cdylib","--offline"],"generators":provenance,
          "files":assembled_files(pkg),"exports":source_inventory(pkg)}
    validate_source(desc)
    return desc

def validate_entries(items,source=False):
    require(type(items) is list and 0<len(items)<=1024,"invalid manifest entries")
    names=[]
    for e in items:
        require(type(e) is dict and set(e)=={"name","bytes","sha256"},"invalid manifest entry")
        name=e["name"];safe_relative(name)
        require(type(e["bytes"]) is int and 0<=e["bytes"]<=16*1024*1024 and hash_ok(e["sha256"]),"invalid entry digest/size")
        if source:require(name.endswith(".blood") and name!=INFO_FILE,"invalid assembled input path")
        names.append(name)
    require(names==sorted(set(names)),"noncanonical/duplicate entry names")
    if source:require("package.blood" in names,"missing package manifest")
def validate_source(desc):
    require(type(desc) is dict and set(desc)=={"schema","abi_version","compiler_archive_sha256","compiler_version","target","emit","build_flags","generators","files","exports"},"invalid source manifest shape")
    require(desc["schema"]==SOURCE_SCHEMA and type(desc["abi_version"]) is int and desc["abi_version"]==ABI_VERSION,"unsupported runtime source/ABI schema")
    require(desc["compiler_archive_sha256"]==PIN and desc["compiler_version"]==COMPILER and desc["target"]=="x86_64-pc-windows-msvc" and desc["emit"]=="cdylib" and desc["build_flags"]==["--emit","cdylib","--offline"],"unexpected runtime build options")
    validate_entries(desc["generators"]);validate_entries(desc["files"],True)
    require(type(desc["exports"]) is list and desc["exports"]==inventory(desc["exports"]) and INFO_EXPORT in desc["exports"],"invalid source export inventory")

def info_record(desc):
    validate_source(desc)
    return (INFO_MAGIC+struct.pack("<IIII",1,ABI_VERSION,len(desc["exports"]),0)+bytes.fromhex(sha(canonical(desc)))+bytes.fromhex(PIN)+bytes.fromhex(inventory_sha(desc["exports"])))
def render_blood(desc):
    raw=info_record(desc);require(len(raw)==INFO_BYTES,"internal build-info size")
    values=",".join([str(raw[0])+"u8"]+[str(x) for x in raw[1:]])
    # Build-info generated module is excluded from descriptor to avoid circular
    # fingerprint, but template/proof generator file digest is included.
    return ("namespace dotty\n\n"
            "// Deterministic generated public build identity; no OS/user data.\n"
            '@export("dotty_runtime_build_info") pub fn runtime_build_info(mut out: [u8]) -> u64 {\n'
            f"    if out.len() != {INFO_BYTES} {{ return 0 }}\n"
            f"    let proof=[{values}]\n"
            f"    for i in 0..{INFO_BYTES} {{ out[i]=proof[i] }}\n"
            f"    {INFO_BYTES}\n"
            "}\n\n"
            'test "runtime build identity fixed output and invalid buffer" {\n'
            f"    let out=Vec.filled<u8>({INFO_BYTES},0)\n"
            f"    assert runtime_build_info(mut out.items.slice_mut(0,{INFO_BYTES}))=={INFO_BYTES}\n"
            "    assert out[0]==68 && out[7]==49\n"
            "    assert runtime_build_info(mut out.items.slice_mut(0,8))==0\n"
            "    assert out[0]==68 && out[7]==49\n"
            "}\n").encode("ascii")
def write_source_proof(pkg,out_dir,generators):
    pkg=Path(pkg);out_dir=Path(out_dir)
    desc=source_manifest(pkg,generators)
    (out_dir/SOURCE_FILE).write_bytes(canonical(desc))
    (pkg/INFO_FILE).write_bytes(render_blood(desc))
    return desc

def read_source(dir):
    raw=read_regular(artifact_path(dir,SOURCE_FILE),LIMITS[SOURCE_FILE])
    desc=json_unique(raw);validate_source(desc)
    require(raw==canonical(desc),"noncanonical source manifest")
    return desc,raw
def verify_assembled(pkg,desc):
    require(assembled_files(pkg)==desc["files"],"assembled source changed")
    require(source_inventory(pkg)==desc["exports"],"source exports changed")
    require(read_regular(artifact_path(pkg,INFO_FILE),1024*1024)==render_blood(desc),"generated build-info changed")
def artifacts(dir):
    return {name:{"sha256":sha(raw),"bytes":len(raw)} for name in LIMITS
            for raw in [read_regular(artifact_path(dir,name),LIMITS[name])]}
def binding_for(desc,art):
    validate_source(desc)
    require(type(art) is dict and set(art)==set(LIMITS),"invalid runtime artifact inventory")
    for n,e in art.items():
        require(type(e) is dict and set(e)=={"sha256","bytes"} and hash_ok(e["sha256"]) and type(e["bytes"]) is int and 0<e["bytes"]<=LIMITS[n],"invalid runtime artifact metadata")
    raw=canonical(desc)
    require(art[SOURCE_FILE]=={"sha256":sha(raw),"bytes":len(raw)},"source manifest artifact mismatch")
    return {"schema":BINDING_SCHEMA,"abi_version":ABI_VERSION,"compiler_archive_sha256":PIN,
            "runtime_sha256":art["runtime-core.dll"]["sha256"],"runtime_bytes":art["runtime-core.dll"]["bytes"],
            "header_sha256":art["runtime-core.h"]["sha256"],"header_bytes":art["runtime-core.h"]["bytes"],
            "import_lib_sha256":art["runtime-core.lib"]["sha256"],"import_lib_bytes":art["runtime-core.lib"]["bytes"],
            "source_build_id":sha(raw),"export_inventory_sha256":inventory_sha(desc["exports"]),"export_count":len(desc["exports"]),
            "build_info_sha256":sha(info_record(desc))}
def verify_build_info(dir,pkg):
    # Trusted freshly built artifact only. This command loads that DLL solely to
    # read fixed public build-info bytes; no paths/commands/data passed to it.
    desc,_=read_source(dir);verify_assembled(pkg,desc)
    art=artifacts(dir)
    require(header_inventory(read_regular(artifact_path(dir,"runtime-core.h"),LIMITS["runtime-core.h"]))==desc["exports"],"built header export inventory mismatch")
    dll=C.CDLL(str(artifact_path(dir,"runtime-core.dll")))
    dll.blood_thread_enter.restype=C.c_int32;dll.blood_last_trap_code.restype=C.c_int32
    require(dll.blood_thread_enter()==0,"Blood runtime thread enter failed")
    try:
        f=dll.dotty_runtime_build_info;f.argtypes=[C.POINTER(C.c_uint8),C.c_size_t];f.restype=C.c_uint64
        out=(C.c_uint8*INFO_BYTES)(*([0xa5]*INFO_BYTES))
        require(f(out,INFO_BYTES)==INFO_BYTES and dll.blood_last_trap_code()==0 and bytes(out)==info_record(desc),"runtime build-info mismatch")
        for size in (0,1,INFO_BYTES-1,INFO_BYTES+1):
            invalid=(C.c_uint8*(INFO_BYTES+1))(*([0x5a]*(INFO_BYTES+1)))
            require(f(invalid,size)==0 and dll.blood_last_trap_code()==0 and bytes(invalid)==b"\x5a"*(INFO_BYTES+1),"runtime build-info output bound mismatch")
    finally: dll.blood_thread_leave()
    require(artifacts(dir)==art,"runtime artifacts changed during build-info verification")
    return {"runtime_binding":binding_for(desc,art),"artifacts":art}
def validated_runtime(dir):
    raw=read_regular(artifact_path(dir,"verified-runtime.json"),65536)
    manifest=json_unique(raw)
    require(type(manifest) is dict and manifest.get("schema")==PROOF_SCHEMA and manifest.get("compiler_archive_sha256")==PIN and manifest.get("verified_fixture_suite") is True and manifest.get("verified_build_info") is True,"reviewed runtime fixtures/build-info proof required")
    desc,_=read_source(dir);art=artifacts(dir)
    require(canonical(manifest.get("artifacts"))==canonical(art),"runtime artifact manifest mismatch")
    header=read_regular(artifact_path(dir,"runtime-core.h"),LIMITS["runtime-core.h"])
    require(header_inventory(header)==desc["exports"],"runtime header inventory mismatch")
    binding=binding_for(desc,art)
    require(canonical(manifest.get("runtime_binding"))==canonical(binding),"runtime binding mismatch")
    return binding
def verify_copy(dir,dest):
    binding=validated_runtime(dir)
    for n,key,sizekey in (("runtime-core.dll","runtime_sha256","runtime_bytes"),("runtime-core.h","header_sha256","header_bytes"),("runtime-core.lib","import_lib_sha256","import_lib_bytes")):
        data=read_regular(artifact_path(dest,n),LIMITS[n])
        require(sha(data)==binding[key] and len(data)==binding[sizekey],"host-staged runtime copy mismatch")
    return binding
def main(argv):
    require(len(argv)>=2,"version_proof.py verify-build|binding|verify-copy <trusted artifact> [package/copy]")
    mode=argv[0];root=Path(argv[1]).resolve()
    if mode=="verify-build" and len(argv)==3:result=verify_build_info(root,Path(argv[2]).resolve())
    elif mode=="binding" and len(argv)==2:result=validated_runtime(root)
    elif mode=="verify-copy" and len(argv)==3:result=verify_copy(root,Path(argv[2]).resolve())
    else:raise ValueError("invalid version-proof command")
    sys.stdout.write(canonical(result).decode("ascii"))
if __name__=="__main__":
    try:main(sys.argv[1:])
    except (ValueError,OSError,KeyError,TypeError) as e:
        print("runtime proof rejected: "+str(e),file=sys.stderr);sys.exit(1)
