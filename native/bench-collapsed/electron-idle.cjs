// Same synthetic collapsed source, no official Dot and no visible windows.
'use strict';
const {app,BrowserWindow,session}=require('electron');
const fs=require('node:fs'),path=require('node:path');
const {pathToFileURL}=require('node:url');
const root=__dirname,src=path.join(root,'app'),profile=path.join(root,'profile-'+process.pid);
if(!path.basename(root).startsWith('dotty-idle-bench-')||fs.existsSync(profile))throw Error('Unsafe fixture');
fs.mkdirSync(profile);app.setPath('userData',profile);
for(const [k,v] of [['disable-background-networking',''],['disable-component-update',''],['disable-sync',''],['no-first-run',''],['host-resolver-rules','MAP * ~NOTFOUND'],['disable-features','OptimizationHints,MediaRouter']])app.commandLine.appendSwitch(k,v);
const sleep=ms=>new Promise(r=>setTimeout(r,ms));let violation=false;
app.whenReady().then(async()=>{
 const ses=session.defaultSession;ses.setPermissionRequestHandler((_w,_p,cb)=>cb(false));ses.setPermissionCheckHandler(()=>false);
 const prefix=pathToFileURL(src+path.sep).href;ses.webRequest.onBeforeRequest({urls:['<all_urls>']},(req,cb)=>cb({cancel:!req.url.startsWith(prefix)}));
 const win=new BrowserWindow({width:108,height:145,useContentSize:true,show:false,focusable:false,frame:false,resizable:false,transparent:true,skipTaskbar:true,
  webPreferences:{preload:path.join(root,'preload.cjs'),offscreen:true,backgroundThrottling:false,contextIsolation:true,nodeIntegration:false,sandbox:true,webSecurity:true,devTools:false}});
 win.on('show',()=>violation=true);win.on('focus',()=>violation=true);
 win.webContents.setWindowOpenHandler(()=>({action:'deny'}));win.webContents.on('will-navigate',e=>e.preventDefault());
 await win.loadFile(path.join(src,'avatar.html'));win.webContents.send('atlas-state',{avatarStyle:'bunny',size:75,hideToolsOnIdle:true,theme:'lilac',uiStyle:'pixel'});
 await sleep(500);
 const safe=()=>!win.isVisible()&&!win.isFocused()&&!violation;
 const dom=await win.webContents.executeJavaScript('document.fonts.ready.then(()=>({panel:document.body.dataset.panel,avatar:document.body.dataset.avatar,hover:document.querySelector(".mascot-wrap").matches(":hover"),focus:document.hasFocus()}))');
 if(!safe()||dom.panel!=='none'||dom.avatar!=='bunny'||dom.hover||dom.focus)throw Error('unexpected state');
 const image=await win.webContents.capturePage(undefined,{stayHidden:true});if(image.isEmpty()||!safe())throw Error('capture');
 fs.writeFileSync(path.join(root,'electron.png'),image.toPNG());console.log('READY electron');
 for(let i=0;i<120;i++){await sleep(100);if(!safe())throw Error('visible/focused');}
 console.log('PASS hidden, synthetic source only');app.quit();
}).catch(e=>{console.error(e.message);app.exit(1);});
