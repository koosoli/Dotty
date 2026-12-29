"""Rehydrate verified 2.5.7 source + exact 2.5.8 main controller retirement delta in fresh dist.
No build, app launch, selected user data or profile access. Generic English seed
version adjusted only; the distributed package has a separately bound proof.
"""
from pathlib import Path
import hashlib,json,re,subprocess,sys
HERE=Path(__file__).resolve().parent
REPO=HERE.parents[2]
def main():
 if len(sys.argv)!=2:raise ValueError('usage: materialize.py <new dist child>')
 dest=Path(sys.argv[1]).resolve();dist=(REPO/'dist').resolve()
 if not dest.is_relative_to(dist) or dest==dist or dest.exists():raise ValueError('fresh dist child only')
 delta=json.loads((HERE/'DELTA.json').read_text(encoding='utf-8'));assert delta['base']=='verified-source-257'
 changes={}
 for n,record in delta['files'].items():
  assert re.fullmatch(r'(?:adapters/)?[A-Za-z0-9._-]+',n) and Path(n).name not in ('.','..');f=HERE/'overlay'/n;assert f.is_file() and not f.is_symlink();b=f.read_bytes();assert len(b)==record['bytes'] and hashlib.sha256(b).hexdigest()==record['sha256'];changes[n]=b
 subprocess.check_call([sys.executable,str(HERE.parent/'verified-source-257/materialize.py'),str(dest)],cwd=REPO)
 for n,b in changes.items():
  path=dest/n;path.parent.mkdir(parents=True,exist_ok=True);path.write_bytes(b)
 seed=dest/'preview-state.json';state=json.loads(seed.read_text(encoding='utf-8-sig'));assert not state.get('connected') and not state.get('ready') and not state.get('reply');state['appVersion']=delta['version'];seed.write_text(json.dumps(state,ensure_ascii=False,indent=2)+'\n',encoding='utf-8',newline='\n')
 print(f'Applied {len(changes)} exact verified delta sources; no build or app launch.')
if __name__=='__main__':main()
