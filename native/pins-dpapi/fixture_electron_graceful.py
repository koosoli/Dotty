"""Zero-window synthetic Electron safeStorage interoperability test.

Never opens, reads or touches any actual Dotty/account/profile or Local State.
Only a freshly generated, isolated no-window app and fixed synthetic plaintext.
"""
from pathlib import Path
import ctypes, shutil, subprocess, json

ROOT=Path(__file__).resolve().parent
assert ROOT.name=='agent-pins-dpapi' and ROOT.parent.name=='dist'
SOURCE=ROOT.parent/'blood6-release/Dotty'
RUNTIME=ROOT/'electron-fixture-repro'
APP=RUNTIME/'resources/app'
assert SOURCE.is_dir() and not RUNTIME.exists()
def ignore(path,names):
    if Path(path).name=='resources':
        return list(set(names)&{'app','app.asar','app.asar.unpacked'})
    return []
shutil.copytree(SOURCE,RUNTIME,ignore=ignore)
assert not APP.exists()
APP.mkdir()
(APP/'package.json').write_text(json.dumps({'name':'dotty-synthetic-safestorage','version':'1.0.0','main':'main.cjs'}),encoding='utf-8')
code=r'''
'use strict';
const {app,safeStorage,BrowserWindow}=require('electron');
const fs=require('node:fs'),path=require('node:path');
const assert=require('node:assert/strict');
const root=path.resolve(__dirname,'..','..','..');
const mode=process.argv.find(x=>x.startsWith('--fixture-mode='))?.split('=')[1];
if(!['write','reopen','wrong'].includes(mode))throw Error('fixture mode');
if(path.basename(root)!=='agent-pins-dpapi')throw Error('fixture root');
const profile=path.join(root,mode==='wrong'?'synthetic-profile-repro-b':'synthetic-profile-repro-a');
const requested=process.argv.find(x=>x.startsWith('--user-data-dir='))?.slice(16);
if(path.resolve(requested||'.')!==profile)throw Error('wrong fixture user data arg');
app.setName('DottySyntheticSafeStorageFixture');
app.setPath('userData',profile);
app.disableHardwareAcceleration();
app.commandLine.appendSwitch('disable-background-networking');
const file=path.join(root,'old-synthetic-repro.bin');
const message=JSON.stringify({v:1,items:['synthetic pin fixture ä 😀']});
async function valid(cipher){return (await safeStorage.decryptStringAsync(cipher)).result===message;}
app.whenReady().then(async()=>{
 if(app.getPath('userData')!==profile||BrowserWindow.getAllWindows().length)throw Error('fixture isolation');
 assert.equal(await safeStorage.isAsyncEncryptionAvailable(),true);
 if(mode==='write'){
  if(fs.existsSync(file))throw Error('fixture exists');
  const bytes=await safeStorage.encryptStringAsync(message);
  assert.ok(bytes.length>0&&bytes.length<=1048576&&!bytes.includes(Buffer.from(message)));
  assert.equal(await valid(bytes),true);
  const bytes2=await safeStorage.encryptStringAsync(message);
  const randomized=!bytes.equals(bytes2);
  const corrupt=Buffer.from(bytes);corrupt[corrupt.length-1]^=1;
  let rejected=false;try{rejected=!await valid(corrupt);}catch{rejected=true;}
  assert.equal(rejected,true);
  fs.writeFileSync(file,bytes,{flag:'wx'});
  const tag=bytes.subarray(0,3).toString('ascii');
  console.log(JSON.stringify({mode,version:process.versions.electron,bytes:bytes.length,prefix:/^v\d\d$/.test(tag)?tag:'other',sameProfileRoundtrip:true,corruptionRejected:rejected,randomized,noWindow:true}));
 }else{
  assert.ok(fs.statSync(file).isFile());
  let same=false,allowed=false;
  try{same=await valid(fs.readFileSync(file));allowed=true;}catch{}
  if(mode==='reopen')assert.ok(allowed&&same,'synthetic reopen failed');
  console.log(JSON.stringify({mode,version:process.versions.electron,accepted:allowed,matched: same,noWindow:true}));
 }
 if(BrowserWindow.getAllWindows().length)throw Error('fixture unexpectedly visible');
 await new Promise(r=>setTimeout(r,700));
 app.quit();
}).catch(e=>{console.error('synthetic fixture failure:',e.message);app.exit(1);});
setTimeout(()=>{console.error('synthetic fixture timeout');app.exit(1);},10000).unref();
'''
(APP/'main.cjs').write_text(code,encoding='utf-8')
for mode in ('write','reopen','wrong'):
    profile=ROOT/('synthetic-profile-b' if mode=='wrong' else 'synthetic-profile-a')
    startup=subprocess.STARTUPINFO()
    startup.dwFlags|=subprocess.STARTF_USESHOWWINDOW
    startup.wShowWindow=subprocess.SW_HIDE
    before=ctypes.windll.user32.GetForegroundWindow()
    with (ROOT/f'electron-repro-{mode}-stdout.log').open('wb') as stdout,(ROOT/f'electron-repro-{mode}-stderr.log').open('wb') as stderr:
        p=subprocess.run([str(RUNTIME/'Dotty.exe'),'--fixture-mode='+mode,'--user-data-dir='+str(profile)],
                         cwd=RUNTIME,startupinfo=startup,creationflags=subprocess.CREATE_NO_WINDOW|0x4000,
                         stdout=stdout,stderr=stderr,timeout=12)
    after=ctypes.windll.user32.GetForegroundWindow()
    print(mode,'exit',p.returncode,'foreground unchanged observation',before==after)
    print((ROOT/f'electron-repro-{mode}-stdout.log').read_text(encoding='utf-8',errors='replace'))
    if p.returncode:
        raise RuntimeError((ROOT/f'electron-repro-{mode}-stderr.log').read_text(encoding='utf-8',errors='replace'))
print('All zero-window synthetic Electron fixtures finished; no real profile or key read.')
