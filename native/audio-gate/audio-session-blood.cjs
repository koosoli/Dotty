'use strict';
const {encode,waveValid,renderFrame}=require('./render-worker.cjs');
const {createGate}=require('./audio-gate.cjs');
const MAX_PCM=2097152, MAX_TEXT=512;
const int=(n)=>Number.isSafeInteger(n)&&n>=0;
function selectVoice(voices,language,preferred){
  if(!Array.isArray(voices)||voices.length>128||voices.some(v=>!v||typeof v.name!=='string'||typeof v.lang!=='string'))return null;
  const explicit=voices.find(v=>v.name===preferred);
  if(explicit)return explicit;
  const score=v=>/\b(hd|natural|neural)\b/i.test(v.name)?2:/desktop/i.test(v.name)?0:1;
  for(const lang of [language,'en']){
    const matches=voices.filter(v=>v.lang.toLowerCase().split('-')[0]===lang);
    if(matches.length)return matches.sort((a,b)=>score(b)-score(a))[0];
  }
  return null;
}
// Trusted host owns current route/text/reply/gesture and verified local voices.
// Renderer and sink injected; no default physical implementation. No automatic fallback/replay.
function createPlayback({context,listVoices,isVerifiedLocal,render,sink,clock=Date.now,
  maxPCM=MAX_PCM,renderTimeout=5000,sessionTimeout=15000,drainTimeout=1000}){
  if(![context,listVoices,isVerifiedLocal,render].every(x=>typeof x==='function')||!sink||typeof sink.play!=='function'||
    !Number.isInteger(maxPCM)||maxPCM<2||maxPCM>MAX_PCM||maxPCM%2||![renderTimeout,sessionTimeout,drainTimeout].every(x=>Number.isInteger(x)&&x>0&&x<=120000))throw Error('invalid adapter');
  const gate=createGate();let active=null;
  const result=(reason)=>({reason});
  const validState=(s)=>s&&s.selected===true&&typeof s.route==='string'&&s.route.length>0&&int(s.routeEpoch)&&int(s.replySequence)&&
    typeof s.replyId==='string'&&s.replyId.length>0&&typeof s.text==='string'&&s.text.length>0&&s.ready===true&&
    s.busy===false&&s.callActive===false&&s.demo===false&&s.hint===false&&s.quitting===false&&
    ['de','en'].includes(s.language)&&typeof s.preferred==='string'&&int(s.settingsRevision);
  function fresh(s,session){
    return validState(s)&&s.route===session.route&&s.routeEpoch===session.routeEpoch&&s.replyId===session.replyId&&
      s.replySequence===session.replySequence&&s.settingsRevision===session.settingsRevision&&s.text===session.text&&
      (session.mode!=='auto'||s.autoReadAloud===true);
  }
  function same(session){return active===session&&gate.current(session.generation,Boolean(fresh(context(),session)),!session.control.signal.aborted);}
  function stop(reason='cancel'){
    gate.next();
    const old=active;
    if(old){old.reason??=reason;old.control.abort();}
    return old?.done||Promise.resolve(result(reason));
  }
  function admit(s,req){
    if(!validState(s)||!req||!['auto','manual'].includes(req.mode)||req.routeEpoch!==s.routeEpoch||
      req.replySequence!==s.replySequence||req.replyId!==s.replyId)return 'stale';
    const auto=req.mode==='auto'&&s.autoReadAloud===true&&s.autoPending===true&&Number.isFinite(s.readyAt)&&s.readyAt<=clock();
    const manual=req.mode==='manual'&&int(req.gesture)&&req.gesture===s.gesture;
    return gate.admit(s.routeEpoch,s.replySequence,manual?req.gesture:0,req.mode==='auto'?0:1,1|(auto?2:0)|(manual?4:0));
  }
  async function waitDrain(old){
    if(!old)return true;
    let timer;try{return await Promise.race([old.done.then(()=>true,()=>true),new Promise(resolve=>{timer=setTimeout(()=>resolve(false),drainTimeout);})]);}
    finally{clearTimeout(timer);}
  }
  async function read(req){
    const s={...context()},invalid=admit(s,req);
    if(invalid)return result(invalid); // Blood consumes synchronously even on failure
    const old=active;
    if(req.mode==='manual'&&old&&old.replyId===s.replyId&&old.routeEpoch===s.routeEpoch&&!old.control.signal.aborted){
      stop();return result((await waitDrain(old))?'cancel':'blocked');
    }
    // Snapshot one selected message and settings; no silent truncation/normalisation/segmentation.
    // Nano and official paths are not replaced; DE Auto still needs established routing proof.
    if(!['windows','auto'].includes(s.engine)||s.engine==='auto'&&s.language==='de'&&s.windowsFallbackAuthorized!==true||
       s.text.length>MAX_TEXT)return result('unsupported');
    const epoch=gate.next();if(!epoch)return result('blocked');
    if(old){old.reason??='superseded';old.control.abort();}
    if(!(await waitDrain(old)))return result('blocked');
    if(!gate.activate(epoch,Boolean(fresh(context(),{...s,mode:req.mode}))))return result('stale');
    const session={route:s.route,routeEpoch:s.routeEpoch,replyId:s.replyId,replySequence:s.replySequence,
      settingsRevision:s.settingsRevision,text:s.text,mode:req.mode,generation:epoch,control:new AbortController(),reason:null,done:null};
    active=session;
    const signal=session.control.signal;
    let finish;
    session.done=new Promise(resolve=>{finish=resolve;});
    const timer=setTimeout(()=>{session.reason??='timeout';session.control.abort();},sessionTimeout);
    let wave=null, outcome='engine';
    try{
      const voices=await listVoices(signal);
      if(!same(session)){outcome=session.reason||'stale';return result(outcome);}
      const selected=selectVoice(voices,s.language,s.preferred);
      if(!selected||isVerifiedLocal(selected)!==true){outcome='unsupported';return result(outcome);}
      // Exact session selected voice, immutable copy, no later re-rank/fallback.
      const voice=Object.freeze({name:selected.name,lang:selected.lang});
      let frame;
      try{frame=encode({label:voice.name,locale:voice.lang,text:s.text,rate:0,volume:100,maxPCM});}
      catch{outcome='unsupported';return result(outcome);}
      let rendered;
      try{
        if(!gate.advance(epoch,2,Boolean(fresh(context(),session)),!signal.aborted)){outcome=session.reason||'stale';return result(outcome);}
        rendered=await render(frame,{signal,timeout:renderTimeout});
      }finally{frame.fill(0);}
      wave=rendered?.data;
      if(!same(session)){outcome=session.reason||'stale';return result(outcome);}
      if(rendered?.reason!=='ok'||!Buffer.isBuffer(wave)||!waveValid(wave,maxPCM)){outcome=rendered?.reason==='timeout'?'timeout':'engine';return result(outcome);}
      // Recheck generation immediately before the sink. Adapter must honor AbortSignal
      // and resolve only after stopping/releasing any held buffer/stream.
      if(!same(session)){outcome=session.reason||'stale';return result(outcome);}
      if(!gate.advance(epoch,3,Boolean(fresh(context(),session)),!signal.aborted)){outcome=session.reason||'stale';return result(outcome);}
      const status=await sink.play({sessionId:epoch,pcm:Object.freeze({format:'s16le',channels:1,rate:22050,
          bytes:wave.subarray(46)}),signal});
      outcome=!same(session)?session.reason||'stale':status==='complete'?'ok':'sink-error';
      return result(outcome);
    }catch{outcome=session.reason||(signal.aborted?'cancel':'engine');return result(outcome);}
    finally{
      clearTimeout(timer);
      if(Buffer.isBuffer(wave))wave.fill(0);
      gate.finish(epoch);
      if(active===session)active=null;
      finish(result(outcome)); // true drain only after sink/renderer settled
    }
  }
  // Trusted host calls on any route/focus/consent/call/settings/reply change,
  // and at shutdown. A missing notification is not allowed in production.
  function contextChanged(){if(active&&!fresh(context(),active))return stop('stale');return Promise.resolve(result('ok'));}
  return Object.freeze({read,stop,contextChanged,pending:()=>Boolean(active)});
}
function createNullSink({delay=0}={}){
 let active=0,attempts=0,completed=0,aborted=0,maxActive=0;
 return {
  async play({pcm,signal}){
   if(signal.aborted)return 'cancel';
   if(!pcm||pcm.format!=='s16le'||pcm.channels!==1||pcm.rate!==22050||!Buffer.isBuffer(pcm.bytes)||pcm.bytes.length<2||pcm.bytes.length>MAX_PCM||pcm.bytes.length%2)throw Error('invalid PCM');
   attempts++;active++;maxActive=Math.max(maxActive,active);
   try{
    await new Promise(resolve=>{let timer;const finish=()=>{clearTimeout(timer);signal.removeEventListener('abort',finish);resolve();};signal.addEventListener('abort',finish,{once:true});timer=setTimeout(finish,delay);if(signal.aborted)finish();});
    if(signal.aborted){aborted++;return 'cancel';}
    completed++;return 'complete';
   }finally{active--;}
  },
  counters:()=>({attempts,completed,aborted,active,maxActive})
 };
}
module.exports={selectVoice,createPlayback,createNullSink,renderFrame};
