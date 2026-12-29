'use strict';
const {app,BrowserWindow,session}=require('electron');
const fs=require('node:fs'),path=require('node:path');
const {pathToFileURL}=require('node:url');
const root=path.dirname(__dirname),local=path.join(root,'app'),output=path.join(root,'captures');
const profile=path.join(root,'hit-profile-'+process.pid);
if(path.basename(root)!=='agent-native-hit'||fs.existsSync(profile))throw Error('Unsafe fixture directory');
fs.mkdirSync(profile);app.setPath('userData',profile);
for(const [k,v] of [['disable-background-networking',''],['disable-component-update',''],['disable-sync',''],['no-first-run',''],['host-resolver-rules','MAP * ~NOTFOUND'],['disable-features','OptimizationHints,MediaRouter']])app.commandLine.appendSwitch(k,v);
const sleep=ms=>new Promise(r=>setTimeout(r,ms));let win,violation=false,blocked=0;
function assertHidden(){if(!win||win.isDestroyed()||win.isVisible()||win.isFocused()||violation)throw Error('Fixture became visible/focused');}
const matrix=[];
function add(avatar,size=75,dpi=96,mode='hidden',flags={}){matrix.push({id:[avatar,size,dpi,mode].join('-'),avatar,size,dpi,mode,flags});}
for(const a of ['bunny','blob','robot','cat','ghost','clippy','hal'])add(a);
add('bunny',75,96,'tools');add('bunny',75,96,'hover');add('cat',75,96,'limited',{showVoice:false,showCoding:false,enableVision:false});add('clippy',75,96,'unread');add('clippy',50,96,'tools');add('clippy',150,96,'tools');add('hal',75,144,'tools');add('hal',75,144,'hidden');add('hal',75,144,'unread');
const reset={busy:false,activityMode:'idle',calling:false,pose:0,unread:0,newReplyPending:false,seeing:false,hop:null,reply:''};
const exec=js=>win.webContents.executeJavaScript(js);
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
 for(const f of matrix){
   await hover(false);
   const w=Math.round(144*f.size/100),h=Math.round(193*f.size/100),dpr=f.dpi/96,pw=Math.round(w*dpr),ph=Math.round(h*dpr);
   win.setContentSize(w,h);
   await dbg.sendCommand('Emulation.setDeviceMetricsOverride',{width:w,height:h,deviceScaleFactor:dpr,mobile:false});
   const state=f.mode==='unread'?{...reset,unread:2,newReplyPending:true,reply:'Synthetic reply'}:reset;
   win.webContents.send('atlas-state',{state,preferences:{avatarStyle:f.avatar,size:f.size,hideToolsOnIdle:!['tools','limited'].includes(f.mode),theme:'lilac',uiStyle:'pixel',animations:false,greeting:true,showWrite:true,showVoice:true,showCoding:true,enableVision:true,showBrain:true,...f.flags}});
   await sleep(120);
   if(f.mode==='hover')await hover(true);
   await sleep(80);
   const dom=await exec('document.fonts.ready.then(()=>({panel:document.body.dataset.panel,avatar:document.body.dataset.avatar,hoverTools:document.body.dataset.hoverTools,width:innerWidth,height:innerHeight,dpr:devicePixelRatio,focus:document.hasFocus(),hover:document.querySelector("#mascot").matches(":hover"),unread:document.body.dataset.unread}))');
   if(dom.panel!=='none'||dom.avatar!==f.avatar||dom.width!==w||dom.height!==h||dom.dpr!==dpr||dom.focus||dom.hover!==(f.mode==='hover')||dom.unread!==(f.mode==='unread'?'true':'false'))throw Error('Unexpected DOM '+JSON.stringify(dom));
   assertHidden();
   const shot=await dbg.sendCommand('Page.captureScreenshot',{format:'png',fromSurface:true,captureBeyondViewport:false});
   const png=Buffer.from(shot.data,'base64');if(png.readUInt32BE(16)!==pw||png.readUInt32BE(20)!==ph)throw Error('Physical dimensions');
   fs.writeFileSync(path.join(output,f.id+'.png'),png);
   const hit=await exec(`(()=>{
     const ids={'write-btn':2,'voice-btn':3,'vision-btn':4,'brain-btn':5,'code-btn':6,'settings-btn':7,'close-app':8,'drag-handle':9,'avatar-resize-grip':10,'badge':11,'greeting':11};
     const targets=Object.keys(ids).map(id=>'#'+id).join(',');
     const map=[],domRect={},counts=Array(12).fill(0);
     for(const id of Object.keys(ids)){const n=document.getElementById(id),r=n.getBoundingClientRect(),s=getComputedStyle(n);domRect[id]={x:r.x,y:r.y,w:r.width,h:r.height,display:s.display,opacity:s.opacity,pointerEvents:s.pointerEvents,hidden:n.hidden};}
     const cache=new Map();
     for(let y=0;y<${ph};y++)for(let x=0;x<${pw};x++){
       const e=document.elementFromPoint((x+.5)/${dpr},(y+.5)/${dpr});
       let v=0;
       if(e){
         if(cache.has(e))v=cache.get(e);
         else {
           const node=e.closest(targets);
           if(node&&!node.hidden&&!(node.id==='greeting'&&node.dataset.clickable!=='true')&&!(node.id==='badge'&&document.body.dataset.unread!=='true'))v=ids[node.id]||0;
           else if(e.closest('[id^="art-pixel-"]')&&e.closest('#mascot'))v=1;
           cache.set(e,v);
         }
       }
       map.push(v);counts[v]++;
     }
     return {map,counts,domRect};
   })()`);
   if(hit.map.length!==pw*ph||!hit.counts[1])throw Error('Missing core source regions '+f.id+' '+JSON.stringify(hit.counts));
   fs.writeFileSync(path.join(output,f.id+'.dom-mask'),Buffer.from(hit.map));
   f.dom=dom;f.physical={width:pw,height:ph};f.counts=hit.counts;f.domRect=hit.domRect;
   console.log('HIT',f.id,JSON.stringify(hit.counts));
   assertHidden();
 }
 await hover(false);
 fs.writeFileSync(path.join(output,'matrix.json'),JSON.stringify(matrix,null,2));
 console.log('PASS',matrix.length,'source-derived semantic DOM maps; blocked external requests',blocked,'Electron',process.versions.electron);app.quit();
}).catch(e=>{console.error('STOP',e.message);app.exit(1);});
