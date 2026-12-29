"""Compare packaged Dotty builds without opening windows or using live profiles.

Usage: python tools/visual-parity.py OLD_DOTTY_DIRECTORY NEW_DOTTY_DIRECTORY
Both are extracted portable packages. Pillow is required for RGBA comparison.
Scratch copies, logs and PNGs stay under dist/. Original packages are untouched.
"""
from pathlib import Path
import shutil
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

def run(source, target):
    assert (source / 'Dotty.exe').is_file()
    assert (source / 'resources/app/main.cjs').is_file()
    shutil.copytree(source, target)
    main = target / 'resources/app/main.cjs'
    code = main.read_text(encoding='utf-8')
    csv_supported = "process.argv.includes('--check-csv')" in code
    for before, after in PAIRS:
        if code.count(before) != 1:
            raise RuntimeError('Fixture patch no longer matches; update before launching')
        code = code.replace(before, after)
    main.write_bytes(code.encode('utf-8'))
    profile = target / 'profile'
    startup = subprocess.STARTUPINFO()
    startup.dwFlags |= subprocess.STARTF_USESHOWWINDOW
    startup.wShowWindow = subprocess.SW_HIDE
    args = [str(target/'Dotty.exe'), '--smoke', '--check-panels',
            '--check-compact', '--check-reply-image', '--check-outputs',
            '--check-xlsx', '--check-pptx', '--check-csv', '--user-data-dir='+str(profile)]
    with (target/'stdout.log').open('wb') as stdout, (target/'stderr.log').open('wb') as stderr:
        p = subprocess.run(args, cwd=target, startupinfo=startup,
                           creationflags=subprocess.CREATE_NO_WINDOW,
                           stdout=stdout, stderr=stderr, timeout=30)
    log = (target/'stdout.log').read_text(encoding='utf-8',errors='replace')
    if p.returncode or 'DOTTY_SMOKE XLSX ' not in log or 'DOTTY_SMOKE PPTX ' not in log or 'DOTTY_SMOKE avatar & isolated preload OK' not in log:
        raise RuntimeError(f'Smoke failed, see {target}')
    if csv_supported and 'DOTTY_SMOKE CSV ' not in log:
        raise RuntimeError(f'CSV smoke failed, see {target}')
    return profile

def main():
    if len(sys.argv) != 3:
        raise SystemExit(__doc__)
    d = ROOT/'dist'
    d.mkdir(exist_ok=True)
    root = Path(tempfile.mkdtemp(prefix='visual-parity-', dir=d))
    old, new = (run(Path(src).resolve(),root/name) for src,name in zip(sys.argv[1:],('before','after')))
    for name in ('avatar','chat','chart'):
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
    print('All synthetic visual fixtures match; logs and PNGs:',root)

if __name__ == '__main__':
    main()
