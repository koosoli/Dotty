"""Rehydrate exactly the checked native source closure into fresh ignored dist.
This does not build, start, install or read any Dotty profile.
"""
from pathlib import Path,PurePosixPath
import hashlib,json,re,subprocess,sys
HERE=Path(__file__).resolve().parent
REPO=HERE.parents[2]
def sha(b):return hashlib.sha256(b).hexdigest()
def require(ok,message):
 if not ok:raise ValueError(message)
def main():
 require(len(sys.argv)==2,'usage: materialize.py <new directory under repository/dist>')
 dest=Path(sys.argv[1]).resolve();dist=(REPO/'dist').resolve()
 require(dest.is_relative_to(dist) and dest!=dist and not dest.exists(),'fresh dist child required')
 index=json.loads((HERE/'INDEX.json').read_text(encoding='utf-8'));manifest=(HERE/'SOURCE.sha256').read_bytes()
 require(sha(manifest)==index['source_manifest_sha256'],'source manifest changed')
 base=index['base_commit'];require(bool(re.fullmatch('[a-f0-9]{40}',base)),'invalid snapshot commit')
 rows=index['files'];listed={}
 for ln in manifest.decode('utf-8-sig').splitlines():
  m=re.fullmatch(r'([a-f0-9]{64})  ([A-Za-z0-9._-]+)',ln);require(m is not None,'manifest syntax');h,n=m.groups();require(n not in listed,'duplicate source');listed[n]=h
 require(set(rows)==set(listed),'index and manifest differ');verified={}
 for name,row in rows.items():
  require(row['sha256']==listed[name],'index hash mismatch')
  if 'git_path' in row:
   p=PurePosixPath(row['git_path']);require(p.parts[0]=='native' and p.name==name and '..' not in p.parts,'invalid source git path')
   data=subprocess.check_output(['git','show',base+':'+str(p)],cwd=REPO)
  else:
   require(row.get('overlay')==name,'invalid overlay');file=HERE/'overlay'/name;require(file.is_file() and not file.is_symlink(),'overlay missing/redirected');data=file.read_bytes()
  require(len(data)==row['bytes'] and sha(data)==row['sha256'],'source mismatch '+name);verified[name]=data
 dest.mkdir(parents=False)
 for name,data in verified.items():(dest/name).write_bytes(data)
 (dest/'SOURCE.sha256').write_bytes(manifest)
 print(f'Verified and materialized {len(verified)} exact source files; no build or app launch.')
if __name__=='__main__':main()
