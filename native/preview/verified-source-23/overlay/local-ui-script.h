#pragma once
inline constexpr wchar_t local_ui_bootstrap[]=LR"DOTTYLOCAL('use strict';
// Fixed local UI facade. Injected only into the isolated local UI WebView by
// app host. No API allowing arbitrary eval, browser navigation, files or host objects.
(()=>{
 const owner='DOTTY_LOCAL_OWNER_PLACEHOLDER';
 const generation=1234567890;
 if(window.top!==window||location.href!=='https://dotty-ui.invalid/avatar.html'||!window.chrome?.webview)return;
 let sequence=0,listener=null,mediaKey=null,statePanel=null,stateSequence=0;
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
  statePanel=typeof data?.panel==="string"?data.panel:null;stateSequence=Number.isSafeInteger(data?.replySequence)&&data.replySequence>0?data.replySequence:0;
  const next=data&&data.replyImageAvailable===true&&['reply','peek'].includes(data.panel)&&
   Number.isSafeInteger(data.replySequence)&&data.replySequence>0?data.replySequence:null;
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
 function attachmentState(data){
  attachmentLocale=data?.preferences?.language==='de'?'de':'en';
  if(data?.attachmentRe)DOTTYLOCAL"
LR"DOTTYLOCAL(ady===true)setAttachments(data.attachmentRevision,data.attachments,true);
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
  if(pending.size>=16||sequence>=0xffffffff)return Promise.resolve({ok:false,message:'Local bridge unavailable'});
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
  if(m.kind==='state'&&m.data&&typeof m.data==='object'){mediaState(m.data);listener?.(attachmentState(m.data));return;}
  if(m.kind!=='reply'||!Number.isInteger(m.id))return;
  const p=pending.get(m.id);if(!p)return;pending.delete(m.id);clearTimeout(p.timer);if(p.op==='state'&&m.result&&typeof m.result==='object'){mediaState(m.result);p.resolve(attachmentState(m.result));return;}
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
  const clamp=x=>Math.max(-1000,Math.min(1000,x));
  if(!geometry||geometry.op!==op)geometry={op,x:0,y:0};
  geometry.x=clamp(geometry.x+d.x);geometry.y=clamp(geometry.y+d.y);
  if(!geometryBusy&&!geometryTimer)geometryTimer=setTimeout(flushGeometry,16);
 }
 let draftPresent=false,draftTimer=0;
 function publishDraft(){
  draftTimer=0;
  const now=['chat-input','reply-input','code-input'].some(id=>!!document.getElementById(id)?.value?.length);
  if(now!==dra)DOTTYLOCAL"
LR"DOTTYLOCAL(ftPresent){draftPresent=now;request('draft-status',{present:now});}
 }
 document.addEventListener('input',()=>{if(!draftTimer)draftTimer=setTimeout(publishDraft,50);},true);
 const api=Object.freeze({
  state:()=>request('state'),onState:fn=>{if(typeof fn==='function')listener=fn;},
  panel:name=>{request('panel',{name});},onReplyPreview:noop,onListening:noop,panelActivity:()=>{if(['chat','peek','reply','history','brain','coding','settings'].includes(statePanel))request('panel-activity',{panel:statePanel});},markRead:()=>{if(stateSequence&&['peek','reply'].includes(statePanel))request('mark-read',{panel:statePanel,sequence:stateSequence});},fitBubble:data=>{if(data&&data.panel===statePanel&&data.replySequence===stateSequence&&['peek','reply'].includes(statePanel))request('fit-notice',{panel:statePanel,sequence:stateSequence});},
  sendText:(text,mode='chat')=>mode==='chat'&&attachmentList.length?Promise.resolve({ok:false,submitted:false,message:attachmentLocale==='de'?'AnhÃƒÆ’Ã‚Â¤nge kÃƒÆ’Ã‚Â¶nnen noch nicht gesendet werden. ÃƒÆ’Ã¢â‚¬â€œffne den vollstÃƒÆ’Ã‚Â¤ndigen Chat.':'Attachments cannot be sent here yet. Open the full chat.'}):typeof text==='string'&&text.length<=8000&&['chat','coding','coding-work'].includes(mode)?request(mode==='chat'?'send':'coding-send',{text,mode}):deny(),
  language:(id,label)=>typeof id==='string'&&typeof label==='string'?request('choice',{id,label}).then(r=>r===true):Promise.resolve(false),
  save:prefs=>prefs&&typeof prefs==='object'?request('save',{prefs}).then(requireOk):deny(),
  openFullChat:()=>{request('official');},connectDot:()=>{request('connect-official');},
  sceneRaster:nil,replyImage:capture=>mediaKey===null?Promise.resolve(null):request('reply_image',{capture:capture===true}).then(imageUrl),pngPreview:id=>attached(id)?request('attach-preview',{id}):Promise.resolve(null),dictate:()=>request('dictate'),stopRecording:noop,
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
 Object.defineProperty(window,'dotty',{value:api,writable:false,configurable:false,enumerable:false});
})();

)DOTTYLOCAL";
