"""Compare packaged Dotty builds without opening windows or using live profiles.

Usage: python tools/visual-parity.py OLD_DOTTY_DIRECTORY NEW_DOTTY_DIRECTORY
Both are extracted portable packages. Pillow is required for RGBA comparison.
Scratch copies, logs and PNGs stay under dist/. Original packages are untouched.
"""
from pathlib import Path
import shutil
import ctypes
import subprocess
import sys
import tempfile
from PIL import Image, ImageChops

ROOT = Path(__file__).resolve().parent.parent
PAIRS = [
    ("layout();avatar.showInactive();publish();", "layout();publish();"),
    ("if(focus){avatar.show();avatar.focus();if(name==='chat'){chatFocusEpoch++;avatar.webContents.focus();}}else if(!visible(avatar))avatar.showInactive();",
     "if(focus&&name==='chat')chatFocusEpoch++;"),
    ("nativeTheme.on('updated',publish);permissions();visionPermissions();createAvatar();activateShortcuts();tray=new Tray(nativeImage.createFromPath(path.join(__dirname,'icon.png')));tray.setToolTip('Dotty');tray.on('click',()=>{if(!visible(avatar))avatar.showInactive();else toggle();});tray.on('right-click',()=>tray.popUpContextMenu(menu()));",
     "nativeTheme.on('updated',publish);permissions();visionPermissions();createAvatar();"),
    ("app.whenReady().then(()=>{readPrefs();",
     "app.whenReady().then(()=>{readPrefs();if(!isolated||isPersonalDotUrl(prefs.url)){app.quit();return;}prefs.animations=false;"),
    ("opts.webPreferences.autoplayPolicy='no-user-gesture-required';",
     "opts.webPreferences.offscreen=true;opts.webPreferences.backgroundThrottling=false;opts.webPreferences.autoplayPolicy='no-user-gesture-required';"),
    ("appVersion:APP_VERSION", "appVersion:'fixture'"),
    ("pose:core.dotty_pose(state,Math.max(0,Date.now()-start)>>>0,unread)", "pose:core.dotty_pose(state,0,unread)"),
    ("   const testChart=", """   const visualCapture=async(name)=>{await avatar.webContents.executeJavaScript('document.fonts.ready.then(()=>true)');await new Promise(r=>setTimeout(r,200));if(avatar.isVisible()||avatar.isFocused())throw Error('Visible/active visual fixture');const img=await avatar.webContents.capturePage(undefined,{stayHidden:true});if(img.isEmpty())throw Error('Empty visual fixture');fs.writeFileSync(path.join(app.getPath('userData'),name+'.png'),img.toPNG());};
   setPanel('none',false);await visualCapture('avatar');
   setPanel('chat',false);await visualCapture('chat');
   const testChart="""),
    ("   console.log('DOTTY_SMOKE local chart OK');",
     "   console.log('DOTTY_SMOKE local chart OK');await visualCapture('chart');"),
]

def replace(s,before,after):
    if s.count(before)!=1: raise RuntimeError(f'Fixture source mismatch: {before}')
    return s.replace(before,after)
def scene_capture(code, native):
    a=code.index("   if(process.argv.includes('--check-scene')){")
    b=code.index("   if(process.argv.includes('--check-outputs')){",a)
    block=code[a:b]
    block=replace(block,"     const report=await avatar.webContents.executeJavaScript(",\
                 "     if(avatar.isVisible()||avatar.isFocused())throw Error('Visible/active scene fixture');\n     const report=await avatar.webContents.executeJavaScript(")
    block=replace(block,"       const initial=snapshot(),controls=host.querySelectorAll('.scene-preview button');",
                 "       const initial=snapshot(),controls=host.querySelectorAll('.scene-preview button');const sceneFrames=[initial];")
    if native:
        block=replace(block,"         if(snapshot()===initial)return 'orbit unchanged';","         if(snapshot()===initial)return 'orbit unchanged';sceneFrames.push(snapshot());")
        block=replace(block,"         if(snapshot()!==initial)return 'reset mismatch';","         if(snapshot()!==initial)return 'reset mismatch';sceneFrames.push(snapshot());")
    else:
        block=replace(block,"controls[i].click();if(snapshot()===initial)return 'orbit unchanged';","controls[i].click();if(snapshot()===initial)return 'orbit unchanged';sceneFrames.push(snapshot());")
        block=replace(block,"controls[4].click();if(snapshot()!==initial)return 'reset mismatch';","controls[4].click();if(snapshot()!==initial)return 'reset mismatch';sceneFrames.push(snapshot());")
    block=replace(block,"return !host.querySelector('canvas')&&host.textContent==='plain reply';",
                         "return !host.querySelector('canvas')&&host.textContent==='plain reply'?{sceneFrames}:'replacement mismatch';")
    block=replace(block,"if(report!==true)throw Error(String(report));",
                  "if(!Array.isArray(report?.sceneFrames)||report.sceneFrames.length!==9)throw Error(String(report));\n     if(avatar.isVisible()||avatar.isFocused())throw Error('Visible/active scene fixture');\n     report.sceneFrames.forEach((v,i)=>fs.writeFileSync(path.join(app.getPath('userData'),'scene-'+i+'.png'),Buffer.from(v.split(',')[1],'base64')));")
    return code[:a]+block+code[b:]


def run(source, target):
    assert (source / 'Dotty.exe').is_file()
    assert (source / 'resources/app/main.cjs').is_file()
    shutil.copytree(source, target)
    main = target / 'resources/app/main.cjs'
    code = main.read_text(encoding='utf-8')
    csv_supported = "process.argv.includes('--check-csv')" in code
    speech_supported = "process.argv.includes('--check-speech-text')" in code
    document_supported = "process.argv.includes('--check-document-text')" in code
    project_supported = "process.argv.includes('--check-project-preview')" in code
    sapi_supported = "process.argv.includes('--check-sapi-list')" in code
    opaque_supported = "process.argv.includes('--check-opaque-worker')" in code
    host_supported = "process.argv.includes('--check-host-state')" in code
    for before, after in PAIRS:
        if code.count(before) != 1:
            raise RuntimeError('Fixture patch no longer matches; update before launching')
        code = code.replace(before, after)
    scene_supported = "process.argv.includes('--check-scene')" in code
    if scene_supported:
        code = scene_capture(code, "c.dataset.sceneEngine!=='blood'" in code)
    main.write_bytes(code.encode('utf-8'))
    profile = target / 'profile'
    startup = subprocess.STARTUPINFO()
    startup.dwFlags |= subprocess.STARTF_USESHOWWINDOW
    startup.wShowWindow = subprocess.SW_HIDE
    args = [str(target/'Dotty.exe'), '--smoke', '--check-panels',
            '--check-compact', '--check-reply-image', '--check-outputs',
            '--check-xlsx', '--check-pptx', '--check-csv', '--check-speech-text', '--check-document-text', '--check-project-preview', '--check-sapi-list', '--check-host-state', '--check-opaque-worker', *(['--check-scene'] if scene_supported else []), '--user-data-dir='+str(profile)]
    foreground_before=ctypes.windll.user32.GetForegroundWindow()
    with (target/'stdout.log').open('wb') as stdout, (target/'stderr.log').open('wb') as stderr:
        p = subprocess.run(args, cwd=target, startupinfo=startup,
                           creationflags=subprocess.CREATE_NO_WINDOW|0x4000,
                           stdout=stdout, stderr=stderr, timeout=30)
    print(target.name,'foreground handle unchanged:',foreground_before==ctypes.windll.user32.GetForegroundWindow())
    log = (target/'stdout.log').read_text(encoding='utf-8',errors='replace')
    if p.returncode or 'DOTTY_SMOKE XLSX ' not in log or 'DOTTY_SMOKE PPTX ' not in log or 'DOTTY_SMOKE avatar & isolated preload OK' not in log:
        raise RuntimeError(f'Smoke failed, see {target}')
    if csv_supported and 'DOTTY_SMOKE CSV ' not in log:
        raise RuntimeError(f'CSV smoke failed, see {target}')
    if opaque_supported and 'DOTTY_SMOKE opaque PNG OK' not in log:
        raise RuntimeError(f'Opaque PNG worker smoke failed, see {target}')
    if host_supported and 'DOTTY_SMOKE host state OK' not in log:
        raise RuntimeError(f'Host state smoke failed, see {target}')
    if sapi_supported and 'DOTTY_SMOKE SAPI labels OK' not in log:
        raise RuntimeError(f'SAPI label smoke failed, see {target}')
    if project_supported and 'DOTTY_SMOKE project preview OK' not in log:
        raise RuntimeError(f'Project preview smoke failed, see {target}')
    if document_supported and 'DOTTY_SMOKE document text/PDF OK' not in log:
        raise RuntimeError(f'Document text/PDF smoke failed, see {target}')
    if speech_supported and 'DOTTY_SMOKE speech text OK' not in log:
        raise RuntimeError(f'Speech text smoke failed, see {target}')
    if scene_supported and 'DOTTY_SMOKE scene orbit, reset, close, replacement OK' not in log:
        raise RuntimeError(f'Scene smoke failed, see {target}')
    return profile

def main():
    if len(sys.argv) != 3:
        raise SystemExit(__doc__)
    d = ROOT/'dist'
    d.mkdir(exist_ok=True)
    root = Path(tempfile.mkdtemp(prefix='visual-parity-', dir=d))
    sources=[Path(src).resolve() for src in sys.argv[1:]]
    old, new = (run(src,root/name) for src,name in zip(sources,('before','after')))
    names=['avatar','chat','chart']
    if (old/'scene-0.png').exists() or (new/'scene-0.png').exists():
        names.extend('scene-'+str(i) for i in range(9))
    for name in names:
        a, b = [Image.open(p/(name+'.png')).convert('RGBA') for p in (old,new)]
        if a.size != b.size:
            raise RuntimeError(f'{name}: dimensions changed')
        if not b.getchannel('A').getbbox():
            raise RuntimeError(f'{name}: transparent/empty image')
        # RGBA getbbox can ignore RGB differences when alpha difference is zero.
        changed = sum(any(px) for px in ImageChops.difference(a,b).getdata())
        print(name, a.size, 'changed pixels:', changed)
        if changed:
            raise RuntimeError(f'{name}: visual mismatch; review PNGs in {root}')
    # Keep compact evidence, not the two copied Electron runtimes. Only clean
    # directories created by this invocation, and only after every check passed.
    if root.resolve().parent != d.resolve() or not root.name.startswith('visual-parity-'):
        raise RuntimeError('Unexpected fixture root; refusing cleanup')
    evidence=root/'evidence'
    evidence.mkdir()
    for profile in (old,new):
        target=profile.parent
        if target.resolve().parent != root.resolve() or target.name not in ('before','after') or target.is_symlink() or target.resolve() in sources:
            raise RuntimeError('Unexpected scratch path; refusing cleanup')
        out=evidence/target.name;out.mkdir()
        for name in names:shutil.copy2(profile/(name+'.png'),out/(name+'.png'))
        for log in ('stdout.log','stderr.log'):shutil.copy2(target/log,out/log)
        shutil.rmtree(target)
    print('All synthetic visual fixtures match; logs and PNGs:',evidence)

if __name__ == '__main__':
    main()
