'use strict';
const {app,BrowserWindow,Tray,Menu,nativeImage,screen,ipcMain,shell,session,dialog,clipboard,desktopCapturer,globalShortcut,nativeTheme}=require('electron');
const fs=require('node:fs'),path=require('node:path'),crypto=require('node:crypto');
const {loadCore}=require('./core.cjs'), policy=require('./policy.cjs'), {clean,defaults}=require('./preferences.cjs'), {callScript,actionScript,readAloudScript,readAloudMenuScript}=require('./dom.cjs'),{presets,englishPresets,instruction}=require('./presets.cjs');
const {languageScript,personalDotId,isPersonalDotUrl,sendMessageScript,dotStatusScriptFor,replyObserverScript,removeReplyObserverScript}=require('./dot-bridge.cjs');
const core=loadCore(),shortcuts=require('./shortcuts.cjs'),geometry=require('./geometry.cjs'),timeouts=require('./panel-timeout.cjs'),{bubbleSize,fittedHeight}=require('./bubble-size.cjs'),{historyScript}=require('./history-bridge.cjs'),{recognize}=require('./dictation.cjs');
const APP_VERSION=require('./package.json').version;
const PANEL_SIZES={none:[144,193],chat:[385,350],reply:[410,545],peek:[310,325],brain:[420,550],coding:[430,510],history:[420,610],settings:[440,625]};
app.setName('Dotty');
if(!app.requestSingleInstanceLock()){app.quit();}else{
 let avatar,chat,captureWindow,tray,updateTimer,pollTimer,hideTimer,fadeTimer,captureTimer,isQuitting=false,state=0,unread=0,newReplyPending=false,lastSeen=null,lastReply='',replyText='',replyDemo=false,replyHint=false,activeBubbleId=null,voicePending=false,voiceActive=false,busy=false,polling=false,sending=false,seeing=false,previewReady=false,selectedSource=null,sourceCache=[];
 let attachments=[],attachmentReview=false,reviewOpened=false,observerNonce=null,observerInstalled=false,observerSignalTimer=null;let panel='none',connected=false,ready=false,sleeping=false,requestedReply=false,lastUserId=null,folder=null,codingStatus='',codingLog=[],codingSession=false,needsSetup=false,draftPresent=false,baseline=false,lastActivity=Date.now(),lastPoll=0,layouting=false,saveTimer=null,redirectTried=false;
 let prefs={...defaults},shortcutStatus={},replySequence=0,autoReadPending=null,readAloudStatus='',readInFlight=false,fading=false,dictationUntil=0,fadeEpoch=0,manualBubble=false,measuredBubbleHeight=null,historyRows=[],historyStatus='',historyReading=false,historyEpoch=0;const start=Date.now(),guarded=new WeakSet();
 const { separateProfile, assess } = require('./session.cjs');
 const isolated = separateProfile(path,app.getPath('userData'),path.join(app.getPath('appData'),'Dotty'));
 const configPath=()=>path.join(app.getPath('userData'),'dotty-settings.json');
 const alive=w=>w&&!w.isDestroyed();const visible=w=>alive(w)&&w.isVisible();
 const tr=(en,de)=>prefs.language==='de'?de:en;
 function readPrefs(){try{const old=JSON.parse(fs.readFileSync(configPath(),'utf8').replace(/^\uFEFF/,''));prefs=clean({...old,language:old.language??'de',size:old.size===100&&old.language===undefined?75:old.size,chatTop:old.chatTop??old.top});}catch{prefs=clean({});}}
 function savePrefs(){fs.mkdirSync(path.dirname(configPath()),{recursive:true});fs.writeFileSync(configPath()+'.tmp',JSON.stringify(prefs,null,2));fs.renameSync(configPath()+'.tmp',configPath());}
 function trySave(){try{savePrefs();}catch(e){console.warn('Dotty settings:',e.message);}}
 function debounceSave(){clearTimeout(saveTimer);saveTimer=setTimeout(trySave,350);}
 let languageCard=null,chosenCard=null,latestPending=false,replyImageId=null,chatFocusEpoch=0,hopEpoch=0,hop=null,observedWorking=false,pendingActivityId=null,pendingActivitySince=0;
 function snapshot(full=true){return{ready,draftPresent,loginPage:alive(chat)&&/^https:\/\/(auth\.openai\.com\/|chatgpt\.com\/auth\/)/i.test(chat.webContents.getURL()),exactRoute:sameTarget(),isolated:isolated&&!isPersonalDotUrl(prefs.url),languageCard:connected&&!busy&&!voiceActive&&!sending&&prefs.showText&&!replyHint&&!replyDemo&&languageCard&&languageCard.id===lastSeen?
   {...languageCard,selected:languageCard.selected||(chosenCard?.id===lastSeen?chosenCard.label:null)}:null,replyImageAvailable:!!(full&&prefs.showText&&!replyDemo&&!replyHint&&replyImageId===lastSeen&&activeBubbleId===lastSeen&&lastSeen),history:full&&panel==='history'?historyRows:[],historyStatus:full&&panel==='history'?historyStatus:'',appVersion:APP_VERSION,systemDark:nativeTheme.shouldUseDarkColors,chatFocusEpoch,hop,activityMode:voiceActive?'idle':projectJob||busy||observedWorking||requestedReply?'working':sending?'thinking':'idle',calling:voiceActive,shortcutStatus,replySequence,readAloudStatus,localSpeaking,lastVoice,fading,state,unread,newReplyPending,seeing,panel,connected,busy:busy||sending||requestedReply,sleeping,pose:core.dotty_pose(state,Math.max(0,Date.now()-start)>>>0,unread),preferences:Object.fromEntries(Object.entries(prefs).filter(([k])=>k!=='brainText'&&k!=='url'&&k!=='outputRoot')),reply:full&&prefs.showText?replyText:(replyText?tr('New response from your Dot.','Neue Antwort von deinem Dot.'):''),replyDemo,replyHint,attachments:attachments.map(({id,name,size})=>({id,name,size})),folder,codingStatus,codingLog:full?codingLog.slice(-12):[],canStartup:process.platform==='win32',startup:process.platform==='win32'&&app.getLoginItemSettings().openAtLogin};}
 function publish(){if(alive(avatar))avatar.webContents.send('dotty:state',snapshot());}
 function change(event){state=core.dotty_transition(state,event)>>>0;publish();}
 function clearBadge(){newReplyPending=false;unread=core.dotty_unread(unread,0,1)>>>0;publish();}
 function clamp(x,y,w,h){const b=screen.getDisplayNearestPoint({x,y}).workArea;return{x:core.dotty_clamp(x,b.x,b.x+Math.max(0,b.width-w)),y:core.dotty_clamp(y,b.y,b.y+Math.max(0,b.height-h))};}
 function baseSize(){return geometry.footprint(prefs.size);}
 function panelZoom(){return 1;}
 function anchor(){const s=baseSize(),w=screen.getPrimaryDisplay().workArea;return{x:prefs.x??w.x+w.width-s.width-12,y:prefs.y??w.y+w.height-s.height-12};}
 function effectivePanelDimensions(){if(prefs.adaptiveBubbles&&!manualBubble&&['reply','peek'].includes(panel)){const image=!!(replyImageId&&replyImageId===activeBubbleId&&prefs.showText);const [w,h]=bubbleSize(panel,replyText,image);return[w,image?h:measuredBubbleHeight??h];}return prefs.panelSizes?.[panel]||PANEL_SIZES[panel];}
 function avatarBounds(){const base=baseSize(),a=anchor(),work=screen.getDisplayNearestPoint(a).workArea;const {width,height}=geometry.windowDimensions(panel,prefs.size,effectivePanelDimensions(),work);return{width,height,...clamp(a.x+base.width-width,a.y+base.height-height,width,height)};}
 let layoutEpoch=0;
 function layout(animate=false,openingBubble=false){if(!alive(avatar))return;const before=avatar.getBounds(),next=avatarBounds(),epoch=++layoutEpoch;layouting=true;avatar.setBounds(next);avatar.webContents.setZoomFactor(panelZoom());setTimeout(()=>{if(epoch===layoutEpoch)layouting=false;},100);
   if(animate&&prefs.animations!==false&&visible(avatar)&&panel!=='none'){const offset=geometry.hopOffset(before,avatar.getBounds());if(offset||openingBubble){hop={...(offset||{x:0,y:0}),kind:offset?'move':'joy',epoch:++hopEpoch};publish();}}
 }
 function rememberAnchor(){if(!alive(avatar)||layouting)return;const b=avatar.getBounds(),base=baseSize();prefs.x=b.x+b.width-base.width;prefs.y=b.y+b.height-base.height;debounceSave();}
 function drag(delta){if(!delta||!Number.isFinite(delta.x)||!Number.isFinite(delta.y)||!alive(avatar))return;const b=avatar.getBounds(),work=screen.getDisplayNearestPoint(screen.getCursorScreenPoint()).workArea;const dimensions=geometry.windowDimensions(panel,prefs.size,effectivePanelDimensions(),work);const next=geometry.dragBounds(b,dimensions,{x:Math.max(-1000,Math.min(1000,delta.x)),y:Math.max(-1000,Math.min(1000,delta.y))},work);avatar.setBounds(next);layouting=false;rememberAnchor();}
 function resizePanel(delta){if(panel==='none'||!delta||!Number.isFinite(delta.x)||!Number.isFinite(delta.y)||!alive(avatar))return;const limits={chat:[320,350],reply:[350,420],peek:[280,300],brain:[340,420],coding:[350,430],history:[350,400],settings:[360,470]},min=limits[panel];if(!min)return;const [w,h]=effectivePanelDimensions(),z=panelZoom(),display=screen.getDisplayMatching(avatar.getBounds()).workArea;const maxW=Math.max(min[0],Math.min(1100,Math.floor(display.width/z))),maxH=Math.max(min[1],Math.min(1100,geometry.maxPanelHeight(prefs.size,display.height)));if(['reply','peek'].includes(panel))manualBubble=true;prefs.panelSizes={...(prefs.panelSizes||{}),[panel]:[Math.max(min[0],Math.min(maxW,Math.round(w-Math.max(-100,Math.min(100,delta.x))/z))),Math.max(min[1],Math.min(maxH,Math.round(h-Math.max(-100,Math.min(100,delta.y))/z)))]};layout();debounceSave();}
 function resizeAvatar(delta){if(panel!=='none'||!delta||!Number.isFinite(delta.x)||!Number.isFinite(delta.y)||!alive(avatar))return;const b=avatar.getBounds();const dx=-delta.x/144,dy=delta.y/193;const primary=Math.abs(dx)>Math.abs(dy)?dx:dy;const step=Math.sign(primary)*Math.max(1,Math.round(Math.abs(primary)*100));if(!primary)return;const next=Math.max(50,Math.min(150,prefs.size+step));if(next===prefs.size)return;prefs.size=next;const base=baseSize(),a=clamp(b.x+b.width-base.width,b.y,base.width,base.height);prefs.x=a.x;prefs.y=a.y;layout();debounceSave();publish();}
 function beside(width,height){const a=avatar.getBounds(),w=screen.getDisplayMatching(a).workArea;width=Math.min(width,w.width);height=Math.min(height,w.height);return{width,height,...clamp(a.x-width-8>=w.x?a.x-width-8:a.x+a.width+8,a.y+a.height-height,width,height)};}
 function localOptions(extra){return{show:false,backgroundColor:'#00000000',webPreferences:{preload:path.join(__dirname,'preload.cjs'),contextIsolation:true,sandbox:true,nodeIntegration:false,webSecurity:true,devTools:false},...extra};}
 function lockLocal(w){w.webContents.setWindowOpenHandler(()=>({action:'deny'}));w.webContents.on('will-navigate',e=>e.preventDefault());w.setMenuBarVisibility(false);}
 let explicitReply=false, dismissEpoch=0, modalDepth=0;
 async function protectedDialog(show,...args){
   ++modalDepth; ++dismissEpoch;
   try{return await show(...args);} finally{--modalDepth;}
 }
 function onAvatarBlur(){
   const epoch=++dismissEpoch;
   const safe=()=>alive(avatar)&&epoch===dismissEpoch&&timeouts.canDismiss({
     panel,explicit:explicitReply,focused:avatar.isFocused(),dialog:modalDepth||visible(captureWindow)||visible(chat),
     calling:voiceActive||voicePending,review:attachmentReview,attachments:attachments.length,
     sending,dictating:Date.now()<dictationUntil,editing:draftPresent});
   if(!safe())return;
   setTimeout(async()=>{
     if(safe()&&!await localDraftPresent()&&safe())setPanel('none',false);
   },140);
 }
 function createAvatar(){const opts=localOptions({...avatarBounds(),transparent:true,frame:false,resizable:false,alwaysOnTop:prefs.avatarTop,skipTaskbar:true,hasShadow:false});opts.webPreferences.autoplayPolicy='no-user-gesture-required';avatar=new BrowserWindow(opts);lockLocal(avatar);avatar.on('blur',onAvatarBlur);avatar.on('focus',()=>++dismissEpoch);avatar.loadFile(path.join(__dirname,'avatar.html'));avatar.once('ready-to-show',()=>{layout();avatar.showInactive();publish();});avatar.on('moved',rememberAnchor);avatar.on('closed',()=>{avatar=null;if(!isQuitting)app.quit();});}
 function setPanel(name,focus=true){if(!Object.hasOwn(PANEL_SIZES,name)||!alive(avatar))return;const openingBubble=panel!==name&&['reply','peek'].includes(name);clearTimeout(hideTimer);clearTimeout(fadeTimer);fadeEpoch++;fading=false;if(panel!==name){manualBubble=false;measuredBubbleHeight=null;historyEpoch++;historyRows=[];historyStatus='';}++dismissEpoch;explicitReply=name==='reply'&&focus;panel=name;lastActivity=Date.now();if(name==='chat'||name==='reply'||name==='peek'||name==='coding'||name==='history'){if(name!=='peek'&&focus)clearBadge();if(!alive(chat)&&isPersonalDotUrl(prefs.url))createChat();}layout(true,openingBubble);if(focus){avatar.show();avatar.focus();if(name==='chat'){chatFocusEpoch++;avatar.webContents.focus();}}else if(!visible(avatar))avatar.showInactive();publish();armReplyTimeout();if(name==='history')refreshHistory();}
 function external(value=prefs.url){const u=policy.asHttps(value);if(u)shell.openExternal(u.href).catch(()=>{});}
 function guardRemote(c){if(guarded.has(c))return;guarded.add(c);c.on('will-navigate',(e,url)=>{if(!policy.isAllowed(url)){e.preventDefault();if(policy.asHttps(url))external(url);}});c.on('will-redirect',(e,url)=>{if(!policy.isAllowed(url))e.preventDefault();});c.setWindowOpenHandler(({url})=>policy.isAllowed(url)?{action:'allow',overrideBrowserWindowOptions:{webPreferences:{partition:'persist:dotty-chat',nodeIntegration:false,contextIsolation:true,sandbox:true,webSecurity:true,devTools:false}}}:{action:'deny'});}
 function chatBounds(){const sizes={small:[400,600],medium:[490,730],large:[700,900]};return beside(...sizes[prefs.chatSize]);}
 function sameTarget(){return alive(chat)&&isPersonalDotUrl(prefs.url)&&isPersonalDotUrl(chat.webContents.getURL())&&personalDotId(chat.webContents.getURL())===personalDotId(prefs.url);}
 function createChat(){if(alive(chat))return;sleeping=false;observerNonce=crypto.randomBytes(16).toString('hex');observerInstalled=false;connected=false;ready=false;redirectTried=false;needsSetup=false;chat=new BrowserWindow({...chatBounds(),title:'Dotty · ChatGPT',show:false,alwaysOnTop:prefs.chatTop,autoHideMenuBar:true,backgroundColor:'#17171c',webPreferences:{partition:'persist:dotty-chat',nodeIntegration:false,contextIsolation:true,sandbox:true,webSecurity:true,devTools:false,backgroundThrottling:true}});chat.setMenuBarVisibility(false);guardRemote(chat.webContents);
  chat.webContents.on('did-start-loading',()=>{connected=false;ready=false;observerInstalled=false;publish();});
  chat.webContents.on('console-message',(_event,...args)=>{const message=typeof args[0]==='object'?args[0]?.message:args[1];if(message==='[DOTTY_EVENT:'+observerNonce+']'&&sameTarget()){clearTimeout(observerSignalTimer);observerSignalTimer=setTimeout(()=>checkReplies(true),220);}});
  chat.webContents.on('did-stop-loading',()=>{if(!alive(chat))return;const current=chat.webContents.getURL();if(!isPersonalDotUrl(current)&&isPersonalDotUrl(prefs.url)&&policy.isChat(current)&&!redirectTried&&!visible(chat)){redirectTried=true;chat.loadURL(prefs.url).catch(()=>{});return;}checkReplies(true);schedulePoll(700);if(voicePending)tryVoice();});
  chat.webContents.on('did-fail-load',(_e,code,_description,_url,main)=>{if(main&&code!==-3){connected=false;ready=false;change(4);}});
  const remember=(_e,url)=>{if(isPersonalDotUrl(url)){const next=policy.savedDot(url);if(next!==prefs.url){connected=ready=false;observerInstalled=false;if(!visible(chat)){publish();return;}
   languageCard=chosenCard=null;observedWorking=false;pendingActivityId=null;pendingActivitySince=0;micUntil=0;micRevision++;prefs.micApproved=false;stopSpeech();
   autoReadPending=null;readAloudStatus='';newReplyPending=false;unread=0;historyEpoch++;historyRows=[];historyStatus='';prefs.url=next;lastSeen=null;lastUserId=null;lastReply='';baseline=false;activeBubbleId=null;trySave();}redirectTried=false;}else{micUntil=0;micRevision++;connected=false;ready=false;observerInstalled=false;}publish();};chat.webContents.on('did-navigate',remember);chat.webContents.on('did-navigate-in-page',remember);
  chat.on('close',e=>{if(!isQuitting){e.preventDefault();chat.hide();publish();}});chat.on('closed',()=>{chat=null;observerInstalled=false;clearTimeout(pollTimer);clearTimeout(observerSignalTimer);connected=false;ready=false;publish();});chat.loadURL(prefs.url).catch(()=>{connected=false;ready=false;change(4);});
 }
 function showChat(internal=false){lastActivity=Date.now();if(attachmentReview)reviewOpened=true;if(internal!==true&&prefs.alwaysExternal){external();return false;}if(!alive(chat))createChat();chat.setBounds(chatBounds());chat.show();chat.focus();return true;}
 function toggle(){setPanel(panel==='peek'?'reply':panel==='chat'||panel==='reply'?'none':(replyText&&(newReplyPending||unread)?'reply':'chat'));}
 function armReplyTimeout(){const epoch=++fadeEpoch;clearTimeout(hideTimer);clearTimeout(fadeTimer);if(fading){fading=false;publish();}const duration=timeouts.seconds(panel,prefs);if(!duration||!alive(avatar))return;const target=panel;hideTimer=setTimeout(async()=>{if(panel!==target||!alive(avatar))return;let observed={editing:true,hovered:true};try{observed=await avatar.webContents.executeJavaScript("({editing:[...document.querySelectorAll('textarea,input[type=text]')].some(e=>e.getClientRects().length&&e.value.trim()),hovered:!!document.querySelector('.panel:hover')})",false);}catch{}if(panel!==target||epoch!==fadeEpoch)return;if(!timeouts.canFade({...observed,attachments:attachments.length,sending:sending||modalDepth||voiceActive||voicePending||attachmentReview,dictating:Date.now()<dictationUntil})){armReplyTimeout();return;}if(!prefs.animations){setPanel('none',false);return;}fading=true;publish();fadeTimer=setTimeout(()=>{if(fading&&panel===target&&epoch===fadeEpoch){if(modalDepth||voiceActive||voicePending||sending||attachmentReview||attachments.length||Date.now()<dictationUntil)armReplyTimeout();else setPanel('none',false);}},240);},duration*1000);}
 async function localDraftPresent(){if(!alive(avatar))return false;try{return await avatar.webContents.executeJavaScript("[...document.querySelectorAll('textarea')].some(e=>e.getClientRects().length&&e.value.trim())",false);}catch{return true;}}
 function showBubble(text,{demo=false,hint=false,id=null,force=false}={}){if(id!==activeBubbleId){manualBubble=false;measuredBubbleHeight=null;}replyText=String(text).slice(0,12000);replyDemo=demo;replyHint=hint;if(demo||hint)readAloudStatus='';activeBubbleId=id;clearTimeout(hideTimer);const shouldOpen=force||prefs.replyBubbles&&(prefs.autoPopup||requestedReply);if(shouldOpen&&(panel==='none'||force)){setPanel(force?'reply':'peek',false);}else if(shouldOpen&&panel==='chat'&&Date.now()>=dictationUntil&&!modalDepth){localDraftPresent().then(draft=>{if(!draft&&panel==='chat'&&activeBubbleId===id&&Date.now()>=dictationUntil&&!modalDepth){setPanel(force?'reply':'peek',false);if(!force)armReplyTimeout();}}).catch(()=>{});}if(['reply','peek'].includes(panel)&&prefs.adaptiveBubbles&&!manualBubble)layout(true);publish();if(['reply','peek'].includes(panel)&&!force)armReplyTimeout();}
 function dismissBubble(){clearTimeout(hideTimer);activeBubbleId=null;clearBadge();setPanel('none',false);}
 function preview(){showBubble(tr('Hi! I’m Dotty. This is a local preview, not an actual AI reply.','Hallo! Ich bin Dotty. Das ist nur eine lokale Vorschau, keine echte KI-Antwort.'),{demo:true,force:true});}
 function addCodeLog(text){codingLog.push({time:new Date().toLocaleTimeString(prefs.language==='de'?'de-DE':'en-GB',{hour:'2-digit',minute:'2-digit'}),text:String(text).slice(0,1600)});if(codingLog.length>20)codingLog.shift();}
 const projectActions=require('./project-actions.cjs');
 const undo=projectActions.undoStack();
 let projectJob=null;
 ipcMain.on('dotty:cancel-local',e=>{if(own(e,avatar))projectJob?.abort();});
 ipcMain.handle('dotty:local-check',async(e,action)=>{
   if(!own(e,avatar)||panel!=='coding'||!folder||sending||projectJob||
      !['check','patch','undo'].includes(action))return null;
   const project=folder,job=projectJob=new AbortController();publish();
   const valid=()=>!job.signal.aborted&&project===folder&&panel==='coding'&&alive(avatar);
   const confirm=async(message,detail,label)=>{
     if(!valid())return false;
     const answer=await protectedDialog(dialog.showMessageBox,avatar,{
       type:'question',title:'Dotty',message,detail,
       buttons:[label,tr('Cancel','Abbrechen')],cancelId:1,defaultId:1,noLink:true});
     return valid()&&answer.response===0;
   };
   try{
     if(action==='undo'){
       const lastPatch=undo.latest();
       if(lastPatch?.folder!==folder)return {message:tr('Nothing to undo.','Keine Änderung vorhanden.')};
       if(!await confirm(tr('Undo this patch?','Änderung zurücknehmen?'),lastPatch.file+'\n'+lastPatch.diff,tr('Undo','Zurücknehmen')))return null;
       await undo.revert(lastPatch);
       return {message:tr('Reverted.','Zurückgenommen.')};
     }
     const raw=lastReply;
     if(action==='patch'){
       if(!sameTarget()||!connected||busy||!raw)return {message:tr('No complete reply.','Keine vollständige Antwort.')};
       projectActions.patchSpec(raw);
     }
     const pick=await protectedDialog(dialog.showOpenDialog,avatar,{
       title:tr('Choose one local file','Lokale Datei auswählen'),defaultPath:project,
       properties:['openFile'],filters:[{name:'JS / TS / JSON',extensions:['js','cjs','mjs','ts','json']}]
     });
     if(!valid()||pick.canceled||pick.filePaths.length!==1)return null;
     const file=pick.filePaths[0];
     if(action==='patch'){
       const plan=await projectActions.review(project,file,raw);
       if(!await confirm(tr('Apply this change?','Änderung anwenden?'),file+'\n'+plan.diff,tr('Apply','Anwenden')))return null;
       if(raw!==lastReply||!sameTarget()||busy)throw Error('changed');
       await projectActions.apply(plan);undo.record(plan);
       return {message:tr('Applied. Undo available.','Angewendet. Rücknahme möglich.')};
     }
     const result=await projectActions.runCheck(project,file,({exe,args})=>confirm(
       tr('Check syntax locally?','Syntax lokal prüfen?'),
       JSON.stringify(exe)+' '+args.map(arg=>JSON.stringify(arg)).join(' ')+'\n'+project+'\nstdin: '+file,tr('Run','Ausführen')),job.signal);
     if(!result||!valid())return null;
     const summary='Exit '+(result.exitCode??result.termination)+' · '+result.ms+' ms';
     if(result.stderr||result.stdout)await protectedDialog(dialog.showMessageBox,avatar,{
       title:'Dotty',message:summary,detail:'stdout\n'+result.stdout+'\nstderr\n'+result.stderr});
     return {message:summary};
   }catch(err){
     if(job.signal.aborted)return {message:tr('Cancelled.','Abgebrochen.')};
     if(err.message==='changed')return {message:tr('Changed. Review again.','Geändert. Erneut prüfen.')};
     return {message:action==='patch'?tr('Check patch and selected file.','Patch und Datei prüfen.'):tr('Check project file.','Projektdatei prüfen.')};
   }finally{projectJob=null;publish();}
 });
 async function chooseFolder(){const r=await protectedDialog(dialog.showOpenDialog,avatar,{title:tr('Choose project folder','Projektordner auswählen'),properties:['openDirectory']});if(r.canceled||r.filePaths.length!==1)return null;if(folder!==r.filePaths[0])undo.clear();folder=r.filePaths[0];publish();return folder;}
 function attachmentList(){return attachments.map(({id,name,size})=>({id,name,size}));}
 async function chooseAttachments(){if(sending)return attachmentList();const r=await protectedDialog(dialog.showOpenDialog,avatar,{title:tr('Choose files to attach','Dateien anhängen'),properties:['openFile','multiSelections']});if(r.canceled)return attachmentList();const next=[...attachments],existing=new Set(next.map(f=>f.name.toLowerCase()));for(const file of r.filePaths){const stat=fs.statSync(file);if(!stat.isFile())throw Error(tr('Only normal files can be attached.','Nur normale Dateien können angehängt werden.'));const name=path.basename(file);if(next.some(f=>f.path===file))continue;if(existing.has(name.toLowerCase()))throw Error(tr('Duplicate filenames are not supported in mini upload.','Doppelte Dateinamen werden im Mini-Upload nicht unterstützt.'));const image=/\.(png|jpe?g|gif|webp|bmp|tiff?)$/i.test(name),max=(image?20:512)*1024*1024;if(stat.size>max)throw Error(tr('File too large for this attachment type: ','Datei zu groß für diesen Anhangstyp: ')+name);if(next.length>=20)throw Error(tr('Maximum 20 files.','Maximal 20 Dateien.'));next.push({id:crypto.randomBytes(12).toString('hex'),path:file,name,size:stat.size,mtime:stat.mtimeMs});existing.add(name.toLowerCase());}attachments=next;publish();return attachmentList();}
 let previewBusy=false;
 ipcMain.handle('dotty:png-preview',async(e,id)=>{
   if(!own(e,avatar)||!['chat','reply'].includes(panel)||previewBusy||sending)return null;
   const file=attachments.find(item=>item.id===id);
   if(!file||file.size>12000000||!/\.png$/i.test(file.name)||/^[/\\]{2}/.test(file.path))return null;
   previewBusy=true;
   try{
     const stat=await fs.promises.lstat(file.path);
     if(!stat.isFile()||stat.size!==file.size||stat.mtimeMs!==file.mtime||
        await fs.promises.realpath(file.path)!==file.path)return null;
     const handle=await fs.promises.open(file.path,'r');
     try{
       const actual=await handle.stat();
       if(actual.ino!==stat.ino||actual.dev!==stat.dev||actual.size!==stat.size)return null;
       const bytes=Buffer.alloc(stat.size);
       if((await handle.read(bytes,0,bytes.length,0)).bytesRead!==bytes.length||
          !attachments.includes(file)||sending)return null;
       const png=outputs.pngCopy(nativeImage,bytes);
       return png.length<=6000000?'data:image/png;base64,'+png.toString('base64'):null;
     }finally{await handle.close();}
   }catch{return null;}finally{previewBusy=false;}
 });
 function removeAttachment(id){if(!sending&&typeof id==='string')attachments=attachments.filter(f=>f.id!==id);publish();return attachmentList();}
 async function uploadSelected(list){const {prepareAttachmentScript,attachmentStatusScript,clearAttachmentMarkerScript}=require('./attachment-bridge.cjs');const meta=list.map(({name,size})=>({name,size})),marker=crypto.randomBytes(12).toString('hex');let touched=false,debugAttached=false,verified=false;const wc=chat.webContents;try{for(const f of list){const stat=fs.statSync(f.path);if(!stat.isFile()||stat.size!==f.size||stat.mtimeMs!==f.mtime)throw Error(tr('A selected file changed; choose it again.','Eine Datei wurde verändert; bitte erneut auswählen.'));}if(!sameTarget()||wc.isLoading())throw Error(tr('Personal Dot not ready.','Persönlicher Dot nicht bereit.'));const prep=await wc.executeJavaScript(prepareAttachmentScript(prefs.url,meta,marker),true);if(!prep?.ok||typeof prep.selector!=='string')return{ok:false,touched:false,reason:prep?.reason||'attachment-input-unavailable'};if(wc.debugger.isAttached())return{ok:false,touched:false,reason:'debugger-in-use'};wc.debugger.attach('1.3');debugAttached=true;const doc=await wc.debugger.sendCommand('DOM.getDocument',{depth:1});const result=await wc.debugger.sendCommand('DOM.querySelectorAll',{nodeId:doc.root.nodeId,selector:prep.selector});if(result.nodeIds?.length!==1||!sameTarget())return{ok:false,touched:false,reason:'attachment-input-ambiguous'};touched=true;await wc.debugger.sendCommand('DOM.setFileInputFiles',{nodeId:result.nodeIds[0],files:list.map(f=>f.path)});wc.debugger.detach();debugAttached=false;const until=Date.now()+45000;for(;;){if(!sameTarget())return{ok:false,touched:true,reason:'target-changed'};const status=await wc.executeJavaScript(attachmentStatusScript(prefs.url,meta,marker),false);if(status?.ready){verified=true;return{ok:true,touched:true,meta,marker};}if(['not-attachment-target','attachment-target-changed','unexpected-attachments','attachment-upload-error','response-in-progress'].includes(status?.reason)||Date.now()>until)return{ok:false,touched:true,reason:status?.reason||'attachment-unconfirmed'};await new Promise(r=>setTimeout(r,700));}}catch(e){return{ok:false,touched,reason:e?.message||'attachment-failed'};}finally{if(debugAttached&&wc.debugger.isAttached())wc.debugger.detach();if(!verified&&!wc.isDestroyed()&&sameTarget()){try{await wc.executeJavaScript(clearAttachmentMarkerScript(prefs.url,marker),false);}catch{}}}}
 async function sendText(raw,mode='chat'){const text=typeof raw==='string'?raw.trim().slice(0,8000):'',selected=mode==='chat'?[...attachments]:[];if(attachmentReview)return{ok:false,message:tr('Review or discard the unfinished attachments in the full chat first.','Bitte prüfe oder verwerfe die offenen Anhänge im ganzen Chat.')};if((!text&&!selected.length)||sending)return{ok:false,message:tr('Enter a message or attach a file first.','Schreibe zuerst eine Nachricht oder hänge eine Datei an.')};if((mode==='coding'||mode==='coding-work')&&!folder)return{ok:false,message:tr('Choose a project folder first.','Wähle zuerst einen Projektordner.')};if(!isPersonalDotUrl(prefs.url))return{ok:false,message:isolated
   ?tr('Separate profile. Save your draft, quit and open Dotty from Start.','Separates Profil. Entwurf sichern, beenden und Dotty im Startmenü öffnen.')
   :tr('Use Connect to ChatGPT above, sign in if prompted and select your existing Dot.','Tippe oben auf „Mit ChatGPT verbinden“, melde dich bei Bedarf an und wähle deinen Dot.')};if(!alive(chat)){createChat();return{ok:false,message:tr('Connecting. Try again when ready.','Verbindung wird aufgebaut. Versuche es gleich erneut.')};}if(!sameTarget()||chat.webContents.isLoading())return{ok:false,message:tr('Your personal Dot is not ready. Open full chat to verify the connection.','Der persönliche Dot ist noch nicht bereit. Öffne den ganzen Chat zur Prüfung.')};
  sending=true;lastActivity=Date.now();clearTimeout(hideTimer);clearTimeout(fadeTimer);fadeEpoch++;fading=false;publish();let outgoing=text;const isCode=mode==='coding'||mode==='coding-work';let options;
  try{const source=chat,route=prefs.url;
   const before=await source.webContents.executeJavaScript(dotStatusScriptFor(route,!visible(source)),false);
   if(before?.atLatest===false){latestPending=true;return{ok:false,message:tr('Syncing latest messages. Try again shortly.','Synchronisiere neue Nachrichten. Versuche es gleich erneut.')};}
   const check=assess(before,source===chat&&route===prefs.url&&sameTarget()&&!source.webContents.isLoading());
   if(check==='draft')return{ok:false,message:tr('Finish the draft in Full chat first.','Erst den Entwurf im ganzen Chat abschließen.')};
   if(check!=='ready')return{ok:false,message:tr('Dot is not ready yet. Try again shortly.','Dot ist noch nicht bereit. Versuche es gleich erneut.')};
   if(isCode){
     const target=prefs.url,project=folder;
     const approval=await protectedDialog(dialog.showMessageBox,avatar,{
       type:'question',title:'Dotty',message:mode==='coding-work'?tr('Request Work/Codex? Usage limits apply.','Work/Codex anfragen? Es gelten die Nutzungslimits.'):tr('Ask for a patch in regular chat?','Im normalen Chat um einen Patch bitten?'),
       detail:text,checkboxLabel:tr('Include folder path: ','Ordnerpfad mitsenden: ')+project,checkboxChecked:false,
       buttons:[tr('Send','Senden'),tr('Cancel','Abbrechen')],defaultId:1,cancelId:1,noLink:true
     });
     if(approval.response!==0||project!==folder||prefs.url!==target||!sameTarget()||panel!=='coding')
       return {ok:false,message:tr('Not sent.','Nicht gesendet.')};
     outgoing=require('./coding-request.cjs').prepareCodingRequest(text,mode,approval.checkboxChecked?project:'');
   }
   if(before?.latestAssistant){lastSeen=before.latestAssistant.id;lastReply=before.latestAssistant.text;}baseline=true;
    if(selected.length){const upload=await uploadSelected(selected);if(upload.touched){attachments=attachments.filter(f=>!selected.some(s=>s.id===f.id));publish();}if(!upload.ok){if(upload.touched){attachmentReview=true;reviewOpened=false;}return{ok:false,message:upload.touched?tr('The files may be in the official composer. Open full chat to review; no message was sent and no retry is automatic.','Die Dateien könnten im Original-Chat bereitliegen. Öffne ihn zur Kontrolle; keine Nachricht wurde gesendet und es gibt keine automatische Wiederholung.'):tr('The official attachment input could not be verified. No file was uploaded. Open full chat to attach manually.','Das originale Anhangsfeld war nicht eindeutig. Keine Datei wurde hochgeladen. Nutze den ganzen Chat.')};}options={attachments:upload.meta,marker:upload.marker};}
    if(!sameTarget())return{ok:false,message:tr('Target changed; nothing was sent.','Ziel gewechselt; nichts gesendet.')};const res=await chat.webContents.executeJavaScript(sendMessageScript(outgoing,prefs.url,options),true);if(res?.submitted){requestedReply=true;busy=true;change(1);lastUserId=res.userId||res.priorUserId||lastUserId;if(isCode){codingSession=true;codingStatus=tr('Task sent to Dot','Auftrag an Dot übergeben');addCodeLog(codingStatus+' · '+folder);}}
    if(options&&!res?.ok){attachmentReview=true;reviewOpened=false;}if(res?.ok){attachmentReview=false;reviewOpened=false;setPanel('none',false);schedulePoll(500);return{ok:true,submitted:true,message:tr('Sent to your Dot.','Gesendet.')};}
    if(res?.submitted)return{ok:false,submitted:true,message:tr('The send was attempted once but not confirmed. Check the full chat before retrying.','Einmal gesendet, aber nicht bestätigt. Bitte vor einem erneuten Senden im ganzen Chat prüfen.')};
    const reason=res?.reason==='existing-draft'?tr('There is already a draft in the full chat.','Erst den Entwurf im ganzen Chat abschließen.'):tr('The official send control could not be verified. No message was sent; open full chat.','Der originale Sendeknopf war nicht eindeutig. Nichts gesendet; öffne den ganzen Chat.');return{ok:false,message:reason};
  }catch{if(options){attachmentReview=true;reviewOpened=false;}return{ok:false,message:tr('The connection could not be verified. No automatic retry.','Verbindung konnte nicht bestätigt werden. Keine automatische Wiederholung.')};}finally{if(options?.marker&&sameTarget()){try{const {clearAttachmentMarkerScript}=require('./attachment-bridge.cjs');await chat.webContents.executeJavaScript(clearAttachmentMarkerScript(prefs.url,options.marker),false);}catch{}}sending=false;publish();armReplyTimeout();schedulePoll(400);}}
 function saveBrain(value){prefs.brainText=instruction(value);savePrefs();return true;}
 async function handoffBrain(value){const text=instruction(value);if(!text)return{ok:false,message:tr('Enter your instructions.','Gib deine Arbeitsanweisung ein.')};return sendText((prefs.language==='de'?'Meine Arbeitsanweisung für unsere Zusammenarbeit:\n\n':'My instructions for our work together:\n\n')+text,'chat');}
 async function tryVoice(){if(!voicePending||!alive(chat)||chat.webContents.isLoading())return;voicePending=false;let ok=false;try{if(sameTarget()){micUntil=Date.now()+30000;ok=await chat.webContents.executeJavaScript(callScript,true);}}catch{}if(ok){voiceActive=true;lastActivity=Date.now();publish();schedulePoll(700);}else{showChat();showBubble(tr('Use the official call button in your Dot chat.','Nutze das originale Anrufsymbol im Dot-Chat.'),{hint:true,force:true});}}
 const speech=require('./local-speech.cjs');
 let speechEpoch=0,localSpeaking=false,lastVoice='';
 function stopSpeech(){
   speechEpoch++;localSpeaking=false;
   speech.stop();
   readAloudStatus='';
 }
 function localRead(text,settings=prefs){
   const epoch=++speechEpoch;localSpeaking=true;
   readAloudStatus=tr('Reading locally...','Lokale Wiedergabe...');
   publish();
   speech.speak(text,settings,false,voice=>{
     if(epoch===speechEpoch){lastVoice=voice;readAloudStatus=voice;publish();}
   }).catch(()=>false).then(ok=>{
     if(epoch!==speechEpoch||isQuitting)return;
     localSpeaking=false;
     if(!ok)lastVoice=settings.speechEngine==='nano'?tr('Nano unavailable. Select Auto.','Nano nicht verfügbar. Auto wählen.'):tr('Voice unavailable.','Stimme nicht verfügbar.');
     readAloudStatus=ok?'':lastVoice;
     publish();
   });
 }
 function openVoice(){stopSpeech();lastActivity=Date.now();if(prefs.alwaysExternal){external();return;}if(!isPersonalDotUrl(prefs.url)){showChat();return;}if(!alive(chat))createChat();if(voiceActive&&sameTarget()){chat.webContents.executeJavaScript(actionScript(['End call','Hang up','Anruf beenden','Auflegen']),true).then(ok=>{if(ok){voiceActive=false;micUntil=0;publish();schedulePoll(700);}else showChat();}).catch(()=>showChat());return;}voicePending=true;setTimeout(tryVoice,500);}
 async function voiceSettings(){if(!showChat())return;let ok=false;try{if(!chat.webContents.isLoading()&&policy.isChat(chat.webContents.getURL())){ok=await chat.webContents.executeJavaScript(actionScript(['Voice','Stimme','Sprache','Voix']),true);if(!ok){const menu=await chat.webContents.executeJavaScript(actionScript(['Settings','Einstellungen','Paramètres']),true);if(menu){await new Promise(r=>setTimeout(r,500));ok=await chat.webContents.executeJavaScript(actionScript(['Voice','Stimme','Sprache','Voix']),true);}}}}catch{}if(!ok)showBubble(tr('Choose ChatGPT Settings → Voice to hear and select the original OpenAI voices.','Wähle ChatGPT Einstellungen → Stimme für die originalen OpenAI-Stimmen.'),{hint:true,force:true});}
 async function readAloud(id=activeBubbleId||lastSeen,automatic=false){if(!id||!lastReply||readInFlight||voiceActive||busy||(!automatic&&(replyDemo||replyHint)))return false;if(id!==lastSeen)return false;
 if(autoReadPending?.id===id)autoReadPending=null;
 if(prefs.speechEngine!=='official'){
   localRead(lastReply);
   return true;
 }
 readInFlight=true;let ok=false;try{if(sameTarget()&&!chat.webContents.isLoading()){const route=prefs.url,wc=chat.webContents;ok=await wc.executeJavaScript(readAloudScript(route,id),true);if(!ok&&sameTarget()&&route===prefs.url&&!visible(chat)){let menuId=null;try{menuId=await wc.executeJavaScript(readAloudMenuScript(route,id,'open'),true);if(typeof menuId==='string'){await new Promise(r=>setTimeout(r,350));if(sameTarget()&&route===prefs.url)ok=await wc.executeJavaScript(readAloudMenuScript(route,id,'read',menuId),true);}}finally{if(!ok&&typeof menuId==='string'&&sameTarget()&&route===prefs.url)await wc.executeJavaScript(readAloudMenuScript(route,id,'close',menuId),true).catch(()=>{});}}}}catch{}finally{readInFlight=false;}readAloudStatus=ok?tr('Reading aloud…','Wird vorgelesen…'):tr('The official Read Aloud control is not available for this reply.','Vorlesen ist für diese Antwort im Original-Chat nicht verfügbar.');if(ok)lastActivity=Date.now();publish();return !!ok;}
 function stopVision(){clearTimeout(captureTimer);seeing=false;previewReady=false;selectedSource=null;sourceCache=[];publish();}
 function openVision(){if(!prefs.enableVision)return;if(alive(captureWindow)){captureWindow.show();captureWindow.focus();return;}stopVision();captureWindow=new BrowserWindow(localOptions({width:540,height:650,minWidth:380,minHeight:420,title:'Dotty · Bild wählen',backgroundColor:'#191623',frame:true,resizable:true,alwaysOnTop:true,webPreferences:{preload:path.join(__dirname,'preload.cjs'),contextIsolation:true,sandbox:true,nodeIntegration:false,webSecurity:true,devTools:false,backgroundThrottling:false}}));lockLocal(captureWindow);captureWindow.loadFile(path.join(__dirname,'capture.html'));captureWindow.once('ready-to-show',()=>captureWindow.show());captureWindow.on('closed',()=>{captureWindow=null;stopVision();});}
 async function listSources(){sourceCache=(await desktopCapturer.getSources({types:['screen','window'],thumbnailSize:{width:0,height:0},fetchWindowIcons:false})).filter(s=>!/^Dotty(?:$|[ ·–])/i.test(s.name));return sourceCache.map(s=>({id:s.id,name:(s.id.startsWith('screen:')?'Bildschirm · ':'Fenster · ')+s.name}));}
 function chooseSource(id){if(typeof id!=='string')return false;selectedSource=sourceCache.find(s=>s.id===id)||null;return !!selectedSource;}
 function visionPermissions(){session.defaultSession.setDisplayMediaRequestHandler((req,callback)=>{const main=alive(captureWindow)?captureWindow.webContents.mainFrame:null;const same=main&&req.frame&&req.frame.processId===main.processId&&req.frame.routingId===main.routingId;
   if(!core.dotty_allow_capture(prefs.enableVision?1:0,same?1:0,selectedSource?1:0,req.userGesture?1:0,req.videoRequested?1:0,req.audioRequested?1:0)){callback(null);return;}const selected=selectedSource;selectedSource=null;seeing=true;previewReady=false;publish();captureWindow.hide();captureTimer=setTimeout(()=>{if(alive(captureWindow))captureWindow.destroy();stopVision();showBubble('Die Bildaufnahme wurde nach 15 Sekunden beendet.',{hint:true});},15000);callback({video:selected});});}
 function readyCapture(ready){clearTimeout(captureTimer);previewReady=ready===true;seeing=previewReady;publish();if(alive(captureWindow)){captureWindow.show();captureWindow.focus();}return {ready:previewReady};}
 async function shareCapture(data){if(!previewReady||!prefs.enableVision||typeof data!=='string'||!data.startsWith('data:image/png;base64,')||data.length>24*1024*1024)throw Error('Kein freigegebenes Einzelbild.');const img=nativeImage.createFromDataURL(data);if(img.isEmpty())throw Error('Ungültiges Bild.');const size=img.getSize();if(size.width>2160||size.height>2160)throw Error('Bild zu groß.');clipboard.writeImage(img);stopVision();if(alive(captureWindow))captureWindow.close();const embedded=showChat();let pasted=false;
   if(embedded&&prefs.attachScreenshot&&visible(chat)){try{if(!chat.webContents.isLoading()&&sameTarget()){const focus=await chat.webContents.executeJavaScript(`(() => {const a=[...document.querySelectorAll('textarea:not([disabled]),[contenteditable=true][role=textbox]')].filter(e=>e.getClientRects().length&&!e.closest('aside,nav,[role=dialog],[hidden],[aria-hidden=true]'));if(a.length!==1)return false;a[0].focus();return document.activeElement===a[0];})()`,true);if(focus){chat.webContents.paste();pasted=true;}}}catch{}}
   const message=pasted?'Bild wurde zum Einfügen in den Dot-Chat übergeben. Prüfe den Anhang und drücke Senden.':'Bild ist in der Zwischenablage. Drücke Strg+V im Dot-Chat, prüfe das Bild und sende es selbst.';showBubble(message,{hint:true});return {message};}
 const microphone=require('./microphone.cjs');
 let micUntil=0,micRevision=0;
 function eligibleMic(wc,origin,details,audioOnly){
   if(!alive(chat)||wc!==chat.webContents)return false;
   let os='unknown';
   try{os=require('electron').systemPreferences.getMediaAccessStatus('microphone');}catch{return false;}
   return microphone.eligible({origin,mainFrame:details?.isMainFrame,selected:sameTarget(),
     audioOnly,os,until:micUntil,now:Date.now()});
 }
 function permissions(){
   const ses=session.fromPartition('persist:dotty-chat'),granted=new Set();
   ses.setPermissionCheckHandler((wc,permission,origin,details)=>{
     if(permission==='media')return prefs.rememberMic&&prefs.micApproved&&
       eligibleMic(wc,origin,details,details?.mediaType==='audio');
     return permission==='notifications'&&policy.isChat(origin)&&granted.has(permission);
   });
   ses.setPermissionRequestHandler(async(wc,permission,callback,details)=>{
     const origin=details.requestingUrl||details.requestingOrigin||'';
     if(!policy.mayAskPermission(permission,origin,details.mediaTypes||[]))return callback(false);
     const mic=permission==='media',revision=micRevision;
     const allowed=()=>revision===micRevision&&eligibleMic(wc,origin,details,true);
     if(mic&&!allowed())return callback(false);
     if(mic&&prefs.rememberMic&&prefs.micApproved)return callback(true);
     let accept=false;
     try{
       const r=await protectedDialog(dialog.showMessageBox,{
         type:'question',title:'Dotty',
         message:mic?tr('Allow microphone for this Dot call?','Mikrofon fuer diesen Dot-Anruf erlauben?'):
           tr('Allow ChatGPT notifications?','ChatGPT Benachrichtigungen erlauben?'),
         buttons:[tr('Allow','Erlauben'),tr('Deny','Nicht erlauben')],defaultId:1,cancelId:1,
         ...(mic?{checkboxLabel:tr('Remember for future Dot calls','Fuer weitere Dot-Anrufe merken'),checkboxChecked:prefs.rememberMic}:{})
       });
       accept=r.response===0&&(!mic||allowed());
       if(accept&&mic){
         prefs.rememberMic=prefs.micApproved=r.checkboxChecked===true;
         trySave();publish();
       }else if(accept)granted.add(permission);
     }catch{accept=false;}
     callback(accept);
   });
   ses.on('will-download',(_e,item)=>item.setSaveDialogOptions({title:'Datei aus ChatGPT speichern'}));}
 async function sleepNow(){if(!alive(chat)){sleeping=true;setPanel('none',false);return{ok:true,message:tr('Already sleeping.','Schläft bereits.')};}if(busy||sending||requestedReply||voiceActive||autoReadPending||readInFlight||codingSession||draftPresent||attachmentReview||visible(chat))return{ok:false,message:tr('Dotty is using the chat or has a draft. Finish first.','Dotty verwendet den Chat oder hat einen Entwurf. Bitte zuerst abschließen.')};try{if(sameTarget()){const st=await chat.webContents.executeJavaScript(dotStatusScriptFor(prefs.url),false);if(!st?.connected||st.busy||st.draftPresent||st.attachmentsPresent||st.callActive!==false)return{ok:false,message:tr('Cannot verify a safe idle state.','Der sichere Ruhezustand ist nicht bestätigt.')};}}catch{return{ok:false,message:tr('Cannot verify a safe idle state.','Der sichere Ruhezustand ist nicht bestätigt.')};}sleeping=true;chat.destroy();connected=false;ready=false;setPanel('none',false);publish();return{ok:true,message:tr('Sleeping; click Dotty to reconnect.','Schläft; klicke Dotty zum Aufwecken.')};}
 function schedulePoll(delay){clearTimeout(pollTimer);if(!alive(chat)||sleeping||isQuitting)return;const ms=delay??(latestPending&&!visible(chat)?750:busy||requestedReply||voiceActive?1000:autoReadPending?1000:Math.min(5000,Math.max(2000,prefs.pollSeconds*1000)));pollTimer=setTimeout(async()=>{try{await checkReplies(true);}finally{schedulePoll();}},ms);}
 async function ensureObserver(){if(observerInstalled||!sameTarget()||typeof replyObserverScript!=='function')return;try{const result=await chat.webContents.executeJavaScript(replyObserverScript(prefs.url,observerNonce),false);observerInstalled=result?.ok===true;}catch{observerInstalled=false;}}
 let stopChord=null;
 function openShortcutChat(){setPanel(panel==='chat'&&visible(avatar)?'none':'chat');}
 function activateShortcuts(){stopChord?.();stopChord=null;shortcutStatus=shortcuts.register(globalShortcut,prefs,{shortcutChat:openShortcutChat,shortcutVoice:()=>{if(!voicePending)openVoice();}});if(prefs.shortcutChat===shortcuts.modifierChord){stopChord=require('./chord-process.cjs').start(()=>{if(!isQuitting)openShortcutChat();},value=>{shortcutStatus.shortcutChat=value;publish();});}}
 function applyPrefs(raw){const {startup,...values}=raw||{};for(const key of Object.keys(shortcuts.defaults)){if(Object.hasOwn(values,key)&&shortcuts.normalize(values[key],key==='shortcutChat'&&process.platform==='win32')===null)throw Error(tr('Use at least two modifiers and a letter, digit or F-key (e.g. Control+Alt+Shift+D), or leave blank.','Nutze mindestens zwei Modifikatortasten und einen Buchstaben, eine Zahl oder F-Taste (z. B. Strg+Alt+Umschalt+D), oder lasse das Feld leer.'));}const next=clean({...prefs,...values});if(next.shortcutChat&&next.shortcutChat===next.shortcutVoice)throw Error(tr('Choose different shortcuts for chat and calls.','Wähle unterschiedliche Kürzel für Chat und Anruf.'));if(next.speechEngine!==prefs.speechEngine||next.localVoice!==prefs.localVoice||(prefs.autoReadAloud&&!next.autoReadAloud))stopSpeech();if(!next.rememberMic){micRevision++;micUntil=0;}
 prefs=clean({...prefs,...values,outputRoot:prefs.outputRoot,micApproved:prefs.micApproved&&next.rememberMic,x:prefs.x,y:prefs.y,url:prefs.url,brainText:prefs.brainText,panelSizes:prefs.panelSizes});activateShortcuts();savePrefs();if(process.platform==='win32'&&typeof startup==='boolean')app.setLoginItemSettings({openAtLogin:startup});if(alive(avatar)){avatar.setAlwaysOnTop(prefs.avatarTop);layout();}if(alive(chat)){chat.setAlwaysOnTop(prefs.chatTop);if(visible(chat))chat.setBounds(chatBounds());}if(!prefs.enableVision&&alive(captureWindow))captureWindow.close();if(!prefs.badge){unread=0;publish();}if(!prefs.autoReadAloud)autoReadPending=null;armReplyTimeout();if(!prefs.ecoMode&&sleeping&&isPersonalDotUrl(prefs.url))createChat();publish();schedulePoll(500);return snapshot();}
 async function checkReplies(force=false){if(polling||sending||!alive(chat)||chat.webContents.isLoading())return;const now=Date.now(),interval=busy||requestedReply||voiceActive?1000:Math.min(5000,Math.max(2000,prefs.pollSeconds*1000));if(!force&&now-lastPoll<interval)return;lastPoll=now;polling=true;
  try{if(!sameTarget()){if(connected||voiceActive){connected=false;ready=false;voiceActive=false;publish();}return;}const source=chat,target=prefs.url;
    const result=await source.webContents.executeJavaScript(dotStatusScriptFor(target,!visible(source)),false);
    if(source!==chat||target!==prefs.url||!sameTarget()||source.webContents.isLoading())return;
    const connection=assess(result,true,connected);
    if(connection==='offline'){
      const changed=connected||ready||observedWorking||voiceActive!==!!result?.callActive||busy!==!!result?.busy;observedWorking=false;pendingActivityId=null;pendingActivitySince=0;
      connected=ready=false;
      voiceActive=!!result?.callActive;
      busy=!!result?.busy;
      if(changed)publish();
      return;
    }
    const prevDraft=draftPresent,prevReady=ready,prevConnected=connected,prevBusy=busy,prevVoice=voiceActive,prevWorking=observedWorking;
    if(result.atLatest!==false&&result.pendingUser&&result.latestUser?.id){if(pendingActivityId!==result.latestUser.id){pendingActivityId=result.latestUser.id;pendingActivitySince=now;}}
    else{pendingActivityId=null;pendingActivitySince=0;}
    observedWorking=!!result.workingIndicator||!!pendingActivityId&&now-pendingActivitySince<10*60*1000;if(result.callActive&&!voiceActive)stopSpeech();connected=true;ready=connection==='ready';draftPresent=!!result.draftPresent||!!result.attachmentsPresent;if(attachmentReview&&reviewOpened&&visible(chat)&&!result.draftPresent&&!result.attachmentsPresent&&result.ready){attachmentReview=false;reviewOpened=false;}busy=!!result.busy||requestedReply&&!result.latestAssistant;state=connected?(busy?1:2):0;
    if(result.callActive===false&&voiceActive){voiceActive=false;micUntil=0;}if(result.callActive===true)voiceActive=true;if(!connected){if(prevConnected!==connected||prevVoice!==voiceActive)publish();return;}await ensureObserver();if(panel==='history')await refreshHistory();
    if(result.latestUser?.id)lastUserId=result.latestUser.id;
    latestPending=result.atLatest===false;
    if(latestPending){languageCard=null;replyImageId=null;publish();return;}
    const item=result.latestAssistant;
    const nextImageId=result.imageId===item?.id?result.imageId:null;
    const imageChanged=nextImageId!==replyImageId;replyImageId=nextImageId;
    if(imageChanged&&['reply','peek'].includes(panel)&&prefs.adaptiveBubbles&&!manualBubble){measuredBubbleHeight=null;layout(true);}
    const nextCard=result.languageCard?.id===item?.id?result.languageCard:null;
    if(JSON.stringify(nextCard)!==JSON.stringify(languageCard)){languageCard=nextCard;publish();}
    if(!baseline){baseline=true;if(item){lastSeen=item.id;lastReply=item.text;activeBubbleId=item.id;replyText=prefs.showText?item.text:'';}publish();return;}
    if(item&&typeof item.id==='string'&&typeof item.text==='string'){
      if(item.id!==lastSeen||(requestedReply&&item.text!==lastReply)){lastSeen=item.id;lastReply=item.text;lastActivity=now;newReplyPending=true;if(prefs.badge&&!visible(chat))unread=core.dotty_unread(unread,1,0)>>>0;replySequence++;readAloudStatus='';autoReadPending=prefs.autoReadAloud?{id:item.id,url:prefs.url,readyAt:now+850}:null;const show=core.dotty_show_reply(prefs.replyBubbles?1:0,visible(chat)?1:0,(prefs.showWhileOpen||requestedReply)?1:0,1);const wasRequested=requestedReply,priorHop=hopEpoch;if(show){showBubble(item.text,{id:item.id});}else{activeBubbleId=item.id;replyText=item.text;replyHint=false;replyDemo=false;publish();}if(codingSession){codingStatus=tr('Dot update received','Dot-Update erhalten');addCodeLog(item.text);}if(wasRequested)requestedReply=false;busy=!!result.busy;if(hopEpoch===priorHop&&prefs.animations!==false&&visible(avatar))hop={x:0,y:0,kind:'joy',epoch:++hopEpoch};publish();}
      else if(item.text!==lastReply){const beforeDims=effectivePanelDimensions().join(',');if(autoReadPending?.id===item.id)autoReadPending.readyAt=now+850;lastReply=item.text;lastActivity=now;replyText=item.text;replyHint=false;replyDemo=false;if(['reply','peek'].includes(panel)){if(prefs.adaptiveBubbles&&!manualBubble&&effectivePanelDimensions().join(',')!==beforeDims)layout(true);armReplyTimeout();}if(codingSession&&codingLog.length&&codingStatus===tr('Dot update received','Dot-Update erhalten'))codingLog[codingLog.length-1].text=item.text.slice(0,1600);publish();}
    }
    if(autoReadPending&&(!prefs.autoReadAloud||autoReadPending.url!==prefs.url||item?.id!==autoReadPending.id||voiceActive))autoReadPending=null;
    if(autoReadPending&&!busy&&!result.busy&&now>=autoReadPending.readyAt&&!voiceActive){const pending=autoReadPending;autoReadPending=null;await readAloud(pending.id,true);}
    if(imageChanged||prevWorking!==observedWorking||prevDraft!==draftPresent||prevReady!==ready||prevBusy!==busy||prevConnected!==connected||prevVoice!==voiceActive)publish();if(autoReadPending)schedulePoll(1000);
    // Never suspend a requested task, active call, existing draft, or visible ChatGPT session.
    if(codingSession&&!requestedReply&&!busy&&now-lastActivity>30*60*1000){codingSession=false;codingStatus=tr('Monitoring paused after inactivity','Überwachung nach Inaktivität pausiert');publish();}
    if(prefs.ecoMode&&panel==='none'&&!visible(chat)&&!voiceActive&&!codingSession&&!requestedReply&&!busy&&!draftPresent&&!attachmentReview&&now-lastActivity>8*60*1000){await sleepNow();}
  }catch{if(connected||observedWorking){connected=false;ready=false;observedWorking=false;pendingActivityId=null;pendingActivitySince=0;publish();}}finally{polling=false;}}
 const outputs=require('./outputs.cjs');
 let exporting=false;
 async function readReplyImage(allowCapture=false){
   const valid=()=>sameTarget()&&prefs.showText&&!replyDemo&&!replyHint&&['reply','peek'].includes(panel)&&lastSeen&&activeBubbleId===lastSeen&&replyImageId===lastSeen;
   if(!valid())return null;
   const id=lastSeen,target=prefs.url,wc=chat.webContents,still=()=>valid()&&sameTarget()&&target===prefs.url&&lastSeen===id&&wc===chat.webContents;
   try{
     const code=require('./reply-image.cjs');
     let url=await wc.executeJavaScriptInIsolatedWorld(1033,[{code:code.script(target,id)}]);
     if(!still())return null;
     if(typeof url==='string'&&url.startsWith('data:image/png;base64,')&&url.length<=8000000)return url;
     if(!allowCapture)return null;
     // Explicit user click only: display the same pixels already rendered by the official chat.
     const r=await wc.executeJavaScriptInIsolatedWorld(1033,[{code:code.script(target,id,true)}]);
     if(!r||!still()||!['x','y','width','height'].every(k=>Number.isSafeInteger(r[k]))||r.x<0||r.y<0||r.width<32||r.height<32||r.width*r.height>2000000)return null;
     const captured=await wc.capturePage(r,{stayHidden:true});
     if(!still()||captured.isEmpty())return null;
     url=captured.toDataURL();return url.startsWith('data:image/png;base64,')&&url.length<=8000000?url:null;
   }catch{return null;}
 }
 async function viewReplyImage(){
   const url=await readReplyImage(true);
   if(url&&alive(avatar))avatar.webContents.send('dotty:reply-preview',url);
   else if(alive(avatar))await protectedDialog(dialog.showMessageBox,avatar,{message:tr('View this image in the original chat.','Bild im Original-Chat öffnen.')});
 }
 async function exportAction(kind){
   if(exporting||!alive(avatar))return;
   exporting=true;
   try{
     const downloads=app.getPath('downloads'),root=prefs.outputRoot;
     if(kind==='recipe'){
       await require('./recipe.cjs').workflow({downloads,root,nativeImage,tr,
         ask:options=>protectedDialog(dialog.showMessageBox,avatar,options),
         pick:options=>protectedDialog(dialog.showOpenDialog,avatar,options),
         reveal:file=>shell.showItemInFolder(file)});
       return;
     }
     if(kind==='choose'||kind==='reset'){
       let next='';
       if(kind==='choose'){
         const pick=await protectedDialog(dialog.showOpenDialog,avatar,{
           title:tr('Choose workspace','Arbeitsordner wählen'),defaultPath:root||downloads,
           properties:['openDirectory','createDirectory']});
         if(pick.canceled||pick.filePaths.length!==1)return;
         next=pick.filePaths[0];
         outputs.destination(downloads,next);
         await outputs.directory(next);
       }
       prefs.outputRoot=next;
       try{savePrefs();}catch(err){prefs.outputRoot=root;throw err;}
       return;
     }
     const raw=replyText;
     let frame=null;
     if(kind==='frame'){
       if(!['peek','reply'].includes(panel)||!raw||!prefs.showText||replyDemo||replyHint)return;
       const png=await avatar.webContents.executeJavaScript(
         "document.querySelector('.panel-body:not([hidden]) .local-film canvas')?.toDataURL('image/png')");
       if(typeof png!=='string'||!png.startsWith('data:image/png;base64,')||png.length>1500000)return;
       frame=Buffer.from(png.slice(22),'base64');
     }
     const images=require('./image-copy.cjs');
     let file='',data,mode,description='',format=kind;
     if(kind==='png'||kind==='image'){
       const pick=await protectedDialog(dialog.showOpenDialog,avatar,{
         title:tr('Choose an image copy source','Original für Bildkopie wählen'),properties:['openFile'],
         filters:[{name:'Image',extensions:kind==='png'?['png']:['png','jpg','jpeg']}]});
       if(pick.canceled||pick.filePaths.length!==1)return;
       file=pick.filePaths[0];
       data=await images.readImage(file);
       if(kind==='image'){
         const size=images.dimensions(data);
         const choice=await protectedDialog(dialog.showMessageBox,avatar,{
           type:'question',title:'Dotty',message:tr('Centered crop','Mittiger Zuschnitt'),
           detail:file+' · '+size.width+' × '+size.height,
           buttons:[tr('Full image','Ganzes Bild'),'1:1','16:9',tr('Cancel','Abbrechen')],defaultId:3,cancelId:3});
         mode=['full','square','wide'][choice.response];
         if(!mode)return;
         const area=images.bounds(size,mode);
         description=' · '+area.width+' × '+area.height+' · '+['Original','1:1','16:9'][choice.response];
         const encoding=await protectedDialog(dialog.showMessageBox,avatar,{
           type:'question',title:'Dotty',message:tr('Copy format','Kopie speichern als'),
           detail:tr('JPEG loses transparency.','JPEG entfernt Transparenz.'),
           buttons:['PNG','JPEG',tr('Cancel','Abbrechen')],defaultId:2,cancelId:2});
         format=['png','jpg'][encoding.response];
         if(!format)return;
       }
     }else if(!raw||!prefs.showText||replyDemo||replyHint)return;
     const target=outputs.destination(downloads,root);
     const source=frame?tr('Current frame','Aktuelles Bild'):file||outputs.documentText(raw).slice(0,180).replace(/[\u0000-\u001f\u202a-\u202e\u2066-\u2069]/gu,' ');
     const answer=await protectedDialog(dialog.showMessageBox,avatar,{
       type:'question',title:'Dotty',message:tr('Save a local copy?','Lokale Kopie speichern?'),
       detail:source+description+'\n\n'+(frame?'PNG':format.toUpperCase())+' → '+target,
       buttons:[tr('Save','Speichern'),tr('Cancel','Abbrechen')],defaultId:1,cancelId:1});
     if(answer.response!==0)return;
     if(!file&&(raw!==replyText||!prefs.showText||replyHint||replyDemo))throw Error('changed');
     let bytes;
     if(frame)bytes=outputs.pngCopy(nativeImage,frame);
     else if(file){
       bytes=kind==='image'?await images.convertApproved(nativeImage,data,mode,format):outputs.pngCopy(nativeImage,data);
     }else if(kind==='pdf')bytes=await outputs.pdf(BrowserWindow,raw);
     else if(kind==='pptx')bytes=require('./pptx.cjs').pptx(raw);
     else if(kind==='xlsx')bytes=outputs.xlsx(raw);
     else if(kind==='csv')bytes=outputs.csv(raw);
     else bytes=Buffer.from(outputs.documentText(raw));
     const saved=await outputs.store(downloads,root,frame?'png':format,bytes);
     shell.showItemInFolder(saved);
   }catch{
     await protectedDialog(dialog.showMessageBox,avatar,{type:'warning',title:'Dotty',
       message:tr('Check the file and output folder.','Datei und Ausgabeordner prüfen.')});
   }finally{exporting=false;}
 }
 let pinsBusy=false;
 async function pinAction(add){
   if(pinsBusy||!alive(avatar))return;
   pinsBusy=true;
   const board=require('./pins.cjs').createBoard(app.getPath('userData'),require('electron').safeStorage);
   const ask=(message,detail,options)=>protectedDialog(dialog.showMessageBox,avatar,{
     title:tr('Private pins','Private Pinnwand'),message,detail,
     type:'question',buttons:options,noLink:true,cancelId:0,defaultId:0});
   const close=tr('Close','Schließen');
   try{
     if(add){
       const text=replyText;
       if(!prefs.showText||!text||replyDemo||replyHint)return;
       const decision=await ask(tr('Save this reply encrypted on this PC?','Antwort verschlüsselt auf diesem PC speichern?'),
         text.slice(0,240),[close,tr('Pin','Anheften')]);
       if(decision.response!==1||text!==replyText||!prefs.showText)return;
       await board.add(text);
     }
     let index=0;
     while(alive(avatar)){
       const items=await board.list();
       if(!items.length){
         if(!add)await ask(tr('No pins','Keine Einträge'),'',[close]);
         break;
       }
       index%=items.length;
       const text=items[index];
       const controls=[close,tr('Delete…','Löschen…')];
       if(items.length>1)controls.push(tr('Next','Weiter'));
       const r=await ask((index+1)+' / '+items.length,text,controls);
       if(r.response===0)break;
       if(r.response===1){
         const confirm=await ask(tr('Remove this pin?','Eintrag entfernen?'),text.slice(0,120),[close,tr('Delete','Löschen')]);
         if(confirm.response===1)await board.remove(index,text);
       }else index++;
     }
   }catch(e){
     await ask(e.message==='full'?tr('12 pins. Delete one first.','12 Einträge. Erst einen löschen.'):
       tr('Encrypted pins unavailable.','Verschlüsselte Pinnwand nicht verfügbar.'),'',[close]);
   }finally{pinsBusy=false;}
 }
 function outputMenu(){
   const available=!!replyText&&prefs.showText&&!replyDemo&&!replyHint;
   const entry=(kind,en,de,enabled=true)=>({label:tr(en,de),enabled,click:()=>exportAction(kind)});
   return {label:tr('Local files','Lokale Dateien'),submenu:[
     {label:tr('Pin reply…','Antwort anheften…'),enabled:available,click:()=>pinAction(true)},
     {label:tr('Private pins…','Private Pinnwand…'),click:()=>pinAction(false)},
     {type:'separator'},
     entry('pdf','Reply as PDF','Antwort als PDF',available),
     entry('txt','Reply as text','Antwort als Text',available),
     entry('pptx','Slides as PPTX','Folien als PPTX',available&&!!require('./pptx.cjs').slides(replyText)),
     entry('xlsx','Table as XLSX','Tabelle als XLSX',available&&require('./protocol.js').visual(replyText)?.item.type==='table'),
     entry('csv','Table as CSV','Tabelle als CSV',available&&require('./protocol.js').visual(replyText)?.item.type==='table'),
     {label:tr('Preview reply image','Antwortbild anzeigen'),enabled:available&&!!lastSeen&&activeBubbleId===lastSeen&&['reply','peek'].includes(panel),click:viewReplyImage},
     entry('frame','Film frame as PNG','Filmbild als PNG',available&&['peek','reply'].includes(panel)&&
       require('./film.js').valid(require('./protocol.js').parse(replyText,'film')?.item)),
     entry('recipe','Image recipes','Bildrezepte'),
     entry('image','Crop or convert image','Bild zuschneiden oder umwandeln'),
     entry('png','PNG copy · max 1280 px wide','PNG-Kopie · max. 1280 px breit'),
     {type:'separator'},entry('choose','Choose workspace…','Arbeitsordner wählen…'),
     entry('reset','Use Downloads/Dotty','Downloads/Dotty verwenden',!!prefs.outputRoot)
   ]};
 }
 function menu(){return Menu.buildFromTemplate([{label:'Dotty '+APP_VERSION,enabled:false},{type:'separator'},{label:tr('Mini chat','Mini-Chat'),click:()=>setPanel('chat')},{label:tr('Last reply','Letzte Antwort'),enabled:!!replyText,click:()=>setPanel('reply')},{label:tr('Talk','Reden'),click:openVoice},{label:tr('Coding studio','Coding-Studio'),click:()=>setPanel('coding')},{label:tr('Brain','Gehirn'),click:()=>setPanel('brain')},{label:tr('Share a still image…','Einzelbild teilen…'),enabled:prefs.enableVision,click:openVision},{label:tr('Full official chat','Ganzer Original-Chat'),click:showChat},{label:tr('Choose personal Dot','Persönlichen Dot auswählen'),click:()=>{if(showChat())chat.loadURL(policy.DOT_HOME).catch(()=>{});}},outputMenu(),{label:tr('Preferences…','Einstellungen…'),click:()=>setPanel('settings')},{label:tr('Preview speech bubble','Sprechblase testen'),click:preview},{label:tr('Sleep now (save memory)','Jetzt schlafen (RAM sparen)'),click:()=>sleepNow().then(r=>{if(!r.ok)showBubble(r.message,{hint:true,force:true});})},{type:'separator'},{label:tr('Hide','Ausblenden'),click:()=>avatar.hide()},{label:tr('Quit Dotty','Dotty beenden'),click:()=>{isQuitting=true;app.quit();}}]);}
 let recording=null;
 const fixtureSpeech=process.argv.includes('--smoke')&&process.argv.includes('--check-dictation');
 function stopRecording(){recording?.abort();}
 app.on('before-quit',stopRecording);
 async function dictate(){
   const target=panel;
   const valid=()=>alive(avatar)&&(fixtureSpeech||avatar.isFocused())&&panel===target&&!voiceActive&&!voicePending&&!sending;
   if(recording||!['chat','reply'].includes(target)||!valid())return {ok:false,reason:'cancel'};
   if(process.argv.includes('--smoke')&&!fixtureSpeech)return {ok:false,reason:'cancel'};
   const focused=async()=>valid()&&await avatar.webContents.executeJavaScript(
     "document.activeElement===document.getElementById('"+target+"-input')",false)&&valid();
   const controller=recording=new AbortController();
   ++modalDepth;++dismissEpoch;
   dictationUntil=Date.now()+19000;
   if(!fixtureSpeech)avatar.once('blur',stopRecording);
   const guard=setInterval(()=>{if(!valid())controller.abort();},150);
   try{
     if(!await focused())return {ok:false,reason:'cancel'};
     stopSpeech();
     return await recognize({language:fixtureSpeech?'de':prefs.language,fixture:fixtureSpeech,
       focused,signal:controller.signal,onListening:()=>avatar.webContents.send('dotty:listening')});
   }finally{
     clearInterval(guard);
     avatar?.removeListener('blur',stopRecording);
     recording=null;dictationUntil=0;--modalDepth;
     armReplyTimeout();
   }
 }

 function fitBubble(v){if(replyImageId&&replyImageId===activeBubbleId)return;if(!v||!prefs.adaptiveBubbles||manualBubble||fading||!alive(avatar)||!['reply','peek'].includes(panel)||v.panel!==panel||v.replySequence!==replySequence||!Number.isFinite(v.viewport)||!Number.isFinite(v.content))return;const area=screen.getDisplayMatching(avatar.getBounds()).workArea;const [w,h]=effectivePanelDimensions();const screenLimit=geometry.maxPanelHeight(prefs.size,Math.floor(area.height*.88));const next=fittedHeight(panel,h,v.viewport,Math.min(12000,v.content),screenLimit);if(Math.abs(next-h)<8)return;measuredBubbleHeight=next;layout(true);}
 async function refreshHistory(){if(panel!=='history'||historyReading)return;const epoch=historyEpoch,route=prefs.url;if(!sameTarget()||chat.webContents.isLoading()){historyStatus=tr('Connecting…','Verbinde…');publish();return;}historyReading=true;try{const result=await chat.webContents.executeJavaScript(historyScript(route),false);if(epoch!==historyEpoch||panel!=='history'||route!==prefs.url)return;const next=result?.ok&&Array.isArray(result.messages)?result.messages.filter(v=>['user','assistant'].includes(v.role)&&typeof v.text==='string').slice(-60).map(v=>({role:v.role,text:v.text.slice(0,12001)})):[];const status=result?.ok?tr('Recently loaded messages · open full chat for older history','Zuletzt geladene Nachrichten · ältere im Original-Chat'):tr('History unavailable','Verlauf nicht verfügbar');if(JSON.stringify(next)!==JSON.stringify(historyRows)||status!==historyStatus){historyRows=next;historyStatus=status;publish();}}catch{if(epoch===historyEpoch&&panel==='history'){historyStatus=tr('History unavailable','Verlauf nicht verfügbar');publish();}}finally{historyReading=false;}}
 function own(e,...windows){return windows.some(w=>alive(w)&&e.sender===w.webContents&&e.senderFrame===w.webContents.mainFrame);}
 app.on('web-contents-created',(_e,c)=>{if(c.getType()==='window'&&c.session===session.fromPartition('persist:dotty-chat'))guardRemote(c);});
 app.whenReady().then(()=>{readPrefs();
   if(process.argv.includes('--live-diagnostics')){
     const stop=require('./live.cjs').start(app.getPath('userData'),()=>({
       selected:isPersonalDotUrl(prefs.url),open:alive(chat),exact:sameTarget(),
       loading:alive(chat)&&chat.webContents.isLoading(),call:voiceActive,busy,
       draft:draftPresent,ready:connected&&ready
     }));
     app.once('will-quit',stop);
   }
   nativeTheme.on('updated',publish);permissions();visionPermissions();createAvatar();activateShortcuts();tray=new Tray(nativeImage.createFromPath(path.join(__dirname,'icon.png')));tray.setToolTip('Dotty');tray.on('click',()=>{if(!visible(avatar))avatar.showInactive();else toggle();});tray.on('right-click',()=>tray.popUpContextMenu(menu()));
  ipcMain.on('dotty:mark-read',e=>{if(own(e,avatar)&&['reply','peek','history'].includes(panel))clearBadge();});ipcMain.on('dotty:fit-bubble',(e,v)=>{if(own(e,avatar))fitBubble(v);});ipcMain.on('dotty:panel-activity',e=>{if(own(e,avatar))armReplyTimeout();});ipcMain.on('dotty:panel',(e,n)=>{if(own(e,avatar))setPanel(n);});ipcMain.handle('dotty:send-text',(e,v,m)=>{if(!own(e,avatar))throw Error('Not allowed');return sendText(v,m);});ipcMain.handle('dotty:choose-attachments',e=>{if(!own(e,avatar))throw Error('Not allowed');return chooseAttachments();});ipcMain.handle('dotty:remove-attachment',(e,id)=>{if(!own(e,avatar))throw Error('Not allowed');return removeAttachment(id);});ipcMain.handle('dotty:choose-folder',e=>{if(!own(e,avatar))throw Error('Not allowed');return chooseFolder();});ipcMain.on('dotty:drag',(e,d)=>{if(own(e,avatar))drag(d);});ipcMain.on('dotty:resize-panel',(e,d)=>{if(own(e,avatar))resizePanel(d);});ipcMain.on('dotty:resize-avatar',(e,d)=>{if(own(e,avatar))resizeAvatar(d);});ipcMain.handle('dotty:sleep-now',e=>{if(!own(e,avatar))throw Error('Not allowed');return sleepNow();});ipcMain.on('dotty:close',e=>{if(own(e,avatar)){isQuitting=true;app.quit();}});
  ipcMain.handle('dotty:brain-state',e=>{if(!own(e,avatar))throw Error('Not allowed');return{presets:prefs.language==='de'?presets:englishPresets,text:prefs.brainText,theme:prefs.theme};});ipcMain.handle('dotty:save-brain',(e,v)=>{if(!own(e,avatar))throw Error('Not allowed');return saveBrain(v);});ipcMain.handle('dotty:share-brain',(e,v)=>{if(!own(e,avatar))throw Error('Not allowed');return handoffBrain(v);});ipcMain.on('dotty:voice-settings',e=>{if(own(e,avatar))voiceSettings();});
 ipcMain.handle('dotty:language',async(e,id,label)=>{
   if(!own(e,avatar)||!sameTarget()||!connected||busy||voiceActive||sending||!languageCard||
      languageCard.id!==id||id!==lastSeen||chosenCard?.id===id||languageCard.selected||
      !languageCard.labels.includes(label)||!['chat','reply','peek'].includes(panel))return false;
   chosenCard={id,label};
   const script=languageScript(prefs.url,languageCard,label);
   let clicked=false;
   try{clicked=await chat.webContents.executeJavaScript(script,true)===true;}catch{}
   if(!clicked&&chosenCard?.id===id)chosenCard.label=null;
   publish();schedulePoll(500);return clicked;
 });
 ipcMain.on('dotty:sample',(e,engine,voice,language)=>{
   if(!own(e,avatar)||panel!=='settings'||voiceActive||voicePending||!['windows','auto','nano'].includes(engine))return;
   if(localSpeaking){stopSpeech();publish();return;}
   const settings=clean({...prefs,speechEngine:engine,localVoice:voice,language});
   localRead(settings.language==='de'?'Hallo. Dies ist Test Nummer 42.':'Hello. This is test number 42.',settings);
 });
 ipcMain.handle('dotty:voices',e=>own(e,avatar)?speech.list():[]);
 ipcMain.on('dotty:toggle-auto',e=>{
   if(!own(e,avatar))return;
   prefs.autoReadAloud=!prefs.autoReadAloud;
   autoReadPending=null;
   if(!prefs.autoReadAloud)stopSpeech();
   trySave();publish();
 });
 ipcMain.on('dotty:stop-speech',e=>{
   if(!own(e,avatar))return;
   autoReadPending=null;stopSpeech();publish();
 });
 ipcMain.on('dotty:read-aloud',e=>{if(own(e,avatar))readAloud();});ipcMain.on('dotty:voice',e=>{if(own(e,avatar))openVoice();});ipcMain.on('dotty:connect',e=>{
    if(!own(e,avatar))return;
    showChat(true);
    checkReplies(true);
  });
  ipcMain.on('dotty:open-full',e=>{if(own(e,avatar))showChat();});
  ipcMain.handle('dotty:reply-image',(e,capture)=>own(e,avatar)?readReplyImage(capture===true):null);
  ipcMain.on('dotty:vision',e=>{if(own(e,avatar))openVision();});ipcMain.handle('dotty:sources',e=>{if(!own(e,captureWindow))throw Error('Not allowed');return listSources();});ipcMain.handle('dotty:select-source',(e,id)=>own(e,captureWindow)&&chooseSource(id));ipcMain.handle('dotty:capture-ready',(e,ready)=>{if(!own(e,captureWindow))throw Error('Not allowed');return readyCapture(ready);});ipcMain.handle('dotty:share-capture',(e,val)=>{if(!own(e,captureWindow))throw Error('Not allowed');return shareCapture(val);});ipcMain.on('dotty:cancel-capture',e=>{if(own(e,captureWindow)){captureWindow.close();stopVision();}});
  ipcMain.on('dotty:menu',e=>{if(own(e,avatar)){++modalDepth;++dismissEpoch;menu().popup({window:avatar,callback:()=>--modalDepth});}});ipcMain.on('dotty:external',e=>{if(own(e,avatar))external();});ipcMain.on('dotty:dismiss',e=>{if(own(e,avatar))dismissBubble();});ipcMain.on('dotty:copy-reply',e=>{if(own(e,avatar)&&replyText)clipboard.writeText(replyText);});ipcMain.on('dotty:preview',e=>{if(own(e,avatar))preview();});ipcMain.handle('dotty:save',(e,v)=>{if(!own(e,avatar))throw Error('Not allowed');return applyPrefs(v);});ipcMain.on('dotty:stop-recording',e=>{if(own(e,avatar))stopRecording();});
  ipcMain.handle('dotty:dictate',e=>{if(!own(e,avatar))throw Error('Not allowed');return dictate();});ipcMain.handle('dotty:state',e=>own(e,avatar,captureWindow)?snapshot(own(e,avatar)):null);
  ipcMain.handle('dotty:scene-raster',(e,objects,yaw,pitch)=>own(e,avatar)?require('./scene-raster.cjs').raster(objects,yaw,pitch):null);
  // Idle animation is CSS; JS publishes only when the pose changes, not at frame rate.
  schedulePoll();screen.on('display-removed',()=>{if(alive(avatar))layout();});
  if(process.argv.includes('--smoke')){avatar.webContents.once('did-finish-load',async()=>{try{const ok=await avatar.webContents.executeJavaScript("!!document.getElementById('voice-btn') && !!document.getElementById('chat-input') && typeof window.dotty.sendText==='function'");if(!ok)throw Error('Avatar unavailable');
 if(!await avatar.webContents.executeJavaScript("['reply-auto','peek-auto','reply-stop','peek-stop'].every(id=>typeof document.getElementById(id)?.onclick==='function') && typeof window.dotty.voices==='function'"))throw Error('Speech controls unavailable');
 if(process.argv.includes('--check-panels')&&!isPersonalDotUrl(prefs.url)){
   const check=async(name,expression)=>{
     setPanel(name,false);
     await new Promise(resolve=>setTimeout(resolve,250));
     if(!await avatar.webContents.executeJavaScript(expression))throw Error('Panel check failed: '+name);
   };
   if(process.argv.includes('--check-focus-motion')){
     // Wait for ready-to-show and the initial state handshake before exercising shortcuts.
     await new Promise(r=>setTimeout(r,350));setPanel('none',false);openShortcutChat();await new Promise(r=>setTimeout(r,300));
     if(!await avatar.webContents.executeJavaScript("document.activeElement.id==='chat-input'"))throw Error('Chat shortcut did not focus input: '+JSON.stringify(await avatar.webContents.executeJavaScript("({panel:document.body.dataset.panel,active:document.activeElement.id,focused:document.hasFocus()})")));
     await avatar.webContents.executeJavaScript("document.getElementById('chat-input').value='keep this draft';document.getElementById('write-btn').focus()");
     openShortcutChat();await new Promise(r=>setTimeout(r,200));
     if(panel!=='none'||await avatar.webContents.executeJavaScript("document.getElementById('chat-input').offsetWidth>0"))throw Error('Repeated shortcut did not close the chat');
     openShortcutChat();await new Promise(r=>setTimeout(r,200));
     if(!await avatar.webContents.executeJavaScript("document.activeElement.id==='chat-input'&&document.activeElement.value==='keep this draft'"))throw Error('Shortcut reopen lost focus or draft');
     await avatar.webContents.executeJavaScript("document.getElementById('chat-input').value=''");
     const work=await avatar.webContents.executeJavaScript(`(()=>{const data=s;updateUI({...data,activityMode:'working',busy:true});const prop=document.querySelector('.laptop-prop');const visible=getComputedStyle(prop).display!=='none';updateUI({...data,activityMode:'idle',busy:false});return visible&&getComputedStyle(prop).display==='none';})()`);
     if(!work)throw Error('Working laptop visibility mismatch');
     setPanel('none',false);const saved={x:prefs.x,y:prefs.y};const area=screen.getPrimaryDisplay().workArea;prefs.x=area.x+2;prefs.y=area.y+2;layout();setPanel('peek',false);await new Promise(r=>setTimeout(r,100));
     if(!hop||!await avatar.webContents.executeJavaScript("document.querySelector('.mascot-wrap').getAnimations().length>0"))throw Error('Bubble displacement hop unavailable');
     await new Promise(r=>setTimeout(r,450));prefs.x=saved.x;prefs.y=saved.y;setPanel('none',false);
     console.log('DOTTY_SMOKE repeated shortcut focus, draft, work laptop, bubble hop OK');
   }
   await check('settings',"document.getElementById('speech-test').offsetWidth>0 && document.querySelector('[name=speechEngine]').value==='auto'");
   await check('coding',"document.getElementById('local-check').offsetWidth>0 && document.getElementById('send-code').offsetWidth>0");
   if(process.argv.includes('--check-compact')){
     setPanel('none',false);requestedReply=true;showBubble('Compact sample',{id:'compact-fixture'});requestedReply=false;
     await new Promise(resolve=>setTimeout(resolve,300));
     if(panel!=='peek')throw Error('Incoming reply must start compact');
     const expected=await avatar.webContents.executeJavaScript(`(()=>{
       renderLanguages('peek',{id:'fixture',kind:'choice',labels:['Short','Detailed'],selected:null});
       const buttons=document.querySelectorAll('#peek-languages button');
       const ok=document.getElementById('peek-text').offsetWidth>0&&!document.getElementById('reply-input').offsetWidth&&buttons.length===2&&buttons[0].offsetWidth>0;
       document.getElementById('peek-text').click();return ok;
     })()`);
     await new Promise(resolve=>setTimeout(resolve,300));
     if(!expected||panel!=='reply'||!await avatar.webContents.executeJavaScript("document.getElementById('reply-input').offsetWidth>0"))throw Error('Compact expansion failed');
     console.log('DOTTY_SMOKE compact reply, choices, click-to-compose OK');
     if(process.argv.includes('--check-reply-image')){
       const icon=nativeImage.createFromPath(path.join(__dirname,'icon.png')).toDataURL();
       const visible=await avatar.webContents.executeJavaScript(`((async()=>{
         const seq=Number(s.replySequence)||0;
         replyMediaSequence=seq;replyMediaUrl=${JSON.stringify(icon)};replyMediaAutoTried=true;replyMediaLoading=false;
         renderReplyMedia({...s,replyImageAvailable:true});
         const host=document.getElementById('reply-media'),img=host.querySelector('img');
         await img.decode();if(host.hidden||img.hidden||img.naturalWidth!==128||!img.offsetWidth)return false;
         host.querySelector('button').click();if(!pngView.open)return false;
         pngView.close();renderReplyMedia({...s,replyImageAvailable:false});return host.hidden;
       })())`);
       if(!visible)throw Error('Inline reply image test failed');
       console.log('DOTTY_SMOKE inline reply image and zoom OK');
     }

   }
   const testChart=['note','```dotty-visual',JSON.stringify({v:1,type:'bar',title:'Test',bars:[['A',3],['B',8]]}),'```'].join('\n');
   await check('reply',`(()=>{
     const target=document.getElementById('reply');
     dottyProtocol.render(target,${JSON.stringify(testChart)});
     const bars=target.querySelectorAll('meter');
     return bars.length===2&&bars[1].value===8&&bars[1].offsetWidth>0;
   })()`);
   console.log('DOTTY_SMOKE local chart OK');
   if(process.argv.includes('--check-scene')){
     const report=await avatar.webContents.executeJavaScript(`(async()=>{
       const host=document.getElementById('reply');
       dottyProtocol.render(host,${JSON.stringify(englishPresets.scene3d.text)});
       const toggle=host.querySelector('figure button');
       if(!toggle||host.querySelector('canvas'))return 'expected unopened scene';
       toggle.click();
       const canvas=host.querySelector('canvas');
       if(!canvas?.offsetWidth||!canvas.offsetHeight)return 'canvas hidden';
       const waitFrame=async(c,after=0)=>{
         const deadline=Date.now()+1500;
         while(Number(c.dataset.sceneFrame||0)<=after&&Date.now()<deadline)await new Promise(r=>setTimeout(r,10));
         if(Number(c.dataset.sceneFrame||0)<=after)throw Error('scene frame timeout');
         if(c.dataset.sceneEngine!=='blood')throw Error('scene native frame missing');
       };
       await waitFrame(canvas);
       const snapshot=()=>canvas.toDataURL();
       const initial=snapshot(),controls=host.querySelectorAll('.scene-preview button');
       const pixels=canvas.getContext('2d').getImageData(75,0,285,200).data;
       let colored=0;
       for(let i=0;i<pixels.length;i+=4)if(pixels[i]!==25)colored++;
       if(controls.length!==5||colored<500)return 'controls '+controls.length+' pixels '+colored;
       for(let i=0;i<4;i++){
         let seq=Number(canvas.dataset.sceneFrame);controls[i].click();await waitFrame(canvas,seq);
         if(snapshot()===initial)return 'orbit unchanged';
         seq=Number(canvas.dataset.sceneFrame);controls[4].click();await waitFrame(canvas,seq);
         if(snapshot()!==initial)return 'reset mismatch';
       }
       toggle.click();if(canvas.isConnected||host.querySelector('canvas'))return 'canvas still mounted';
       toggle.click();
       dottyProtocol.render(host,'plain reply');
       await new Promise(r=>setTimeout(r,30));
       return !host.querySelector('canvas')&&host.textContent==='plain reply';
     })()`);
          if(report!==true)throw Error(String(report));
     console.log('DOTTY_SMOKE scene orbit, reset, close, replacement OK');
   }
   if(process.argv.includes('--check-opaque-worker')){
       const zlib=require('node:zlib'),opaque=require('./opaque-png.cjs'),imgs=require('./image-copy.cjs');
       const w=640,h=480,raw=Buffer.alloc(h*(1+w*3));
       let seed=0x12345678;
       for(let y=0;y<h;y++)for(let x=1;x<=w*3;x++){seed^=seed<<13;seed^=seed>>>17;seed^=seed<<5;raw[y*(1+w*3)+x]=seed&255;}
       const crc=b=>{let c=0xffffffff;for(const byte of b){c^=byte;for(let i=0;i<8;i++)c=(c>>>1)^((c&1)?0xedb88320:0);}return (c^0xffffffff)>>>0;};
       const chunk=(type,bytes)=>{const a=Buffer.from(type),l=Buffer.alloc(4),c=Buffer.alloc(4);l.writeUInt32BE(bytes.length);c.writeUInt32BE(crc(Buffer.concat([a,bytes])));return Buffer.concat([l,a,bytes,c]);};
       const ih=Buffer.alloc(13);ih.writeUInt32BE(w);ih.writeUInt32BE(h,4);ih[8]=8;ih[9]=2;
       const data=Buffer.concat([Buffer.from('89504e470d0a1a0a','hex'),chunk('IHDR',ih),chunk('IDAT',zlib.deflateSync(raw)),chunk('IEND',Buffer.alloc(0))]);
       const original=nativeImage.createFromBuffer(data),area={x:0,y:0,width:w,height:h};
       const chosen=await opaque.tryOpaquePng(nativeImage,data,area,original);
       if(fs.existsSync(path.join(__dirname,'dotty-opaque-worker.exe'))&&!chosen)throw Error('Native PNG worker not selected');
       const output=await imgs.convertApproved(nativeImage,data,'full','png');
       if(!nativeImage.createFromBuffer(output).toBitmap().equals(original.toBitmap())||(chosen&&!output.equals(chosen)))throw Error('Native PNG worker parity');
       console.log('DOTTY_SMOKE opaque PNG OK '+(chosen?'native parity':'reference fallback'));
     }
     if(process.argv.includes('--check-host-state')){
     const session=require('./session.cjs'),ref=require('./session-reference.cjs'),live=require('./live.cjs'),lr=require('./live-reference.cjs');
     for(const status of [{connected:true,ready:true},{connected:true,draftPresent:true},{connected:true,busy:true},{connected:false}]){
       if(session.assess(status,true,true)!==ref.assess(status,true,true)||session.assess(status,false,true)!==ref.assess(status,false,true))throw Error('Host state parity');
     }
     for(const status of [{selected:true,open:true,exact:true,ready:true},{selected:true,open:true,exact:false},{selected:false}]){
       if(JSON.stringify(live.classify(status))!==JSON.stringify(lr.classify(status)))throw Error('Diagnostic category parity');
     }
     console.log('DOTTY_SMOKE host state OK (synthetic)');
   }
   if(process.argv.includes('--check-sapi-list')){
     const native=require('./sapi-list.cjs'),ref=await speech.listSystem(),candidate=await native.listNative();
     const asKey=list=>JSON.stringify(list?.map(v=>[v.name,v.lang]));
     if(candidate!==null&&asKey(candidate)!==asKey(ref))throw Error('Native voice list not equal in test account');
     if(asKey(await speech.list())!==asKey(ref||[])||asKey(await speech.list())!==asKey(ref||[]))throw Error('Guarded voice list differs');
     console.log('DOTTY_SMOKE SAPI labels OK '+(candidate===null?'reference fallback':'native parity')+' (no playback)');
   }
   if(process.argv.includes('--check-project-preview')){
     const folder=fs.mkdtempSync(path.join(app.getPath('userData'),'patch-fixture-')),file=path.join(folder,'example.js');
     const source='let sample=1;\r\n';fs.writeFileSync(file,source);
     const raw=['```dotty-patch',JSON.stringify({v:1,file:'example.js',before:'let sample=1;',after:'let sample=2;'}),'```'].join('\n');
     const plan=await projectActions.review(folder,file,raw);
     const expected=require('./patch-preview-reference.cjs').preview(source,'example.js',{before:'let sample=1;',after:'let sample=2;'});
     if(plan.next!==expected.next||plan.diff!==expected.diff||fs.readFileSync(file,'utf8')!==source)throw Error('Patch preview regression');
     console.log('DOTTY_SMOKE project preview OK (no apply)');
   }
   if(process.argv.includes('--check-document-text')){
     const raw=['Before','```dotty-visual',JSON.stringify({v:1,type:'table',title:'Doc',columns:['Name','Value'],rows:[['A & B',-8]]}),'```','After'].join('\n');
     if(outputs.documentText(raw)!==require('./document-text-reference.cjs').documentText(raw))throw Error('Document text parity');
     const pdf=await outputs.pdf(BrowserWindow,raw);
     if(pdf.subarray(0,5).toString()!=='%PDF-'||!pdf.includes(Buffer.from('%%EOF')))throw Error('Document PDF failed');
     console.log('DOTTY_SMOKE document text/PDF OK');
   }
   if(process.argv.includes('--check-speech-text')){
     const n=require('./neural.cjs'),ref=require('./speech-text-reference.cjs'),pref={language:'de',speechEngine:'auto'};
     const text='**Hallo**. Heute testen wir die Sprachausgabe. '.repeat(30);
     if(JSON.stringify(n.segments(text))!==JSON.stringify(ref.segments(text))||
        n.eligible('Hallo!',pref)!==ref.eligible('Hallo!',pref))throw Error('Speech text parity');
     console.log('DOTTY_SMOKE speech text OK (no playback)');
   }
   if(process.argv.includes('--check-outputs')){
     if(process.argv.includes('--check-image-copy')){
       const root=fs.mkdtempSync(path.join(app.getPath('temp'),'DottyImage-'));
       const file=path.join(root,'source.png'),pixels=Buffer.alloc(64*32*4);
       for(let i=0;i<pixels.length;i+=4){
         const x=(i/4)%64;
         pixels[i+(x>=16&&x<48?2:0)]=255;pixels[i+3]=255;
       }
       const source=nativeImage.createFromBitmap(pixels,{width:64,height:32}).toPNG();
       fs.writeFileSync(file,source);
       const original={root:prefs.outputRoot,open:dialog.showOpenDialog,show:dialog.showMessageBox,reveal:shell.showItemInFolder};
       try{
         prefs.outputRoot=root;
         let saved='',responses=[],input=file;
         dialog.showOpenDialog=async()=>({filePaths:[input]});
         dialog.showMessageBox=async()=>({response:responses.shift()});
         shell.showItemInFolder=name=>{saved=name;};
         const entry=outputMenu().submenu.find(x=>/Crop or convert|Bild zuschneiden/.test(x.label));
         responses=[1,0,1];await entry.click();
         if(saved||fs.readdirSync(root).length!==1)throw Error('cancel');
         for(const [crop,format,width,height] of [[1,0,32,32],[2,1,48,27],[0,0,48,27]]){
           saved='';responses=[crop,format,0];await entry.click();
           if(!saved.endsWith(format?'.jpg':'.png'))throw Error('image export');
           const image=nativeImage.createFromBuffer(fs.readFileSync(saved));
           const buf=image.toBitmap(),mid=4*(Math.floor(height/2)*width+Math.floor(width/2));
           if(image.getSize().width!==width||image.getSize().height!==height||
             buf[mid+2]<230||buf[mid]>25||buf[crop===1?2:0]<220)throw Error('pixels');
           if(format)input=saved;
         }
         if(!fs.readFileSync(file).equals(source)||fs.readdirSync(path.join(root,'outputs')).length!==3)throw Error('original');
         if(process.argv.includes('--check-recipes')){
           const recipe=outputMenu().submenu.find(x=>/Image recipes|Bildrezepte/.test(x.label));
           responses=[0,1,0,1,0];saved='';
           await recipe.click();
           const preset=saved;
           if(!preset.endsWith('.json'))throw Error('recipe save');
           const wide=path.join(root,'wide.png');
           fs.writeFileSync(wide,nativeImage.createFromBuffer(source).resize({width:1024,height:512}).toPNG());
           const results=[],beforeRecipes=fs.readdirSync(path.join(root,'outputs'));
           for(const decision of [1,0,0]){
             const picks=[[preset],[wide,file]];
             dialog.showOpenDialog=async()=>({filePaths:picks.shift()});
             saved='';responses=[1,decision];
             await recipe.click();
             if(decision===1&&saved)throw Error('recipe cancelled');
             const folder=path.join(root,'outputs');
             const names=fs.readdirSync(folder);
             if(names.length!==3+results.length+(decision===1?0:2))throw Error('recipe count');
             if(decision===1)continue;
             if(!saved.endsWith('.jpg'))throw Error('recipe result');
             const sizes=[];
             for(const name of names.filter(n=>!beforeRecipes.includes(n)&&!results.includes(n))){
               const img=nativeImage.createFromPath(path.join(folder,name));
               const {width,height}=img.getSize();
               const pixel=img.toBitmap().subarray((width*height/2+width/2)*4);
               if(width!==height||pixel[2]<225||pixel[0]>30)throw Error('recipe pixels');
               sizes.push(width);results.push(name);
             }
             if(sizes.sort((a,b)=>a-b).join()!=='32,256')throw Error('recipe resize');
           }
           console.log('DOTTY_SMOKE recipe save, reload, cancel, pixels and repeat OK');
         }
         console.log('DOTTY_SMOKE image crop, pixels, PNG/JPEG roundtrip and cancel OK');
       }finally{
         prefs.outputRoot=original.root;dialog.showOpenDialog=original.open;
         dialog.showMessageBox=original.show;shell.showItemInFolder=original.reveal;
       }
     }
     if(process.argv.includes('--check-csv')){
       const root=fs.mkdtempSync(path.join(app.getPath('temp'),'DottyCSV-'));
       const original={replyText,root:prefs.outputRoot,show:dialog.showMessageBox,reveal:shell.showItemInFolder};
       let saved='',response=1;
       try{
         prefs.outputRoot=root;
         replyText=['```dotty-visual',JSON.stringify({v:1,title:'CSV',type:'table',
           columns:['Text','Value'],rows:[['=SUM(A1)',-8],['A & B',2]]}),'```'].join('\n');
         const entry=outputMenu().submenu.find(x=>x.label?.includes('CSV'));
         if(!entry?.enabled)throw Error('CSV menu');
         dialog.showMessageBox=async()=>({response});
         shell.showItemInFolder=file=>{saved=file;};
         await entry.click();
         if(saved||fs.readdirSync(root).length)throw Error('CSV cancel');
         response=0;await entry.click();
         if(!saved.endsWith('.csv')||!fs.readFileSync(saved).equals(require('./csv-reference.cjs').csv(replyText)))throw Error('CSV save parity');
         console.log('DOTTY_SMOKE CSV '+saved);
       }finally{
         replyText=original.replyText;prefs.outputRoot=original.root;
         dialog.showMessageBox=original.show;shell.showItemInFolder=original.reveal;
       }
     }
     if(process.argv.includes('--check-xlsx')){
       const root=fs.mkdtempSync(path.join(app.getPath('temp'),'DottySheet-'));
       const original={replyText,root:prefs.outputRoot,show:dialog.showMessageBox,reveal:shell.showItemInFolder};
       let saved='',response=1;
       try{
         prefs.outputRoot=root;
         replyText=['```dotty-visual',JSON.stringify({v:1,title:'Demo',type:'table',
           columns:['Text','Value'],rows:[['=SUM(A1)',-8],['A & B',2]]}),'```'].join('\n');
         const entry=outputMenu().submenu.find(x=>x.label?.includes('XLSX'));
         if(!entry?.enabled)throw Error('XLSX menu');
         dialog.showMessageBox=async()=>({response});
         shell.showItemInFolder=file=>{saved=file;};
         await entry.click();
         if(saved||fs.readdirSync(root).length)throw Error('XLSX cancel');
         response=0;
         await entry.click();
         if(!saved.endsWith('.xlsx')||!fs.existsSync(saved))throw Error('XLSX save');
         console.log('DOTTY_SMOKE XLSX '+saved);
       }finally{
         replyText=original.replyText;prefs.outputRoot=original.root;
         dialog.showMessageBox=original.show;shell.showItemInFolder=original.reveal;
       }
     }
     if(process.argv.includes('--check-pptx')){
       const root=fs.mkdtempSync(path.join(app.getPath('temp'),'DottySlides-'));
       const original={replyText,root:prefs.outputRoot,show:dialog.showMessageBox,reveal:shell.showItemInFolder};
       let saved='',response=1;
       try{
         prefs.outputRoot=root;
         replyText=['```dotty-slides',JSON.stringify({v:1,slides:[{title:'Research & design',points:['First result','Second result']},{title:'Next',points:['Review']}]}),'```'].join('\n');
         const entry=outputMenu().submenu.find(x=>x.label?.includes('PPTX'));
         if(!entry?.enabled)throw Error('PPTX menu');
         dialog.showMessageBox=async()=>({response});
         shell.showItemInFolder=file=>{saved=file;};
         await entry.click();
         if(saved||fs.readdirSync(root).length)throw Error('PPTX cancel');
         response=0;
         await entry.click();
         if(!saved.endsWith('.pptx')||!fs.existsSync(saved))throw Error('PPTX save');
         console.log('DOTTY_SMOKE PPTX '+saved);
       }finally{
         replyText=original.replyText;prefs.outputRoot=original.root;
         dialog.showMessageBox=original.show;shell.showItemInFolder=original.reveal;
       }
     }
     const exercise=await avatar.webContents.executeJavaScript(`(()=>{
       const root=document.getElementById('reply');
       const show=spec=>dottyProtocol.render(root,['\`\`\`dotty-visual',JSON.stringify({v:1,title:'Demo',...spec}),'\`\`\`'].join('\\n'));
       show({type:'checklist',items:['A','B']});
       root.querySelector('input').click();
       if(root.querySelector('output').textContent!=='1 / 2')return false;
       show({type:'quiz',options:['A','B'],answer:1});
       root.querySelectorAll('input')[1].click();
       if(root.querySelector('output').textContent!=='Correct')return false;
       show({type:'poll',options:['A','B']});
       root.querySelector('input').click();
       if(!root.querySelector('output').textContent.endsWith('A'))return false;
       show({type:'table',columns:['A','B'],rows:[[1,2]]});
       if(root.querySelectorAll('td').length!==2)return false;
       show({type:'calculator',op:'*',a:3,b:4});
       const input=root.querySelector('input');
       input.value='5';input.dispatchEvent(new Event('input',{bubbles:true}));
       return root.querySelector('output').textContent==='= 20';
     })()`);
     if(!exercise)throw Error('Card controls failed');
     const pdf=await outputs.pdf(BrowserWindow,'Demo <b>plain text</b>');
     if(pdf.subarray(0,5).toString()!=='%PDF-'||!pdf.includes(Buffer.from('%%EOF')))throw Error('PDF failed');
     const img=nativeImage.createFromBitmap(Buffer.alloc(1600*20*4,255),{width:1600,height:20});
     const reduced=nativeImage.createFromBuffer(outputs.pngCopy(nativeImage,img.toPNG())).getSize();
     if(reduced.width!==1280||reduced.height!==16)throw Error('PNG failed');
     console.log('DOTTY_SMOKE five cards, PDF bytes',pdf.length,'PNG',reduced.width,reduced.height);
   }
   if(process.argv.includes('--check-extras')){
     const temp=fs.mkdtempSync(path.join(app.getPath('temp'),'dotty-qa-'));
     const board=require('./pins.cjs').createBoard(temp,require('electron').safeStorage);
     const sentinel='synthetic pin '+crypto.randomUUID();
     await board.add(sentinel);
     if(fs.readFileSync(path.join(temp,'dotty-pins-v1.bin')).includes(sentinel)||
       (await board.list())[0]!==sentinel)throw Error('Pin protection failed');
     await board.remove(0,sentinel);
     const png=path.join(temp,'sample.png');
     fs.writeFileSync(png,nativeImage.createFromBitmap(Buffer.alloc(128*128*4,255),{width:128,height:128}).toPNG(),{flag:'wx'});
     const stat=fs.statSync(png);
     attachments=[{id:'fixture',path:png,name:'sample.png',size:stat.size,mtime:stat.mtimeMs}];
     await check('reply',`((async()=>{
       if(await api.pngPreview('wrong')!==null)return false;
       const button=document.querySelector('#reply-attachments button');
       if(!button||button.textContent!=='PNG')return false;
       await button.onclick();await pngImage.decode();
       const ok=pngView.open&&pngImage.naturalWidth===128;
       pngView.close();return ok;
     })())`);
     attachments=[];publish();fs.unlinkSync(png);fs.rmdirSync(temp);
     const film=['```dotty-film',JSON.stringify({v:1,title:'Demo',duration:2,
       tracks:[{label:'Test',shape:'circle',keys:[[0,0,0],[2,100,100]]}]}),'```'].join('\n');
     await check('reply',`((async()=>{
       const target=document.getElementById('reply');
       const input=document.getElementById('reply-input');
       target.textContent='selected sample';
       const selection=window.getSelection();selection.selectAllChildren(target);
       s.preferences.selectionHelp='E';input.value='existing';
       if(explainSelection('E')||input.value!=='existing')return false;
       input.value='';selection.selectAllChildren(target);
       if(!explainSelection('E')||!input.value.includes('selected sample'))return false;
       input.value='';selection.removeAllRanges();
       dottyProtocol.render(target,${JSON.stringify(film)});
       const btn=target.querySelector('button'),slider=target.querySelector('input');
       if(!btn||!slider)return false;
       slider.value='1';slider.dispatchEvent(new Event('input'));btn.click();
       await new Promise(r=>setTimeout(r,180));btn.click();
       return slider.valueAsNumber>1&&btn.textContent==='Play';
     })())`);
     const frameURL=await avatar.webContents.executeJavaScript("document.querySelector('.panel-body:not([hidden]) .local-film canvas')?.toDataURL('image/png')");
     const frameCopy=outputs.pngCopy(nativeImage,Buffer.from(frameURL.slice(22),'base64'));
     if(nativeImage.createFromBuffer(frameCopy).getSize().width!==560)throw Error('Frame export failed');
     console.log('DOTTY_SMOKE encrypted pins, attachment preview, selection guard and film OK');
   }
   if(process.argv.includes('--check-local-runner')){
     const testDir=fs.mkdtempSync(path.join(app.getPath('temp'),'dotty-isolated-'));
     const testFile=path.join(testDir,'demo.js');
     try{
       fs.writeFileSync(testFile,'process.exit(55)',{flag:'wx'});
       const result=await projectActions.runCheck(testDir,testFile,
         info=>info.file===testFile&&info.exe===process.execPath&&info.args.join(' ')==='--max-old-space-size=64 --check -',
         new AbortController().signal);
       if(result?.exitCode!==0)throw Error('Local runner failed');
       console.log('DOTTY_SMOKE local runner exit',result.exitCode);
       const ts=path.join(testDir,'test.ts');
       fs.writeFileSync(ts,'const n: number = 1;process.exit(55);',{flag:'wx'});
       try{
         const parsed=await projectActions.runCheck(testDir,ts,
           info=>info.file===ts&&info.args.at(-1)==='ts',new AbortController().signal);
         if(parsed?.exitCode!==0)throw Error('TypeScript worker failed');
         console.log('DOTTY_SMOKE TypeScript parser OK');
       }finally{fs.unlinkSync(ts);}
     }finally{fs.unlinkSync(testFile);fs.rmdirSync(testDir);}
   }
   if(process.argv.includes('--check-nano')){
     await check('settings',`(()=>{
       const fields=document.getElementById('settings-form').elements;
       fields.language.value='de';fields.speechEngine.value='nano';
       document.getElementById('speech-test').click();return true;
     })()`);
     for(let i=0;i<45&&(!lastVoice||localSpeaking);i++)await new Promise(resolve=>setTimeout(resolve,150));
     if(localSpeaking||lastVoice!=='Nano DE · Anna')throw Error('Nano playback failed');
     console.log('DOTTY_SMOKE Nano DE sample completed');
   }
   await check('chat',`(()=>{
     const input=document.getElementById('chat-input');
     input.value='local fixture';
     renderLanguages('chat',{id:'fixture',labels:['Deutsch','English'],selected:null});
     const buttons=document.querySelectorAll('#chat-languages button');
     const ok=buttons.length===2&&buttons[0].offsetWidth>0&&buttons[1].tabIndex===0&&input.value==='local fixture'
       &&buttons[0].getBoundingClientRect().bottom<=input.getBoundingClientRect().top;
     input.value='';
     return ok;
   })()`);
   for(const mode of ['chat','reply']){
     await check(mode,`(()=>{
       const input=document.getElementById('${mode}-input');
       input.value='draft ';input.focus();input.setSelectionRange(6,6);
       return document.activeElement===input;
     })()`);
     await avatar.webContents.insertText('test');
     if(!await avatar.webContents.executeJavaScript(`(()=>{
       const input=document.getElementById('${mode}-input');
       const ok=input.value==='draft test'&&!document.getElementById('send-${mode}').disabled;
       input.value='';return ok;
     })()`))throw Error('Composition failed: '+mode);
   }
   if(fixtureSpeech){
     for(const mode of ['chat','reply']){
       await check(mode,`(()=>{
         const input=document.getElementById('${mode}-input');
         input.value='draft suffix';input.focus();input.setSelectionRange(6,6);
         document.getElementById('${mode}-dictate').click();
         return true;
       })()`);
       const inserted=await avatar.webContents.executeJavaScript(`(async()=>{
         const input=document.getElementById('${mode}-input');
         for(let n=0;n<100;n++){
           await new Promise(r=>setTimeout(r,60));
           if(!document.getElementById('${mode}-dictate').hasAttribute('aria-busy'))break;
         }
         const result=input.value==='draft Guten Morgen wie geht es dir suffix';
         input.value='';return result;
       })()`);
       if(!inserted)throw Error('Offline German dictation failed in '+mode);
       console.log('DOTTY_SMOKE German speech inserted into '+mode);
     }
   }
   console.log('DOTTY_SMOKE coding, text insertion, settings and language buttons OK');
 }
 console.log('DOTTY_SMOKE avatar & isolated preload OK',core.dotty_pose(0,5200,0));isQuitting=true;app.quit();}catch(e){console.error(e);app.exit(1);}});setTimeout(()=>{console.error('DOTTY_SMOKE timeout');app.exit(1);},fixtureSpeech?30000:12000).unref();}
  else if(isPersonalDotUrl(prefs.url))createChat();
 });app.on('second-instance',()=>{if(alive(avatar)){avatar.showInactive();setPanel('chat');}});app.on('will-quit',()=>{stopChord?.();globalShortcut.unregisterAll();});app.on('before-quit',()=>{projectJob?.abort();stopSpeech();isQuitting=true;clearInterval(updateTimer);clearTimeout(pollTimer);clearTimeout(observerSignalTimer);clearTimeout(hideTimer);clearTimeout(fadeTimer);clearTimeout(captureTimer);clearTimeout(saveTimer);trySave();});
}
