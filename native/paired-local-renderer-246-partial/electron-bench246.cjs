'use strict';
const {app,BrowserWindow,session}=require('electron');
const fs=require('node:fs'),path=require('node:path');
const {pathToFileURL}=require('node:url');
const root=__dirname,src=path.join(root,'app'),profile=path.join(root,'electron-profile-'+process.pid);
if(!path.basename(root).startsWith('dotty-bench246-')||fs.existsSync(profile))throw Error('Unsafe fixture root');
fs.mkdirSync(profile);app.setPath('userData',profile);
for(const [k,v] of [['disable-background-networking',''],['disable-component-update',''],['disable-sync',''],['no-first-run',''],['host-resolver-rules','MAP * ~NOTFOUND'],['disable-features','OptimizationHints,MediaRouter'],['force-device-scale-factor','1']])app.commandLine.appendSwitch(k,v);
const sleep=ms=>new Promise(r=>setTimeout(r,ms));let violation=false,external=0;
app.whenReady().then(async()=>{
 const ses=session.defaultSession;ses.setPermissionRequestHandler((_w,_p,cb)=>cb(false));ses.setPermissionCheckHandler(()=>false);
 const prefix=pathToFileURL(src+path.sep).href;ses.webRequest.onBeforeRequest({urls:['<all_urls>']},(req,cb)=>{const bad=!req.url.startsWith(prefix);if(bad)external++;cb({cancel:bad});});
 const state=JSON.parse(fs.readFileSync(path.join(root,'paired-state.json'),'utf8'));
 if(state.connected||state.panel!=='none'||state.preferences.size!==135)throw Error('not disconnected 135 source');
 const win=new BrowserWindow({width:194,height:261,useContentSize:true,show:false,focusable:false,frame:false,resizable:false,transparent:true,skipTaskbar:true,
  webPreferences:{preload:path.join(root,'preload.cjs'),offscreen:true,backgroundThrottling:false,contextIsolation:true,nodeIntegration:false,sandbox:true,webSecurity:true,devTools:false}});
 win.on('show',()=>violation=true);win.on('focus',()=>violation=true);win.webContents.setWindowOpenHandler(()=>({action:'deny'}));win.webContents.on('will-navigate',e=>e.preventDefault());
 await win.loadFile(path.join(src,'avatar.html'));win.webContents.send('atlas-state',{state,preferences:state.preferences});await sleep(400);
 const safe=()=>!win.isVisible()&&!win.isFocused()&&!violation&&!external;
 const probe=await win.webContents.executeJavaScript("document.fonts.ready.then(()=>{const p=document.body.dataset;const q=document.querySelector('.mascot-wrap');const r=q?.getBoundingClientRect();return JSON.stringify({panel:p.panel,avatar:p.avatar,skin:p.skin,theme:p.theme,pose:p.pose,activity:p.activity,busy:p.busy,calling:p.calling,unread:p.unread,seeing:p.seeing,sleeping:p.sleeping,focus:document.hasFocus(),hover:!!q?.matches(':hover'),drafts:['chat-input','reply-input','code-input'].every(id=>document.getElementById(id)?.value===''),inner:[innerWidth,innerHeight],dpr:devicePixelRatio,mascot:r&&[r.width,r.height],animations:document.getAnimations().map(a=>a.animationName||a.transitionProperty||'WAAPI').sort()});})");
 const q=JSON.parse(probe);if(!safe()||q.panel!=='none'||q.focus||q.hover||!q.drafts||q.dpr!==1)throw Error('hidden source invalid');
 console.log('PROBE '+probe);console.log('READY '+app.getAppMetrics().map(m=>m.pid).join(' '));
 for(let i=0;i<180;i++){await sleep(100);if(!safe())throw Error('visible/focused/external request');}
 console.log('PASS hidden local source benchmark');app.quit();
}).catch(e=>{console.error(e.message);app.exit(1);});
