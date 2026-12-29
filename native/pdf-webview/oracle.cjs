// Offline original Electron print settings are test oracle ONLY.
const {app,BrowserWindow,session}=require('electron'),fs=require('node:fs'),path=require('node:path'),{pathToFileURL}=require('node:url');
const root=__dirname,profile=path.join(root,'oracle-profile-'+process.pid);if(!path.basename(root).startsWith('dotty-pdf-fixture-')||fs.existsSync(profile))throw Error('fixture path');
fs.mkdirSync(profile);app.setPath('userData',profile);
for(const [k,v] of [['disable-background-networking',''],['disable-component-update',''],['disable-sync',''],['no-first-run',''],['host-resolver-rules','MAP * ~NOTFOUND']])app.commandLine.appendSwitch(k,v);
app.whenReady().then(async()=>{
 let violation=false;const w=new BrowserWindow({show:false,focusable:false,webPreferences:{contextIsolation:true,nodeIntegration:false,sandbox:true,webSecurity:true,devTools:false,partition:'dotty-print'}});
 w.on('show',()=>violation=true);w.on('focus',()=>violation=true);w.webContents.setWindowOpenHandler(()=>({action:'deny'}));
 const expected=pathToFileURL(path.join(root,'print.html')).href;let nav=true;w.webContents.on('will-navigate',(e,url)=>{if(!nav||url!==expected)e.preventDefault();nav=false;});
 const ses=w.webContents.session;ses.setPermissionRequestHandler((_w,_p,cb)=>cb(false));ses.setPermissionCheckHandler(()=>false);ses.webRequest.onBeforeRequest({urls:['<all_urls>']},(req,cb)=>cb({cancel:req.url!==expected}));
 await w.loadURL(expected);if(w.webContents.getURL()!==expected)throw Error('wrong local print source');
 for(let n=0;n<3;n++){
  const text=fs.readFileSync(path.join(root,'text-'+n+'.txt'),'utf8');await w.webContents.executeJavaScript("document.querySelector('main').textContent="+JSON.stringify(text)+";void 0");
  const out=await w.webContents.printToPDF({pageSize:'A4',printBackground:false});if(violation||w.isVisible()||w.isFocused())throw Error('visible/focused');
  fs.writeFileSync(path.join(root,'oracle-'+n+'.pdf'),out,{flag:'wx'});
 }
 w.destroy();console.log('PASS original hidden PDF oracle');app.quit();
}).catch(e=>{console.error(e.message);app.exit(1);});
