#pragma once
inline constexpr wchar_t local_ui_bootstrap[]=LR"DOTTYLOCAL('use strict';
// Fixed local UI facade. Injected only into the isolated local UI WebView by
// app host. No API allowing arbitrary eval, browser navigation, files or host objects.
(()=>{
 const owner='DOTTY_LOCAL_OWNER_PLACEHOLDER';
 const generation=1234567890;
 if(window.top!==window||location.href!=='https://dotty-ui.invalid/avatar.html'||!window.chrome?.webview)return;
 let sequence=0,listener=null,mediaKey=null,statePanel=null,stateSequence=0,retireEditableSeen=false;
 let attachmentRevision=0,attachmentReady=false,attachmentList=[],attachmentPreviewUrl=null,attachmentLocale='en';
 const pending=new Map(),web=window.chrome.webview;
 function imageUrl(value){
  const prefix='data:image/png;base64,';
  if(typeof value!=='string'||!value.startsWith(prefix)||value.length>8000000||
    value.length-prefix.length<60||(value.length-prefix.length)%4!==0)return null;
  try{
   const header=atob(value.slice(prefix.length,prefix.length+44));
   if(header.length!==33||header.slice(0,16)!==String.fromCharCode(137,80,78,71,13,10,26,10,0,0,0,13,73,72,68,82))return null;
   const n=i=>header.charCodeAt(i)*16777216+header.charCodeAt(i+1)*65536+header.charCodeAt(i+2)*256+header.charCodeAt(i+3);
   const w=n(16),h=n(20);return w>0&&h>0&&w<=1280&&h<=1280?value:null;
  }catch{return null;}
 }
 function mediaState(data){
  statePanel=typeof data?.panel==="string"?data.panel:null;if(["settings","brain","coding"].includes(statePanel))retireEditableSeen=true;stateSequence=Number.isSafeInteger(data?.replySequence)&&data.replySequence>0?data.replySequence:0;
  const rev=Number(data?.replyRevision);
  const next=data&&data.replyImageAvailable===true&&['reply','peek'].includes(data.panel)&&
   Number.isSafeInteger(data.replySequence)&&data.replySequence>0?(Number.isSafeInteger(rev)&&rev>0?data.replySequence+':'+rev:data.replySequence):null;
  if(mediaKey===next)return;
  // Invalidate prior reply-image presentation if a modal still holds its URL.
  // Existing attachment-preview modal is not affected unless its exact URL
  // matches the old rendered reply-image src. No new file or capture action.
  const oldUrl=document.querySelector('#reply-media img')?.getAttribute('src');
  const preview=document.getElementById('png-image'),dialog=document.getElementById('png-view');
  if(oldUrl&&preview?.getAttribute('src')===oldUrl){if(dialog?.open)dialog.close();preview.removeAttribute('src');}
  mediaKey=next;
  for(const [id,p] of pending)if(p.op==='reply_image'){
   pending.delete(id);clearTimeout(p.timer);p.resolve(null);
  }
 }
 function fileId(id){return typeof id==='string'&&/^[1-9][0-9]{0,19}$/.test(id)&& (id.length<20||id<='18446744073709551615');}
 function checkedAttachments(rows){
  if(!Array.isArray(rows)||rows.length>20)return null;const seen=new Set(),out=[];
  for(const f of rows){if(!f||typeof f!=='object'||Object.keys(f).length!==3||!fileId(f.id)||seen.has(f.id)||typeof f.name!=='string'||!f.name.trim()||f.name.length>255||/[\\/\u0000-\u001f\u007f\u202a-\u202e\u2066-\u2069]/u.test(f.name)||!Number.isSafeInteger(f.size)||f.size<0||f.size>536870912)return null;seen.add(f.id);out.push({id:f.id,name:f.name,size:f.size});}return out;
 }
 function invalidateAttachmentMedia(){
  const preview=document.getElementById('png-image'),dialog=document.getElementById('png-view');
  if(attachmentPreviewUrl&&preview?.getAttribute('src')===attachmentPreviewUrl){if(dialog?.open)dialog.close();preview.removeAttribute('src');}
  attachmentPreviewUrl=null;
  for(const [id,p] of pending)if(p.op==='attach-preview'){pending.delete(id);clearTimeout(p.timer);p.resolve(null);}
 }
 function setAttachments(revision,rows,ready){
  if(!Number.isSafeInteger(revision)||revision<1||revision>0xffffffff)return false;
  const list=checkedAttachments(rows);if(!list||revision<attachmentRevision)return false;
  if(revision===attachmentRevision){if(attachmentReady!==ready||JSON.stringify(list)!==JSON.stringify(attachmentList))return false;return true;}
  invalidateAttachmentMedia();attachmentRevision=revision;attachmentList=list;attachmentReady=ready;return true;
 }
 function attachme)DOTTYLOCAL"
LR"DOTTYLOCAL(ntState(data){
  attachmentLocale=data?.preferences?.language==='de'?'de':'en';
  if(data?.attachmentReady===true)setAttachments(data.attachmentRevision,data.attachments,true);
  else if(Number.isSafeInteger(data?.attachmentRevision))setAttachments(data.attachmentRevision,[],false);
  else if(attachmentRevision===0){attachmentList=[];attachmentReady=false;}
  return {...data,attachments:attachmentList.map(f=>({...f})),attachmentRevision,attachmentReady};
 }
 function attachmentReply(value){
  requireOk(value);if(!attachmentReady||!value||value.ok!==true||!setAttachments(value.revision,value.attachments,true))return attachmentList.map(f=>({...f}));
  return attachmentList.map(f=>({...f}));
 }
 function attached(id){return attachmentReady&&fileId(id)&&attachmentList.some(f=>f.id===id);}
 function request(op,args={}){
  const low=['panel-activity','fit-notice','mark-read','draft-status'].includes(op);const limit=low?12:op==='panel'?16:14;
  if(pending.size>=limit||sequence>=0xffffffff)return Promise.resolve({ok:false,message:'Local bridge unavailable'});
  return new Promise(resolve=>{
   const id=++sequence, message={v:1,owner,generation,id,op,args};
   const wire=JSON.stringify(message);
   if(wire.length>32768){resolve({ok:false,message:'Local request too large'});return;}
   const timer=setTimeout(()=>{if(pending.delete(id))resolve({ok:false,message:'Local request timed out'});},20000);
   pending.set(id,{resolve,timer,op,key:mediaKey,attachmentKey:attachmentRevision,attachmentId:args.id});
   try{web.postMessage(wire);}catch{clearTimeout(timer);pending.delete(id);resolve({ok:false,message:'Local bridge unavailable'});}
  });
 }
 web.addEventListener('message',e=>{
  const m=e.data;if(!m||m.v!==1||m.owner!==owner||m.generation!==generation)return;
  if(m.kind==='state'&&m.data&&typeof m.data==='object'){mediaState(m.data);listener?.(attachmentState(m.data));if(['chat','reply','coding','peek','history','brain','settings'].includes(statePanel))scheduleDraft(50);return;}
  if(m.kind!=='reply'||!Number.isInteger(m.id))return;
  const p=pending.get(m.id);if(!p)return;pending.delete(m.id);clearTimeout(p.timer);if(p.op==='state'&&m.result&&typeof m.result==='object'){mediaState(m.result);p.resolve(attachmentState(m.result));if(['chat','reply','coding','peek','history','brain','settings'].includes(statePanel))scheduleDraft(50);return;}
  if(p.op==='attach-preview'){const url=p.attachmentKey===attachmentRevision&&attached(p.attachmentId)?imageUrl(m.result):null;if(url)attachmentPreviewUrl=url;p.resolve(url);return;}
  p.resolve(p.op==='reply_image'?(p.key!==null&&p.key===mediaKey?imageUrl(m.result):null):m.result);
 });
 const noop=()=>{},nil=()=>Promise.resolve(null),deny=()=>Promise.resolve({ok:false,message:'Not available in native synthetic fixture'});
 const requireOk=r=>{if(r?.ok===false)throw Error(r.message||'Not available in native synthetic fixture');return r;};
 function showDenied(op,args={}){
  return request(op,args).then(r=>{
   if(r?.ok===false&&typeof r.message==='string'){
    // Reuse the original visible feedback node. Never present fixture
    // denial as a Dot reply, never assign HTML or execute response text.
    const map={chat:'chat-feedback',reply:'reply-feedback',brain:'brain-feedback',coding:'coding-feedback',settings:'settings-feedback'};
    const id=map[document.body?.dataset.panel];const node=id?document.getElementById(id):null;if(node)node.textContent=r.message;
   }
   return r;
  });
 }
  // Coalesce local geometry only; never queue unlimited pointer events.
 let geometry=null,geometryBusy=false,geometryTimer=0;
 function flushGeometry(){
  geometryTimer=0;if(geometryBusy||!geometry)return;
  const g=geometry;geometry=null;geometryBusy=true;
  request(g.op,{x:g.x,y:g.y}).finally(()=>{geometryBusy=false;if(geometry&&!geometryTimer)geometryTimer=setTimeout(flushGeometry,16);});
 }
 function geometryRequest(op,d){
  if(!d||!Number.isInteger(d.x)||!Number.isInteger(d.y))return;
  const clamp=x=>Math.max)DOTTYLOCAL"
LR"DOTTYLOCAL((-1000,Math.min(1000,x));
  if(!geometry||geometry.op!==op)geometry={op,x:0,y:0};
  geometry.x=clamp(geometry.x+d.x);geometry.y=clamp(geometry.y+d.y);
  if(!geometryBusy&&!geometryTimer)geometryTimer=setTimeout(flushGeometry,16);
 }
 let draftPresent=false,draftTimer=0,draftPending=false;
 function draftNow(){return ['chat-input','reply-input','code-input'].some(id=>!!document.getElementById(id)?.value?.length);}
 function scheduleDraft(delay=50){
  if(draftTimer)clearTimeout(draftTimer);
  draftTimer=setTimeout(publishDraft,delay);
 }
 function publishDraft(){
  draftTimer=0;if(draftPending)return;
  const now=draftNow();if(now===draftPresent)return;
  draftPending=true;
  request('draft-status',{present:now}).then(r=>{if(r?.ok===true)draftPresent=now;}).finally(()=>{
   draftPending=false;
   // If the user typed/cleared while status was in-flight, report only
   // latest actual state. A denied unchanged status waits for next input
   // or visible local state instead of spinning retries.
   if(draftNow()!==now)scheduleDraft(0);
  });
 }
 function sendWithDraft(op,args){return request(op,args).finally(()=>scheduleDraft(0));}
 document.addEventListener('input',()=>scheduleDraft(50),true);
 // Actual original mini-chat/reply send only. Capture is not a request:
 // direct native admission independently checks its own actual owned pointer/
 // accelerator, current source geometry, owner/generation and exact message.
 // Never grant choice/coding/attachments or infer intent from submit alone.
 let manualTicket=null,settingsTicket=null;
 function currentManualPanel(){
  const p=document.body?.dataset.panel;
  return (p==='chat'||p==='reply')&&p===statePanel?p:null;
 }
 function visibleControl(node){return !!node&&!node.disabled&&node.getClientRects().length>0;}
 function ticket(kind,p,input,extra={}){
  const text=input.value.trim();
  if(!text||text.length>8000||attachmentList.length||!visibleControl(input))return;
  const t={kind,p,text,issued:performance.now(),...extra};
  manualTicket=t;
  // Actual original form submit/keydown calls send synchronously in this
  // event turn. Timeout is after the default click->submit action, not a
  // microtask that might run between event listener/default-action.
  setTimeout(()=>{if(manualTicket===t)manualTicket=null;},0);
 }
 function physicalClick(e){
  if(e.isTrusted!==true||e.button!==0||!Number.isInteger(e.detail)||e.detail<1)return null;
  const dpr=window.devicePixelRatio,cx=e.clientX,cy=e.clientY;
  if(!Number.isFinite(dpr)||dpr<.5||dpr>8||!Number.isFinite(cx)||!Number.isFinite(cy)||cx<0||cy<0||cx>=window.innerWidth||cy>=window.innerHeight)return null;
  const x=Math.round(cx*dpr),y=Math.round(cy*dpr);
  return Number.isInteger(x)&&Number.isInteger(y)&&x>=0&&y>=0&&x<=16384&&y<=16384?{x,y}:null;
 }
 function settingsSnapshot(form){
  const values=Object.create(null);
  for(const el of form.elements){
   if(!el.name||el.dataset.nativeSettingsUnavailable==='true')continue;
   if(typeof el.name!=='string'||el.name.length>64||Object.hasOwn(values,el.name))return null;
   const v=el.type==='checkbox'?el.checked:['range','number'].includes(el.type)||el.name==='captureMax'?Number(el.value):el.value;
   if(typeof v!=='boolean'&&!(typeof v==='number'&&Number.isFinite(v))&&!(typeof v==='string'&&v.length<=8000))return null;
   values[el.name]=v;if(Object.keys(values).length>64)return null;
  }return values;
 }
 function captureSettings(e){
  if(statePanel!=='settings'||document.body?.dataset.panel!=='settings')return;
  const coords=physicalClick(e),form=document.getElementById('settings-form');
  const button=form?.querySelector('button[type="submit"][data-i18n="save"]');
  if(!coords||!form||!visibleControl(button)||button.form!==form||button.type!=='submit'||e.target?.closest?.('button[type="submit"]')!==button)return;
  const values=settingsSnapshot(form);if(!values)return;
  const t={values,issued:performance.now(),...coords};settingsTicket=t;
  setTimeout(()=>{if(settingsTicket===t)s)DOTTYLOCAL"
LR"DOTTYLOCAL(ettingsTicket=null;},0);
 }
 function manualSettingsArgs(prefs){
  const t=settingsTicket;settingsTicket=null;manualTicket=null;
  const args={prefs};
  if(!t||statePanel!=='settings'||document.body?.dataset.panel!=='settings'||!prefs||typeof prefs!=='object')return args;
  const keys=Object.keys(prefs),old=Object.keys(t.values),age=performance.now()-t.issued;
  if(!Number.isFinite(age)||age<0||age>300||keys.length!==old.length||!keys.every(k=>Object.hasOwn(t.values,k)&&Object.is(t.values[k],prefs[k])))return args;
  // This is intent metadata only. Native independently applies ONLY verified
  // appearance fields; changing protected settings cannot be authorized here.
  return {...args,manual:'click',panel:'settings',x:t.x,y:t.y};
 }
 document.addEventListener('click',e=>{
  manualTicket=null;settingsTicket=null;
  if(statePanel==='settings'){captureSettings(e);return;}
  const p=currentManualPanel();
  // Keyboard-generated click detail=0 is not a pointer admission (host
  // may still require ordinary approval). Exact textarea Enter is below.
  if(!p||e.isTrusted!==true||e.button!==0||!Number.isInteger(e.detail)||e.detail<1)return;
  const form=document.getElementById(p+'-form'),button=document.getElementById('send-'+p),input=document.getElementById(p+'-input');
  if(!form||!visibleControl(button)||!input||button.form!==form||input.form!==form||button.type!=='submit'||e.target?.closest?.('button[type="submit"]')!==button)return;
  const coords=physicalClick(e);if(!coords)return;ticket('click',p,input,coords);
 },true);
 document.addEventListener('keydown',e=>{
  manualTicket=null;settingsTicket=null;
  const p=currentManualPanel();
  if(!p||e.isTrusted!==true||e.key!=='Enter'||e.shiftKey||e.isComposing||e.repeat)return;
  const input=document.getElementById(p+'-input'),form=document.getElementById(p+'-form');
  if(!form||!input||e.target!==input||input.form!==form||document.activeElement!==input)return;
  ticket('enter',p,input);
 },true);
 function manualSendArgs(text,mode){
  const t=manualTicket;manualTicket=null;settingsTicket=null;
  const args={text,mode};
  if(!t||mode!=='chat'||attachmentList.length||t.p!==currentManualPanel()||t.text!==text)return args;
  const age=performance.now()-t.issued;
  if(!Number.isFinite(age)||age<0||age>300)return args;
  return t.kind==='click'?{...args,manual:t.kind,panel:t.p,x:t.x,y:t.y}:{...args,manual:t.kind,panel:t.p};
 }
 // Explicit history/ordinary choice pointer intent, never permission alone.
 let receiveIntentTicket=null;
 document.addEventListener('click',e=>{
  receiveIntentTicket=null;
  const panel=document.body?.dataset.panel;
  if(panel!==statePanel||!['chat','reply','peek'].includes(panel))return;
  const coords=physicalClick(e);if(!coords)return;
  const sequence=Number(document.body.dataset.replySequence),revision=Number(document.body.dataset.replyRevision);
  if(!Number.isSafeInteger(sequence)||sequence<0||sequence>4294967295||!Number.isSafeInteger(revision)||revision<1||revision>=9007199254740991)return;
  const button=e.target?.closest?.('button');if(!visibleControl(button))return;
  const history=panel!=='peek'&&button===document.getElementById(panel+'-history');
  const bar=document.getElementById(panel+'-languages');
  const choice=!history&&bar&&!bar.hidden&&button.parentElement===bar;
  if(!history&&!choice)return;
  const label=choice?button.textContent:'';
  if(choice&&(!label||label.length>160))return;
  const t={kind:history?'history':'choice',panel,sequence,revision,label,issued:performance.now(),...coords};
  receiveIntentTicket=t;setTimeout(()=>{if(receiveIntentTicket===t)receiveIntentTicket=null;},0);
 },true);
 function receiveIntentArgs(kind,args){
  const t=receiveIntentTicket;receiveIntentTicket=null;
  if(!t||t.kind!==kind||t.panel!==statePanel||t.panel!==document.body?.dataset.panel||
     t.sequence!==Number(document.body.dataset.replySequence)||t.revision!==Number(document.body.dataset.replyRevision)||
     (kind==='choice'&&t.label!==args.lab)DOTTYLOCAL"
LR"DOTTYLOCAL(el))return args;
  const age=performance.now()-t.issued;if(!Number.isFinite(age)||age<0||age>300)return args;
  return {...args,intent:'click',panel:t.panel,x:t.x,y:t.y,sequence:t.sequence,revision:t.revision};
 }

// Optional stronger source proof for local chat-open focus.
// Merge in local-ui-bridge.js before api, after physicalClick helper or use
// this independent pointer helper. Original body dragHandler calls panel()
// on pointerup (NOT click), so capture phase must precede that callback.
// The source ticket is not physical focus or any other authority by itself.
let openFocusTicket=null;
function focusOpenPanel(){
 const p=document.body?.dataset.panel;
 return ['none','chat','reply','peek'].includes(p)&&p===statePanel?p:null;
}
document.addEventListener('pointerup',e=>{
 openFocusTicket=null;
 const p=focusOpenPanel();
 if(!p||e.isTrusted!==true||e.button!==0||!e.isPrimary)return;
 const body=document.getElementById('mascot'),write=document.getElementById('write-btn');
 const target=e.target,control=target===body||body?.contains(target)?body:target===write||write?.contains(target)?write:null;
 if(!control||control.disabled||!control.getClientRects().length)return;
 const dpr=window.devicePixelRatio,cx=e.clientX,cy=e.clientY;
 if(!Number.isFinite(dpr)||dpr<.5||dpr>8||!Number.isFinite(cx)||!Number.isFinite(cy)||cx<0||cy<0||cx>=window.innerWidth||cy>=window.innerHeight)return;
 const x=Math.round(cx*dpr),y=Math.round(cy*dpr);
 if(!Number.isInteger(x)||!Number.isInteger(y)||x<0||y<0||x>16384||y>16384)return;
 const t={p,x,y,issued:performance.now()};
 openFocusTicket=t;setTimeout(()=>{if(openFocusTicket===t)openFocusTicket=null;},0);
},true);
function manualOpenArgs(name){
 const t=openFocusTicket;openFocusTicket=null;
 const out={name};
 if(!t||name!=='chat'||t.p!==focusOpenPanel())return out;
 const age=performance.now()-t.issued;
 if(!Number.isFinite(age)||age<0||age>300)return out;
 return {...out,focus:'click',x:t.x,y:t.y};
}

 const localNotices=new Set();
 function noticeOnce(op,args){if(localNotices.has(op))return;localNotices.add(op);request(op,args).finally(()=>localNotices.delete(op));}
 let sceneBusy=false;
 function sceneRaster(objects,yaw,pitch){
  // Preserve exactly the legacy Math trig/hypot inputs to Blood, not a second
  // C++ floating-point implementation. Only a fixed numeric array crosses IPC.
  const shapes=['cube','sphere','cylinder'];
  if(!['reply','peek'].includes(document.body?.dataset.panel)||sceneBusy||!Array.isArray(objects)||objects.length<1||objects.length>4||!Number.isFinite(yaw)||!Number.isFinite(pitch)||Math.abs(pitch)>1.35||!objects.every(o=>o&&shapes.includes(o.shape)&&Array.isArray(o.at)&&o.at.length===3&&o.at.every(x=>Number.isFinite(x)&&Math.abs(x)<=3)&&Number.isFinite(o.size)&&o.size>=.5&&o.size<=3))return Promise.resolve(null);
  const extent=Math.max(...objects.map(o=>Math.hypot(...o.at)+o.size*.87));
  const params=[Math.sin(yaw),Math.cos(yaw),Math.sin(pitch),Math.cos(pitch),2.12*extent/200,...objects.flatMap(o=>[shapes.indexOf(o.shape),...o.at,o.size/2])];
  sceneBusy=true;return request('scene-raster',{params}).then(value=>{
   if(typeof value!=='string'||value.length!==384000||!/^[A-Za-z0-9+/]+$/.test(value))return null;
   try{const bytes=atob(value);if(bytes.length!==288000)return null;const out=new Uint8Array(bytes.length);for(let i=0;i<bytes.length;i++)out[i]=bytes.charCodeAt(i);return out;}catch{return null;}
  }).finally(()=>{sceneBusy=false;});
 }
 const api=Object.freeze({
  state:()=>request('state'),onState:fn=>{if(typeof fn==='function')listener=fn;},
  panel:name=>{request('panel',name==='history'?receiveIntentArgs('history',{name}):manualOpenArgs(name));},onReplyPreview:noop,onListening:noop,panelActivity:()=>{if(['chat','peek','reply','history','brain','coding','settings'].includes(statePanel))noticeOnce('panel-activity',{panel:statePanel});},markRead:()=>{if(stateSequence&&['peek','reply'].includes(statePanel))noticeOnce('mark-read',{panel:statePanel,sequen)DOTTYLOCAL"
LR"DOTTYLOCAL(ce:stateSequence});},fitBubble:data=>{if(data&&data.panel===statePanel&&data.replySequence===stateSequence&&['peek','reply'].includes(statePanel))noticeOnce('fit-notice',{panel:statePanel,sequence:stateSequence});},
  sendText:(text,mode='chat')=>mode==='chat'&&attachmentList.length?Promise.resolve({ok:false,submitted:false,message:attachmentLocale==='de'?'Anh\u00e4nge k\u00f6nnen noch nicht gesendet werden. \u00d6ffne den vollst\u00e4ndigen Chat.':'Attachments cannot be sent here yet. Open the full chat.'}):typeof text==='string'&&text.length<=8000&&['chat','coding','coding-work'].includes(mode)?sendWithDraft(mode==='chat'?'send':'coding-send',mode==='chat'?manualSendArgs(text,mode):{text,mode}):deny(),
  language:(id,label)=>typeof id==='string'&&typeof label==='string'?request('choice',receiveIntentArgs('choice',{id,label})).then(r=>r===true):Promise.resolve(false),
  save:prefs=>prefs&&typeof prefs==='object'?request('save',manualSettingsArgs(prefs)).then(requireOk):deny(),
  openFullChat:()=>{request('official');},connectDot:()=>{request('connect-official');},
  sceneRaster,replyImage:capture=>mediaKey===null?Promise.resolve(null):request('reply_image',{capture:capture===true}).then(imageUrl),pngPreview:id=>attached(id)?request('attach-preview',{id}):Promise.resolve(null),dictate:()=>request('dictate'),stopRecording:noop,
  localCheck:action=>request('local-check',{action}),cancelLocal:()=>{showDenied('cancel-local');},
  chooseFolder:()=>request('project-folder').then(requireOk),chooseAttachments:()=>attachmentReady?request('attach-choose').then(attachmentReply):showDenied('unsupported-file').then(()=>attachmentList.map(f=>({...f}))),removeAttachment:id=>attached(id)?request('attach-remove',{id}).then(attachmentReply):Promise.resolve(attachmentList.map(f=>({...f}))),
  brainState:()=>request('brain-state').then(requireOk),saveBrain:text=>request('brain-save',{text}).then(requireOk),
  shareBrain:text=>request('brain-share',{text}),
  voice:()=>{showDenied('voice');},voiceSettings:()=>{showDenied('voice-settings');},
  sampleSpeech:(engine,voice,language)=>{showDenied('sample-voice',{engine,voice,language});},
  voices:()=>request('voices'),stopSpeech:noop,toggleAuto:()=>{showDenied('auto-read');},readAloud:()=>{showDenied('read-aloud');},
  vision:()=>{showDenied('vision');},dismiss:()=>{request("dismiss-reply");},closeApp:()=>{request('close-native');},sleepNow:deny,drag:d=>geometryRequest("drag",d),resizePanel:d=>geometryRequest("resize-panel",d),resizeAvatar:d=>geometryRequest("resize-avatar",d),
  sources:()=>Promise.resolve([]),selectSource:deny,captureReady:deny,shareCapture:deny,cancelCapture:noop,
  menu:()=>{showDenied('service-menu');},copyReply:noop,preview:noop,external:noop
 });
 // Fixed local-only read probe. Never returns draft text, forms, account,
 // paths, images, IDs or arbitrary DOM. Unknown/edited advanced panels retain.
 function retirementProbe(){try{
  const appliedSequence=Number(document.body?.dataset.replySequence),appliedRevision=Number(document.body?.dataset.replyRevision);
  const clean=statePanel==='none'&&document.body?.dataset.panel==='none'&&!retireEditableSeen&&!draftNow()&&!draftPresent&&!draftPending&&!draftTimer&&pending.size===0&&!geometry&&!geometryBusy&&!geometryTimer&&!manualTicket&&!settingsTicket&&!receiveIntentTicket&&!openFocusTicket&&localNotices.size===0&&!sceneBusy&&!attachmentList.length&&!attachmentPreviewUrl&&!mediaKey&&!document.hasFocus()&&!document.querySelector('.mascot-wrap:hover,dialog[open]')&&!Array.from(document.querySelectorAll('audio,video')).some(e=>!e.paused)&&Number.isSafeInteger(appliedSequence)&&appliedSequence>=0&&Number.isSafeInteger(appliedRevision)&&appliedRevision>=0;
  return {clean:!!clean,request:sequence,sequence:Number.isSafeInteger(appliedSequence)?appliedSequence:-1,revision:Number.isSafeInteger(appliedRevision)?appliedRevision:-1};
 }catch{return {clean:false,request:sequence,sequence:-1,revision:-1};}}
 Object.defineProperty(window,'__dottyLocalRetirement',{value:retirementProbe,writable:false,configurable:false,enumerable:false});
 Object.defineProperty(window,'dotty',{value:api,writable:false,configurable:false,enumerable:false});
})();


'use strict';
// Add only to the closed local UI facade on the app-owned origin. Never on
// the official WebView. Host validates current owner/session/layout/epoch.
(()=>{
 if(window.top!==window||location.href!=='https://dotty-ui.invalid/avatar.html'||!window.chrome?.webview)return;
 let held=null;
 const scaleOf=p=>Math.max(.5,Math.min(1.5,(Number(p.size)||75)/100));
 function valid(epoch,x,y){return Number.isSafeInteger(epoch)&&epoch>0&&Number.isFinite(x)&&Number.isFinite(y)&&x<=0&&y<=0&&x>=-8192&&y>=-8192&&(x!==0||y!==0);}
 function clear(epoch){if(!Number.isSafeInteger(epoch)||epoch<=0)return false;if(!held)return true;if(held.epoch!==epoch)return false;const h=held;held=null;if(activeHop===h.a){h.a.cancel();if(activeHop===h.a){activeHop=null;h.node.style.zIndex='';}}return activeHop!==h.a&&h.a.playState==='idle';}
 function proof(epoch){
  const h=held;if(!h||h.epoch!==epoch||activeHop!==h.a||s?.preferences?.animations===false||matchMedia('(prefers-reduced-motion: reduce)').matches||panel==='none'||lastHop!==h.previous||scaleOf(s.preferences)!==h.scale)return null;
  try{const a=h.a,m=new DOMMatrixReadOnly(getComputed)DOTTYLOCAL"
LR"DOTTYLOCAL(Style(h.node).transform);const t=Number(a.currentTime);
   return {epoch:h.epoch,previous:h.previous,paused:a.playState==='paused',time:t,x:m.m41,y:m.m42,identity:m.is2D&&Math.abs(m.a-1)<.0001&&Math.abs(m.d-1)<.0001&&Math.abs(m.b)<.0001&&Math.abs(m.c)<.0001};
  }catch{return null;}
 }
 function exact(p,h){return !!p&&p.epoch===h.epoch&&p.previous===h.previous&&p.paused&&p.time===0&&p.identity&&Math.abs(p.x-h.x/h.scale)<.02&&Math.abs(p.y-h.y/h.scale)<.02;}
 function prepare(epoch,x,y){
  if(!valid(epoch,x,y)||held||typeof animateHop!=='function'||typeof lastHop!=='number'||epoch<=lastHop||!s?.preferences||panel==='none'||s.preferences.animations===false||matchMedia('(prefers-reduced-motion: reduce)').matches)return false;
  const node=document.querySelector('.mascot-wrap');if(!node||Object.hasOwn(node,'animate'))return false;
  let a=null;const previous=lastHop;
  // Reuse the exact original animateHop keyframes/options/finish callback.
  // Do not call Element.animate (which would play). Temporarily intercept
  // just this local node and return a created, paused, zero-time WAAPI object.
  try{
   Object.defineProperty(node,'animate',{configurable:true,value(frames,options){
    if(this!==node||a)throw Error('unexpected animation');
    a=new Animation(new KeyframeEffect(node,frames,options),document.timeline);a.currentTime=0;a.pause();return a;
   }});
   try{animateHop({kind:'move',epoch,x,y},s.preferences);}finally{delete node.animate;}
   if(!a||activeHop!==a||lastHop!==epoch)throw Error('source did not hold');
   lastHop=previous;held={epoch,x,y,previous,scale:scaleOf(s.preferences),a,node};return true;
  }catch{if(Object.hasOwn(node,'animate'))delete node.animate;if(a)a.cancel();if(lastHop===epoch)lastHop=previous;held=null;return false;}
 }
 function release(epoch){
  const h=held;if(!h||h.epoch!==epoch||!exact(proof(epoch),h))return false;
  // Owner alone calls after exact source held proof and accepted visible
  // presentation. Start the very same object, then publish normal epoch.
  try{h.a.play();lastHop=epoch;held=null;return true;}catch{return false;}
 }
 Object.defineProperty(window,'__dottyLayoutHop',{value:Object.freeze({prepare,proof,release,clear}),writable:false,enumerable:false,configurable:false});
})();)DOTTYLOCAL";
