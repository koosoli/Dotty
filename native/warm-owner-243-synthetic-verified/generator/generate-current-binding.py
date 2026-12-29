"""Generate *fixture-only* connected atlas whitelist from exact current source proof.
No runtime/user flag can enable production. Existing approved binding/manifest hash
must be provided; never use older source or sample as live route authority.
"""
from pathlib import Path
import argparse,hashlib,json,re
p=argparse.ArgumentParser();p.add_argument('binding',type=Path);p.add_argument('atlas',type=Path);p.add_argument('expected_manifest_sha');p.add_argument('out',type=Path);a=p.parse_args();H=lambda f:hashlib.sha256(f.read_bytes()).hexdigest()
b=json.loads(a.binding.read_text(encoding='utf-8'));mfile=a.atlas/'manifest.json';assert H(mfile)==a.expected_manifest_sha.lower();m=json.loads(mfile.read_text(encoding='utf-8'));v=m['provenance'];assert not b['route_enabled'] and not v['route_enabled'] and v['independent_runs']==2 and v['full_frame_count']==64 and v['pixels_compared_per_run']==2635296
assert v['source_sha256']==b['exact_source'] and v['bootstrap_sha256']==b['bootstrap_sha256'] and v['runtime_sha256']==b['runtime_dll_sha256'] and v['runtime_export_count']==b['runtime_export_count'] and v['timing_token']==b['source_token'];assert re.fullmatch(r'\d+(?:\.\d+){3}',v['webview_version']);assert int(v['visual_digest'][:16],16)==v['visual_token'] and v['timing_token']!=v['visual_token']
identity=dict(v);visual_digest=identity.pop('visual_digest');identity.pop('visual_token');assert hashlib.sha256(json.dumps(identity,sort_keys=True,separators=(',',':')).encode()).hexdigest()==visual_digest
assert len(m['cases'])==6 and len(m['files'])==24 and {x.name for x in a.atlas.iterdir()}=={'manifest.json',*m['files'].keys()}
for n,h in m['files'].items():
 f=a.atlas/n;assert re.fullmatch(r'[a-z0-9.-]+',n) and '..' not in n and f.is_file() and not f.is_symlink() and f.stat().st_nlink==1 and not (getattr(f.lstat(),'st_file_attributes',0)&0x400) and H(f)==h
seen=set();records=[]
for r in m['cases']:
 assert r['kind']=='source-connected-idle-webview' and r['sampleOnly'] is True and r['visual_token']==v['visual_token'] and r['avatar']==r['theme']==r['flags']==0 and r['size']==135 and r['phase']==6 and r['tiles']==[]
 dpi,ms=r['dpi'],r['elapsed'];assert dpi in (96,144) and ms in (0,700,1400) and (dpi,ms) not in seen;seen.add((dpi,ms));assert (r['w'],r['h'])==((194,261) if dpi==96 else (291,392));assert re.fullmatch(r'connected-idle-bunny-(0|700|1400)-(96|144)-135-lilac-webview',r['id']);assert all(r['id']+suffix in m['files'] for suffix in ('.scene.pbgra','.hud.pbgra','.alpha','.dom'));records.append((r['id'],dpi,ms,r['w'],r['h']))
assert len(seen)==6 and not a.out.exists()
s=['#pragma once','#include <array>','#include <cstdint>','#include <string_view>','namespace dotty_connected_current {','// Exact current fixture assets only. Production remains disabled.','inline constexpr bool productionEnabled=false;',f'inline constexpr std::string_view manifestSha="{H(mfile)}", bindingSha="{H(a.binding)}", visualDigest="{visual_digest}", rendererVersion="{v["webview_version"]}", runtimeSha="{v["runtime_sha256"]}", bootstrapSha="{v["bootstrap_sha256"]}";',f'inline constexpr uint64_t timingToken={v["timing_token"]}ull,visualToken={v["visual_token"]}ull;','struct File{std::string_view name,sha;};','struct Record{std::string_view id;unsigned dpi,ms,width,height;};','inline constexpr std::array<File,24> files{{']
s += [f'{{"{n}","{h}"}},' for n,h in sorted(m['files'].items())];s+=['}};','inline constexpr std::array<Record,6> records{{'];s += [f'{{"{n}",{dpi},{ms},{w},{h}}},' for n,dpi,ms,w,h in sorted(records)];s+=['}};','}'];a.out.write_text('\n'.join(s)+'\n',encoding='utf-8');print('PASS exact current source atlas binding; generated fixture-only whitelist',H(a.out))
