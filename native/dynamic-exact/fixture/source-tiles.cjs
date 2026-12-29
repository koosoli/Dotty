'use strict';
const {app,BrowserWindow,session,nativeImage}=require('electron');
const fs=require('node:fs'),path=require('node:path');
const {pathToFileURL}=require('node:url');
const root=path.dirname(__dirname),local=path.join(root,'app'),output=path.join(root,process.argv.includes('--second')?'captures-d':'captures-c');
const profile=path.join(root,'dynamic-profile-'+process.pid);
if(path.basename(root)!=='agent-native-dynamic-exact'||fs.existsSync(profile))throw Error('Unsafe fixture directory');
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
add('hover','cat',520,96,75,'mint');matrix.at(-1).controlFlags={showVoice:false,showCoding:false};
add('work','robot',740,96,75,'lilac');matrix.at(-1).id+='-tools';matrix.at(-1).tools=true;
add('idle','clippy',0,96,75,'lilac');matrix.at(-1).id+='-tools';matrix.at(-1).tools=true;
add('idle','hal',0,144,75,'lilac');
const reset={busy:false,activityMode:'idle',calling:false,pose:0,unread:0,newReplyPending:false,seeing:false,hop:null};
const exec=js=>win.webContents.executeJavaScript(js);
async function freeze(t){
 return exec(`(()=>{const a=document.getAnimations();for(const x of a){x.pause();x.currentTime=${t};}return a.map(x=>({name:x.animationName||x.transitionProperty||'WAAPI',target:x.effect.target?.id||x.effect.target?.getAttribute('class'),t:x.currentTime,delay:x.effect.getTiming().delay,duration:x.effect.getTiming().duration,iterations:String(x.effect.getTiming().iterations),progress:x.effect.getComputedTiming().progress,transform:getComputedStyle(x.effect.target).transform,opacity:getComputedStyle(x.effect.target).opacity,keyframes:x.effect.getKeyframes()}));})()`);
}
async function capture(id,dpi,clip=null){
 assertHidden();
 // DevTools screenshot is only this isolated local WebContents surface, not the desktop.
 const result=await win.webContents.debugger.sendCommand('Page.captureScreenshot',{format:'png',fromSurface:true,captureBeyondViewport:false,...(clip?{clip}: {})});
 const b=Buffer.from(result.data,'base64');if(b.length<32)throw Error('Empty fixture '+id);
 assertHidden();fs.writeFileSync(path.join(output,id+'.png'),b);return {width:b.readUInt32BE(16),height:b.readUInt32BE(20),dpi};
}
function planTiles(hudPath,scenePath,w,h,dpr){
 const im=nativeImage.createFromPath(hudPath),pw=Math.round(w*dpr),ph=Math.round(h*dpr),p=im.toBitmap();
 if(p.length!==pw*ph*4)throw Error('HUD bitmap dimensions');
 const scene=nativeImage.createFromPath(scenePath).toBitmap();if(scene.length!==p.length)throw Error('scene bitmap size'); const grid=8,cols=Math.ceil(w/grid),rows=Math.ceil(h/grid),mark=Array.from({length:rows},()=>Array(cols).fill(false));
 // A spatial policy based solely on source-generated HUD occupancy; no full/reference image read.
 // Mark HUD coverage with one CSS-pixel safety halo for filtering/AA.
 for(let y=0;y<ph;y++)for(let x=0;x<pw;x++){
   const at=(y*pw+x)*4+3;if(!p[at]&&(scene[at]===0||scene[at]===255))continue;
   for(const dx of [-1,0,1])for(const dy of [-1,0,1]){
     const cx=Math.floor((x/dpr+dx)/grid),cy=Math.floor((y/dpr+dy)/grid);
     if(cx>=0&&cy>=0&&cx<cols&&cy<rows)mark[cy][cx]=true;
   }
 }
 // Merge adjacent cells horizontally, then identical intervals vertically.
 const out=[];let active=new Map();
 for(let y=0;y<rows;y++){
   let next=new Map();
   for(let x=0;x<cols;){if(!mark[y][x]){x++;continue;}const start=x;while(x<cols&&mark[y][x])x++;
     const key=start+':'+x;let rect=active.get(key);
     if(rect){rect.height=Math.min(h,(y+1)*grid)-rect.y;active.delete(key);}
     else rect={x:start*grid,y:y*grid,width:Math.min(w,x*grid)-start*grid,height:Math.min(h,(y+1)*grid)-y*grid,scale:1};
     next.set(key,rect);
   }
   for(const rect of active.values())out.push(rect);active=next;
 }
 for(const rect of active.values())out.push(rect);
 return out;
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
   win.setContentSize(w,h);
   await dbg.sendCommand('Emulation.setDeviceMetricsOverride',{width:w,height:h,deviceScaleFactor:dpr,mobile:false});
   const prefs={avatarStyle:f.avatar,size:f.size,hideToolsOnIdle:!f.tools,theme:f.theme,uiStyle:'pixel',greeting:true,showVoice:true,showCoding:true,...f.controlFlags};
   // Install the exact idle baseline with transitions disabled before initiating activity.
   win.webContents.send('atlas-state',{state:reset,preferences:{...prefs,animations:false}});
   await sleep(100);
   await exec('document.fonts.ready.then(()=>document.body.offsetHeight)');
   win.webContents.send('atlas-state',{state:reset,preferences:{...prefs,animations:true}});
   await sleep(180);
   let state={...reset};
   if(f.phase==='attention')state={...state,unread:2,newReplyPending:true,pose:2};
   if(f.phase==='work')state={...state,busy:true,activityMode:'working',pose:3};
   if(f.phase==='call')state={...state,calling:true};
   if(f.phase==='hop')state={...state,hop:{kind:'joy',x:0,y:0,epoch:idx+1}};
   win.webContents.send('atlas-state',{state,preferences:{...prefs,animations:true}});
   await sleep(45);
   if(f.phase==='hover')await hover(true);
   await sleep(45);
   const meta=await exec('document.fonts.ready.then(()=>({panel:document.body.dataset.panel,avatar:document.body.dataset.avatar,theme:document.body.dataset.theme,phase:document.body.dataset.activity,calling:document.body.dataset.calling,unread:document.body.dataset.unread,width:innerWidth,height:innerHeight,dpr:devicePixelRatio,focus:document.hasFocus(),hover:document.querySelector("#mascot").matches(":hover"),work:getComputedStyle(document.querySelector(".laptop-prop")).display!=="none",phone:getComputedStyle(document.querySelector(".call-prop")).display!=="none"}))');
   if(meta.panel!=='none'||meta.avatar!==f.avatar||meta.theme!==f.theme||meta.width!==w||meta.height!==h||meta.dpr!==dpr||meta.focus||meta.hover!==(f.phase==='hover')||meta.work!==(f.phase==='work')||meta.phone!==(f.phase==='call'))throw Error('Unexpected DOM '+JSON.stringify(meta));
   f.timeline=await freeze(f.t);f.dom=meta;
   if(f.phase==='hover'&&!f.timeline.some(x=>x.name==='petPixel')||f.phase==='work'&&!f.timeline.some(x=>['typingPaw','typingLine','typingCursor'].includes(x.name))||f.phase==='call'&&!f.timeline.some(x=>x.name==='phonePulse')||f.phase==='hop'&&!f.timeline.some(x=>x.name==='WAAPI'))throw Error('Expected source animation absent '+f.id+' '+JSON.stringify(f.timeline));
   await sleep(80);
   const hudkey=await win.webContents.insertCSS('#mascot > svg{visibility:hidden!important;}');
   await freeze(f.t);await sleep(80);const hud=await capture(f.id+'-hud',f.dpi);await win.webContents.removeInsertedCSS(hudkey);
   const scenekey=await win.webContents.insertCSS('.mascot-wrap > :not(.mascot),#mascot > :not(svg),.close-app{visibility:hidden!important;}');
   await freeze(f.t);await sleep(80);const scene=await capture(f.id+'-scene',f.dpi);await win.webContents.removeInsertedCSS(scenekey);
   // Independent source compositor clips generated BEFORE full oracle.
   f.tiles=[];
   // A separate source surface for source-compositor seam layer generation.
   // Oracle does not yet exist; selection depends only on source layer alpha.
   await freeze(f.t);await sleep(80);
   const sourceResult=await dbg.sendCommand('Page.captureScreenshot',{format:'png',fromSurface:true,captureBeyondViewport:false});
   const sourceSurface=nativeImage.createFromBuffer(Buffer.from(sourceResult.data,'base64'));
   if(sourceSurface.getSize().width!==Math.round(w*dpr)||sourceSurface.getSize().height!==Math.round(h*dpr))throw Error('Unexpected source surface size');
   for(const [j,rect] of planTiles(path.join(output,f.id+'-hud.png'),path.join(output,f.id+'-scene.png'),w,h,dpr).entries()){
     const x=Math.round(rect.x*dpr),y=Math.round(rect.y*dpr);
     const phys={x,y,width:Math.round((rect.x+rect.width)*dpr)-x,height:Math.round((rect.y+rect.height)*dpr)-y};
     if(phys.x+phys.width>Math.round(w*dpr)||phys.y+phys.height>Math.round(h*dpr))throw Error('Tile exceeds physical fixture');
     const crop=sourceSurface.crop(phys);if(crop.getSize().width!==phys.width||crop.getSize().height!==phys.height)throw Error('Crop size');
     fs.writeFileSync(path.join(output,f.id+'-tile-'+j+'.png'),crop.toPNG());
     f.tiles.push({clip:rect,physical:phys,index:j});
   }
   await freeze(f.t);await sleep(80);
   const full=await capture(f.id+'-full',f.dpi);f.physical=full;
   if(JSON.stringify(hud)!==JSON.stringify(full)||JSON.stringify(scene)!==JSON.stringify(full))throw Error('Layer dimension mismatch');
   if(full.width!==Math.round(w*dpr)||full.height!==Math.round(h*dpr))throw Error('Physical DPI dimensions differ '+f.id+' '+JSON.stringify(full));
   console.log('DYNAMIC',f.id,JSON.stringify(full),f.timeline.map(x=>x.name).join(','));
 }
 await hover(false);
 fs.writeFileSync(path.join(output,'matrix.json'),JSON.stringify(matrix,null,2));
 console.log('PASS',matrix.length,'source-derived dynamic fixtures; blocked external requests',blocked,'Electron',process.versions.electron);app.quit();
}).catch(e=>{console.error('STOP',e.message);app.exit(1);});
