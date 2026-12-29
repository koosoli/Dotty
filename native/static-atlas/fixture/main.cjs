'use strict';
const {app,BrowserWindow,session}=require('electron');
const fs=require('node:fs'),path=require('node:path');
const {pathToFileURL}=require('node:url');
const root=path.dirname(__dirname),local=path.join(root,'app'),output=path.join(root,'captures');
const profile=path.join(root,'atlas-profile-'+process.pid);
if(!['agent-native-atlas'].includes(path.basename(root))||fs.existsSync(profile))throw Error('Unsafe fixture directory');
fs.mkdirSync(profile);app.setPath('userData',profile);
for(const [k,v] of [['disable-background-networking',''],['disable-component-update',''],['disable-sync',''],['no-first-run',''],['host-resolver-rules','MAP * ~NOTFOUND'],['disable-features','OptimizationHints,MediaRouter']])app.commandLine.appendSwitch(k,v);
const sleep=ms=>new Promise(r=>setTimeout(r,ms));let win,violation=false,blocked=0;
function assertHidden(){if(!win||win.isDestroyed()||win.isVisible()||win.isFocused()||violation)throw Error('Fixture became visible/focused');}
const avatars=['bunny','blob','robot','cat','ghost','clippy','hal'], themes=['lilac','ocean','mint','rose','amber','slate','ink'];
const matrix=[];
function add(a,t,s,hide=true){matrix.push({id:avatars[a]+'-'+themes[t]+'-'+s+(hide?'-hidden':'-tools'),avatar:a,theme:t,size:s,hide});}
for(let a=0;a<7;a++){add(a,0,75);add(a,0,75,false);}
for(let t=1;t<6;t++)add(0,t,75);
add(6,6,75);add(6,6,75,false);add(5,0,50);add(5,0,150);add(5,0,50,false);add(5,0,150,false);add(3,2,100);add(4,3,142);
async function capture(id){
 assertHidden();
 let img;for(let i=0;i<3;i++){try{img=await win.webContents.capturePage(undefined,{stayHidden:true});if(!img.isEmpty())break;}catch(e){if(i===2)throw e;}await sleep(250);}
 if(!img||img.isEmpty())throw Error('Empty fixture '+id);
 assertHidden();fs.writeFileSync(path.join(output,id+'.png'),img.toPNG());return img.getSize();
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
 for(const f of matrix){
   const w=Math.round(144*f.size/100),h=Math.round(193*f.size/100);
   win.setContentSize(w,h);
   win.webContents.send('atlas-state',{avatarStyle:avatars[f.avatar],size:f.size,hideToolsOnIdle:f.hide,theme:f.theme===6?'lilac':themes[f.theme],uiStyle:f.theme===6?'ink':'pixel'});
   await sleep(170);
   const dom=await win.webContents.executeJavaScript('document.fonts.ready.then(()=>({panel:document.body.dataset.panel,avatar:document.body.dataset.avatar,theme:document.body.dataset.theme,skin:document.body.dataset.skin,hoverTools:document.body.dataset.hoverTools,width:innerWidth,height:innerHeight,focus:document.hasFocus(),hover:document.querySelector(".mascot-wrap").matches(":hover")}))');
   if(dom.panel!=='none'||dom.avatar!==avatars[f.avatar]||dom.theme!==(f.theme===6?'lilac':themes[f.theme])||dom.skin!==(f.theme===6?'ink':'pixel')||dom.hoverTools!==(f.hide?'on':'off')||dom.width!==w||dom.height!==h||dom.focus||dom.hover)throw Error('Unexpected DOM '+JSON.stringify(dom));
   const full=await capture(f.id+'-full');if(full.width!==w||full.height!==h)throw Error('Full dimensions differ');
   const key=await win.webContents.insertCSS('[id^="art-pixel-"]{visibility:hidden!important;}');
   await sleep(130);
   const hidden=await win.webContents.executeJavaScript('Array.from(document.querySelectorAll("[id^=art-pixel-]")).filter(n=>n.id==="art-pixel-"+document.body.dataset.avatar).every(n=>getComputedStyle(n).visibility==="hidden")');
   if(!hidden)throw Error('Art still visible');
   const base=await capture(f.id+'-base');if(base.width!==w||base.height!==h)throw Error('Base dimensions differ');
   await win.webContents.removeInsertedCSS(key);await sleep(50);
   console.log('SOURCE_LAYER',f.id,JSON.stringify(full));
 }
 fs.writeFileSync(path.join(output,'matrix.json'),JSON.stringify(matrix,null,2));
 console.log('PASS',matrix.length,'source-derived static paired captures; blocked external requests',blocked,'Electron',process.versions.electron);app.quit();
}).catch(e=>{console.error('STOP',e.message);app.exit(1);});
