'use strict';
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
 const api=Object.freeze({
  state:()=>request('state'),onState:fn=>{if(typeof fn==='function')listener=fn;},
  panel:name=>{request('panel',{name});},onReplyPreview:noop,onListening:noop,panelActivity:noop,markRead:noop,fitBubble:noop,
  sendText:(text,mode='chat')=>typeof text==='string'&&text.length<=8000&&mode==='chat'?request('send',{text,mode}):deny(),
  language:(id,label)=>typeof id==='string'&&typeof label==='string'?request('choice',{id,label}):Promise.resolve(false),
  save:prefs=>prefs&&typeof prefs==='object'?request('save',{prefs}):deny(),
  openFullChat:()=>{request('official');},connectDot:()=>{request('official');},
  sceneRaster:nil,replyImage:nil,pngPreview:nil,dictate:deny,stopRecording:noop,localCheck:deny,cancelLocal:noop,
  chooseFolder:nil,chooseAttachments:()=>Promise.resolve([]),removeAttachment:()=>Promise.resolve([]),
  brainState:()=>Promise.resolve({presets:{},text:''}),saveBrain:deny,shareBrain:deny,
  voice:noop,voiceSettings:noop,sampleSpeech:noop,voices:()=>Promise.resolve([]),stopSpeech:noop,toggleAuto:noop,readAloud:noop,
  vision:noop,dismiss:noop,closeApp:noop,sleepNow:deny,drag:noop,resizePanel:noop,resizeAvatar:noop,
  sources:()=>Promise.resolve([]),selectSource:deny,captureReady:deny,shareCapture:deny,cancelCapture:noop,
  menu:noop,copyReply:noop,preview:noop,external:noop
 });
 Object.defineProperty(window,'dotty',{value:api,writable:false,configurable:false,enumerable:false});
})();
