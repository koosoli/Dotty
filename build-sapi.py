"""Build the optional Windows SAPI voice-label helper from a pinned Blood release.

The normal Dotty package works without a Blood compiler: when the verified
archive is not cached, the helper is omitted and System.Speech remains in
use. To obtain the compiler explicitly, run python build-sapi.py --fetch.
No globally installed or extracted compiler is trusted/reused.
"""
from pathlib import Path, PurePosixPath
from tempfile import TemporaryDirectory, NamedTemporaryFile, mkdtemp
from zipfile import ZipFile
import argparse, hashlib, json, os, re, shutil, stat, struct, subprocess, sys
import urllib.request

ROOT = Path(__file__).resolve().parent
VERSION = "0.0.26"
ARCHIVE_NAME = f"blood-{VERSION}-windows-x86_64.zip"
ARCHIVE_SHA256 = "99ce754484151e748bb0a02d67c5e2889c25ba56f1b1a805a28bc4d96d3f3cbb"
ARCHIVE_URL = f"https://github.com/anomalyco/blood/releases/download/v{VERSION}/{ARCHIVE_NAME}"
HELPER = "dotty-sapi-list.exe"
MANIFEST = "dotty-sapi-list.integrity.json"
SOURCE_FILES = ("package.blood", "main.blood", "sapi_list.c")
ARCHIVE_LIMIT = 150_000_000
HELPER_LIMIT = 512 * 1024

def archive_path(root):
    return root / "toolchain" / f"blood-{VERSION}" / ARCHIVE_NAME

def verify_archive(file):
    if file.stat().st_size > ARCHIVE_LIMIT:
        raise RuntimeError("Pinned Blood archive exceeds expected size")
    with file.open("rb") as f:
        digest = hashlib.file_digest(f, "sha256").hexdigest()
    if digest != ARCHIVE_SHA256:
        raise RuntimeError("Pinned Blood archive SHA256 mismatch")

def fetch_archive(root):
    target = archive_path(root)
    if target.is_file():
        verify_archive(target)
        return target
    target.parent.mkdir(parents=True, exist_ok=True)
    temporary = None
    try:
        # Only the explicitly selected official release may be fetched.
        with urllib.request.urlopen(ARCHIVE_URL, timeout=60) as response:
            with NamedTemporaryFile(dir=target.parent, prefix="blood-download-",
                                    delete=False) as out:
                temporary = Path(out.name)
                count = 0
                digest = hashlib.sha256()
                while data := response.read(1024 * 1024):
                    count += len(data)
                    if count > ARCHIVE_LIMIT:
                        raise RuntimeError("Blood archive too large")
                    out.write(data)
                    digest.update(data)
        if digest.hexdigest() != ARCHIVE_SHA256:
            raise RuntimeError("Downloaded Blood archive SHA256 mismatch")
        if target.exists():
            verify_archive(target)
        else:
            os.replace(temporary, target)
            temporary = None
        return target
    finally:
        if temporary is not None:
            temporary.unlink(missing_ok=True)

def extract_compiler(archive, target):
    # Re-extract the known immutable archive each build rather than trusting
    # mutable cached executables or std-store files. No user or source paths
    # are included in the resulting runtime package.
    with archive.open("rb") as f:
        if archive.stat().st_size > ARCHIVE_LIMIT:
            raise RuntimeError("Pinned Blood archive exceeds expected size")
        if hashlib.file_digest(f, "sha256").hexdigest() != ARCHIVE_SHA256:
            raise RuntimeError("Pinned Blood archive SHA256 mismatch")
        f.seek(0)
        with ZipFile(f) as z:
            seen = set()
            for item in z.infolist():
                name = item.filename
                rel = PurePosixPath(name)
                key = name.casefold().rstrip("/")
                if (not name or rel.is_absolute() or ".." in rel.parts or "\\" in name
                        or ":" in name or key in seen
                        or stat.S_ISLNK(item.external_attr >> 16)
                        or not (target / name).resolve().is_relative_to(target.resolve())):
                    raise RuntimeError("Unsafe member in pinned Blood archive")
                seen.add(key)
            z.extractall(target)
    return target / "bin" / "blood.exe"

def source_digest(package):
    digest = hashlib.sha256()
    for name in SOURCE_FILES:
        data = (package / name).read_bytes()
        digest.update(name.encode("ascii") + b"\0" + len(data).to_bytes(8, "little") + data)
    return digest.hexdigest()

def validate_binary(image):
    if not 64 <= len(image) <= HELPER_LIMIT or image[:2] != b"MZ":
        raise RuntimeError("Invalid native voice helper")
    pe = struct.unpack_from("<I", image, 0x3c)[0]
    if pe + 6 > len(image) or image[pe:pe+4] != b"PE\0\0" or struct.unpack_from("<H", image, pe+4)[0] != 0x8664:
        raise RuntimeError("Native voice helper is not Windows AMD64 PE")

def build_sapi(root=ROOT, *, verified_archive=None):
    """Return exact built (exe, integrity manifest), or () if absent.
    verified_archive exists solely for isolated/local build testing; the
    production package calls this with its fixed cache path.
    """
    if sys.platform != "win32":
        return ()
    root = Path(root).resolve()
    archive = Path(verified_archive) if verified_archive is not None else archive_path(root)
    if not archive.is_file():
        print("Optional SAPI helper omitted (pinned Blood archive not cached)")
        return ()
    package = root / "speech" / "sapi"
    app_version = json.loads((root / "app" / "package.json").read_text(encoding="utf-8"))["version"]
    if not isinstance(app_version, str) or not re.fullmatch(r"[a-zA-Z0-9.-]{1,128}", app_version):
        raise RuntimeError("Invalid application version")
    sources = source_digest(package)
    cache = root / "toolchain" / "sapi-helper"
    cache.mkdir(parents=True, exist_ok=True)
    flags = getattr(subprocess, "CREATE_NO_WINDOW", 0)
    env = dict(os.environ, BLOOD_JOBS="1")
    with TemporaryDirectory(prefix="verified-build-", dir=cache) as tmp:
        tmp = Path(tmp)
        compiler = extract_compiler(archive, tmp / "compiler")
        if not compiler.is_file():
            raise RuntimeError("Pinned archive is missing its compiler")
        version = subprocess.run([str(compiler), "--version"], env=env, check=True,
                                 text=True, capture_output=True, creationflags=flags).stdout.strip()
        if not re.match(r"^blood 0\.0\.26\b", version):
            raise RuntimeError("Unexpected Blood compiler")
        base = [str(compiler), "--db", str(tmp / "db")]
        for verb in ("check", "lint"):
            subprocess.run(base + [verb], cwd=package, env=env, check=True, creationflags=flags)
        built = tmp / HELPER
        subprocess.run(base + ["build", "dotty_sapi.main", "--offline", "-o", str(built)],
                       cwd=package, env=env, check=True, creationflags=flags)
        image = built.read_bytes()
        validate_binary(image)
        # Unique immutable per-build output avoids stale/racy helper+digest
        # pairs when packaging is run twice. No artifact is reused.
        output = Path(mkdtemp(prefix="artifact-", dir=cache))
        exe = output / HELPER
        shutil.copy2(built, exe)
        metadata = {
            "schema": 1,
            "helper": HELPER,
            "appVersion": app_version,
            "size": len(image),
            "sha256": hashlib.sha256(image).hexdigest(),
            "sourceSha256": sources,
            "compilerArchiveSha256": ARCHIVE_SHA256,
            "compilerVersion": version,
        }
        manifest = output / MANIFEST
        manifest.write_bytes((json.dumps(metadata, ensure_ascii=True, sort_keys=True,
                                         separators=(",", ":")) + "\n").encode("ascii"))
        return exe, manifest

if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--fetch", action="store_true", help="Download and verify the exact pinned official Blood archive")
    args = parser.parse_args()
    if args.fetch:
        if sys.platform != "win32":
            parser.error("--fetch is for Windows x64 only")
        fetch_archive(ROOT)
    for artifact in build_sapi(ROOT):
        print(artifact)
