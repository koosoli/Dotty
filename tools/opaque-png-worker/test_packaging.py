import argparse, runpy, tempfile, zipfile
from pathlib import Path
from unittest import mock
ROOT=Path(__file__).resolve().parents[2]
api=runpy.run_path(str(ROOT/'build-opaque-png.py'))
p=argparse.ArgumentParser()
p.add_argument('--reviewed-worker',type=Path)
args=p.parse_args()
with tempfile.TemporaryDirectory() as tmp:
    root=Path(tmp); cache=api['cache_path'](root)
    assert api['worker_artifacts'](root)==()
    cache.parent.mkdir(parents=True)
    cache.write_bytes(b'wrong')
    assert api['worker_artifacts'](root)==()
    cache.unlink()
    if args.reviewed_worker:
        assert api['verified'](args.reviewed_worker)
        assert api['cache_tested'](args.reviewed_worker,root)==cache
        assert api['worker_artifacts'](root)==(cache,)
        archive=root/'test.zip'
        with zipfile.ZipFile(archive,'w') as z:z.write(cache,'app/'+api['NAME'])
        with zipfile.ZipFile(archive) as z:api['validate_packaged'](z,'app/'+api['NAME'],(cache,))
        cache.write_bytes(b'\0'*api['SIZE'])
        assert api['worker_artifacts'](root)==()
        with zipfile.ZipFile(archive,'w') as z:z.write(cache,'app/'+api['NAME'])
        with zipfile.ZipFile(archive) as z:
            try:api['validate_packaged'](z,'app/'+api['NAME'],(cache,))
            except RuntimeError:pass
            else:raise AssertionError('Corrupt archive accepted')
assert all(x.is_file() for x in api['source_files'](ROOT))
assert all(x.suffix not in ('.exe','.dll','.zip','.wasm') for x in api['source_files'](ROOT))
print('Optional cache: absent/mismatch/verified and exact source allowlist passed')
