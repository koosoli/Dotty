#pragma once
inline constexpr wchar_t local_ui_bootstrap[]=LR"DOTTYLOCAL('use strict';
// Fixed local UI facade. Injected only into the isolated local UI WebView by
// app host. No API allowing arbitrary eval, browser navigation, files or host objects.
(()=>{
 const owner='DOTTY_LOCAL_OWNER_PLACEHOLDER';
 const generation=1234567890;
 if(window.top!==window||location.href!=='https://dotty-ui.invalid/avatar.html'||!window.chrome?.webview)return;
 let sequence=0,listener=null;
 const pending=new Map(),web=window.chrome.webview;
 function request(op,args={}){
  if(pending.size>=16||sequence>=0xffffffff)return Promise.resolve({ok:false,message:'Local bridge unavailable'});
  return new Promise(resolve=>{
   const id=++sequence, message={v:1,owner,generation,id,op,args};
   const wire=JSON.stringify(message);
   if(wire.length>32768){resolve({ok:false,message:'Local request too large'});return;}
   const timer=setTimeout(()=>{if(pending.delete(id))resolve({ok:false,message:'Local request timed out'});},20000);
   pending.set(id,{resolve,timer});
   try{web.postMessage(wire);}catch{clearTimeout(timer);pending.delete(id);resolve({ok:false,message:'Local bridge unavailable'});}
  });
 }
 web.addEventListener('message',e=>{
  const m=e.data;if(!m||m.v!==1||m.owner!==owner||m.generation!==generation)return;
  if(m.kind==='state'&&m.data&&typeof m.data==='object'){listener?.(m.data);return;}
  if(m.kind!=='reply'||!Number.isInteger(m.id))return;
  const p=pending.get(m.id);if(!p)return;pending.delete(m.id);clearTimeout(p.timer);p.resolve(m.result);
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
 const api=Object.freeze({
  state:()=>request('state'),onState:fn=>{if(typeof fn==='function')listener=fn;},
  panel:name=>{request('panel',{name});},onReplyPreview:noop,onListening:noop,panelActivity:noop,markRead:noop,fitBubble:noop,
  sendText:(text,mode='chat')=>typeof text==='string'&&text.length<=8000&&['chat','coding','coding-work'].includes(mode)?request(mode==='chat'?'send':'coding-send',{text,mode}):deny(),
  language:(id,label)=>typeof id==='string'&&typeof label==='string'?request('choice',{id,label}):Promise.resolve(false),
  save:prefs=>prefs&&typeof prefs==='object'?request('save',{prefs}):deny(),
  openFullChat:()=>{request('official');},connectDot:()=>{request('official');},
  sceneRaster:nil,replyImage:nil,pngPreview:nil,dictate:()=>request('dictate'),stopRecording:noop,
  localCheck:action=>request('local-check',{action}),cancelLocal:()=>{showDenied('cancel-local');},
  chooseFolder:()=>request('project-folder').then(requireOk),chooseAttachments:()=>Promise.resolve([]),removeAttachment:()=>Promise.resolve([]),
  brainState:()=>request('brain-state'),saveBrain:text=>request('brain-save',{text}).then(requireOk),
  shareBrain:text=>request('brain-share',{text}),
  voice:()=>{showDenied('voice');},voiceSettings:()=>{showDenied('voice-settings');},
  sampleSpeech:(engine,voice,language)=>{showDenied('sample-voice',{engine,voice,language});},
  voices:()=>request('voices'),stopSpeech:noop,toggleAuto:()=>{showDenied('auto-read');},readAloud:()=>{showDenied('read-aloud');},
  vision:()=>{showDenied('vision');},dismiss:noop,closeApp:noop,sleepNow:deny,drag:noop,resizePanel:noop,resizeAvatar:noop,
  sources:()=>Promise.resolve([]),selectSource:deny)DOTTYLOCAL"
LR"DOTTYLOCAL(,captureReady:deny,shareCapture:deny,cancelCapture:noop,
  menu:noop,copyReply:noop,preview:noop,external:noop
 });
 Object.defineProperty(window,'dotty',{value:api,writable:false,configurable:false,enumerable:false});
})();

)DOTTYLOCAL";
