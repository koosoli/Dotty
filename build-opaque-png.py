"""Package only the exact independently tested optional Blood PNG worker.

No implicit downloads/builds. Explicit acquisition/build instructions and
pinned source lock are in tools/opaque-png-worker/README.md. New PE builds
must pass semantic tests and have their reviewed digest pinned before use.
"""
from pathlib import Path
import argparse, hashlib, stat, sys
ROOT=Path(__file__).resolve().parent
NAME="dotty-opaque-worker.exe"
SIZE=619008
SHA256="5fae9a14716b1a653ba9ebb84fa2d8fa6e62fc2d9d4547d439a13e1c24a9bd5c"
SOURCE_NAMES=("main.blood","package.blood","source-lock.json","build.ps1","README.md","test_packaging.py","LICENSE","THIRD-PARTY-NOTICES.md","UNICODE-LICENSE.txt")
def source_files(root):
    return [root/"build-opaque-png.py",*(root/"tools"/"opaque-png-worker"/n for n in SOURCE_NAMES)]
def cache_path(root):
    return root/"toolchain"/"opaque-png-worker"/SHA256/NAME
def verified(file):
    try:
        info=file.lstat()
        if not stat.S_ISREG(info.st_mode) or info.st_size!=SIZE: return False
        with file.open("rb") as f:
            return hashlib.file_digest(f,"sha256").hexdigest()==SHA256
    except OSError:
        return False
def worker_artifacts(root=ROOT):
    if sys.platform!="win32": return ()
    artifact=cache_path(Path(root))
    if not verified(artifact):
        print("Optional Blood PNG worker omitted (exact tested cache absent or mismatched)")
        return ()
    return (artifact,)
def validate_packaged(zipfile,member,expected):
    present=member in zipfile.namelist()
    if present!=bool(expected):
        raise RuntimeError("Optional Blood PNG worker package membership differs")
    if present:
        info=zipfile.getinfo(member)
        if info.file_size!=SIZE: raise RuntimeError("Packaged Blood PNG worker size differs")
        with zipfile.open(member) as f:
            if hashlib.file_digest(f,"sha256").hexdigest()!=SHA256:
                raise RuntimeError("Packaged Blood PNG worker hash differs")
def cache_tested(source,root=ROOT):
    source=Path(source)
    if not verified(source): raise ValueError("Not the exact tested Blood PNG worker")
    target=cache_path(Path(root))
    target.parent.mkdir(parents=True,exist_ok=True)
    if target.exists():
        if not verified(target): raise ValueError("Existing cache differs; leave it for manual investigation")
    else:
        with target.open("xb") as f:
            f.write(source.read_bytes())
        if not verified(target): raise ValueError("Cached worker differs")
    return target
if __name__=="__main__":
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--cache-tested",type=Path,help="Explicitly stage the exact known tested executable; never accept arbitrary builds")
    args=p.parse_args()
    if args.cache_tested: print(cache_tested(args.cache_tested))
    else:
        for f in worker_artifacts(): print(f)
