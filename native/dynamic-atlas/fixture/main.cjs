'use strict';
const {app,BrowserWindow,session}=require('electron');
const fs=require('node:fs'),path=require('node:path');
const {pathToFileURL}=require('node:url');
const root=path.dirname(__dirname),local=path.join(root,'app'),output=path.join(root,'captures');
const profile=path.join(root,'dynamic-profile-'+process.pid);
if(path.basename(root)!=='agent-native-dynamic'||fs.existsSync(profile))throw Error('Unsafe fixture directory');
fs.mkdirSync(profile);app.setPath('userData',profile);
for(const [k,v] of [['disable-background-networking',''],['disable-component-update',''],['disable-sync',''],['no-first-run',''],['host-resolver-rules','MAP * ~NOTFOUND'],['disable-features','OptimizationHints,MediaRouter']])app.commandLine.appendSwitch(k,v);
const sleep=ms=>new Promise(r=>setTimeout(r,ms));let win,violation=false,blocked=0;
function assertHidden(){if(!win||win.isDestroyed()||win.isVisible()||win.isFocused()||violation)throw Error('Fixture became visible/focused');}
const matrix=[];
function add(phase,avatar,t,dpi=96,size=75,theme='lilac'){matrix.push({id:[phase,avatar,t,dpi,size,theme].join('-'),phase,avatar,t,dpi,size,theme});}
add('hover','bunny',110);add('hover','bunny',520);add('hover','clippy',520);add('hover','hal',630,144);
add('attention','cat',110);add('attention','cat',470,144);
add('work','robot',110);add('work','robot',740);add('work','clippy',1050);add('work','hal',840,144);
add('work','ghost',320,96,100,'rose');add('work','bunny',640,144,75,'mint');
add('call','cat',110);add('call','cat',900);add('call','clippy',900,144);
add('hop','clippy',0);add('hop','clippy',48);add('hop','clippy',121);add('hop','clippy',187,144);
add('hop','bunny',121,96,150);
const reset={busy:false,activityMode:'idle',calling:false,pose:0,unread:0,newReplyPending:false,seeing:false,hop:null};
const exec=js=>win.webContents.executeJavaScript(js);
async function freeze(t){
 return exec(`(()=>{const a=document.getAnimations();for(const x of a){x.pause();x.currentTime=${t};}return a.map(x=>({name:x.animationName||x.transitionProperty||'WAAPI',target:x.effect.target?.id||x.effect.target?.getAttribute('class'),t:x.currentTime,delay:x.effect.getTiming().delay,duration:x.effect.getTiming().duration,iterations:String(x.effect.getTiming().iterations),progress:x.effect.getComputedTiming().progress,transform:getComputedStyle(x.effect.target).transform,opacity:getComputedStyle(x.effect.target).opacity,keyframes:x.effect.getKeyframes()}));})()`);
}
async function capture(id,dpi){
 assertHidden();
 // DevTools screenshot is only this isolated local WebContents surface, not the desktop.
 const result=await win.webContents.debugger.sendCommand('Page.captureScreenshot',{format:'png',fromSurface:true,captureBeyondViewport:false});
 const b=Buffer.from(result.data,'base64');if(b.length<32)throw Error('Empty fixture '+id);
 assertHidden();fs.writeFileSync(path.join(output,id+'.png'),b);return {width:b.readUInt32BE(16),height:b.readUInt32BE(20),dpi};
}
app.whenReady().then(async()=>{
 const ses=session.defaultSession;
 ses.setPermissionRequestHandler((_w,_p,cb)=>cb(false));ses.setPermissionCheckHandler(()=>false);
 const prefix=pathToFileURL(local+path.sep).href;
 ses.webRequest.onBeforeRequest({urls:['<all_urls>']},(req,cb)=>{const allow=req.url.startsWith(prefix);if(!allow)blocked++;cb({cancel:!allow});});
 win=new BrowserWindow({width:108,height:145,useContentSize:true,show:false,focusable:false,frame:false,resizable:false,transparent:true,skipTaskbar:true,
  webPreferences:{preload:path.join(__dirname,'preload.cjs'),offscreen:true,backgroundThrottling:false,contextIsolation:true,nodeIntegration:false,sandbox:true,webSecurity:true,devTools:false}});
 win.on('show',()=>violation=true);win.on('focus',()=>violation=true);
 win.webContents.setWindowOpenHandler(()=>({action:'deny'}));win.webContents.on('will-navigate',e=>e.preventDefault());
 await win.loadFile(path.join(local,'avatar.html'));await sleep(500);assertHidden();
 const dbg=win.webContents.debugger;dbg.attach('1.3');await dbg.sendCommand('DOM.enable');await dbg.sendCommand('CSS.enable');
 await dbg.sendCommand('Emulation.setDefaultBackgroundColorOverride',{color:{r:0,g:0,b:0,a:0}});
 const domRoot=(await dbg.sendCommand('DOM.getDocument',{depth:0})).root.nodeId;
 const ids=[];for(const selector of ['#mascot','.mascot-wrap'])ids.push((await dbg.sendCommand('DOM.querySelector',{nodeId:domRoot,selector})).nodeId);
 async function hover(on){for(const nodeId of ids)await dbg.sendCommand('CSS.forcePseudoState',{nodeId,forcedPseudoClasses:on?['hover']:[]});}
 for(const [idx,f] of matrix.entries()){
   const w=Math.round(144*f.size/100),h=Math.round(193*f.size/100),dpr=f.dpi/96;
   await hover(false);
   win.webContents.send('atlas-state',{state:reset,preferences:{animations:false}});
   await sleep(55);
   win.setContentSize(w,h);
   await dbg.sendCommand('Emulation.setDeviceMetricsOverride',{width:w,height:h,deviceScaleFactor:dpr,mobile:false});
   let state={...reset};
   if(f.phase==='attention')state={...state,unread:2,newReplyPending:true,pose:2};
   if(f.phase==='work')state={...state,busy:true,activityMode:'working',pose:3};
   if(f.phase==='call')state={...state,calling:true};
   if(f.phase==='hop')state={...state,hop:{kind:'joy',x:0,y:0,epoch:idx+1}};
   win.webContents.send('atlas-state',{state,preferences:{avatarStyle:f.avatar,size:f.size,hideToolsOnIdle:true,theme:f.theme,uiStyle:'pixel',animations:true,greeting:true}});
   await sleep(25);
   if(f.phase==='hover')await hover(true);
   await sleep(30);
   const meta=await exec('document.fonts.ready.then(()=>({panel:document.body.dataset.panel,avatar:document.body.dataset.avatar,theme:document.body.dataset.theme,phase:document.body.dataset.activity,calling:document.body.dataset.calling,unread:document.body.dataset.unread,width:innerWidth,height:innerHeight,dpr:devicePixelRatio,focus:document.hasFocus(),hover:document.querySelector("#mascot").matches(":hover"),work:getComputedStyle(document.querySelector(".laptop-prop")).display!=="none",phone:getComputedStyle(document.querySelector(".call-prop")).display!=="none"}))');
   if(meta.panel!=='none'||meta.avatar!==f.avatar||meta.theme!==f.theme||meta.width!==w||meta.height!==h||meta.dpr!==dpr||meta.focus||meta.hover!==(f.phase==='hover')||meta.work!==(f.phase==='work')||meta.phone!==(f.phase==='call'))throw Error('Unexpected DOM '+JSON.stringify(meta));
   f.timeline=await freeze(f.t);f.dom=meta;
   if(f.phase==='hover'&&!f.timeline.some(x=>x.name==='petPixel')||f.phase==='work'&&!f.timeline.some(x=>['typingPaw','typingLine','typingCursor'].includes(x.name))||f.phase==='call'&&!f.timeline.some(x=>x.name==='phonePulse')||f.phase==='hop'&&!f.timeline.some(x=>x.name==='WAAPI'))throw Error('Expected source animation absent '+f.id+' '+JSON.stringify(f.timeline));
   await sleep(80);
   const full=await capture(f.id+'-full',f.dpi);f.physical=full;
   const hudkey=await win.webContents.insertCSS('#mascot > svg{visibility:hidden!important;}');
   await sleep(80);const hud=await capture(f.id+'-hud',f.dpi);await win.webContents.removeInsertedCSS(hudkey);
   const scenekey=await win.webContents.insertCSS('.mascot-wrap > :not(.mascot),#mascot > :not(svg),.close-app{visibility:hidden!important;}');
   await sleep(80);const scene=await capture(f.id+'-scene',f.dpi);await win.webContents.removeInsertedCSS(scenekey);
   if(JSON.stringify(hud)!==JSON.stringify(full)||JSON.stringify(scene)!==JSON.stringify(full))throw Error('Layer dimension mismatch');
   if(full.width!==Math.round(w*dpr)||full.height!==Math.round(h*dpr))throw Error('Physical DPI dimensions differ '+f.id+' '+JSON.stringify(full));
   console.log('DYNAMIC',f.id,JSON.stringify(full),f.timeline.map(x=>x.name).join(','));
 }
 await hover(false);
 fs.writeFileSync(path.join(output,'matrix.json'),JSON.stringify(matrix,null,2));
 console.log('PASS',matrix.length,'source-derived dynamic fixtures; blocked external requests',blocked,'Electron',process.versions.electron);app.quit();
}).catch(e=>{console.error('STOP',e.message);app.exit(1);});
