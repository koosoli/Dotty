'use strict';
const appSource=require('node:path').resolve(process.env.DOTTY_NATIVE_APP_DIR||require('node:path').join(__dirname,'../../../app'));

const test=require('node:test');
const assert=require('node:assert/strict');
const vm=require('node:vm');
const {replyObserverScript,removeReplyObserverScript,dotStatusScript}=require(require('node:path').join(appSource,'dot-bridge.cjs'));
const url='https://chatgpt.com/dots/0123456789abcdef~abcdef01234567';
const nonce='aabbccddeeff001122334455';
function fixture({target=url,rootVisible=true}={}){
  const logs=[],observers=[],timers=new Map(),listeners=new Map(),reads=[];
  let timerId=0;
  class El{
    constructor(tag,attrs={},text=''){this.nodeType=1;this.tagName=tag.toUpperCase();this.attrs=attrs;this._text=text;this.children=[];this.parentElement=null;this.disabled=false;this.readOnly=false;this.hidden=false;}
    get classList(){return{contains:x=>(this.attrs.class||'').split(' ').includes(x)};}
    get textContent(){reads.push(this.attrs.name||this.tagName);return this._text;}
    set textContent(v){this._text=v;}
    get innerText(){return this.textContent;}
    getAttribute(k){return this.attrs[k]??null;}
    hasAttribute(k){return k in this.attrs;}
    getClientRects(){return this.hidden?[]:[{}];}
    append(e){e.parentElement=this;this.children.push(e);return e;}
    matches(q){return q.split(',').some(s=>{
      if(s==='[hidden]')return this.hidden;
      if(s==='[aria-hidden=true]')return this.attrs['aria-hidden']==='true';
      if(s==='main.thread-pane')return this.tagName==='MAIN'&&this.classList.contains('thread-pane');
      if(s==='article.message-row[data-message-id]')return this.tagName==='ARTICLE'&&this.classList.contains('message-row')&&!!this.attrs['data-message-id'];
      if(s==='article.message-row')return this.tagName==='ARTICLE'&&this.classList.contains('message-row');
      if(s==='.message-text')return this.classList.contains('message-text');
      if(s==='[role=button]')return this.attrs.role==='button';
      if(s==='button')return this.tagName==='BUTTON';
      if(s==='textarea')return this.tagName==='TEXTAREA';
      return false;
    });}
    closest(q){for(let n=this;n;n=n.parentElement)if(n.matches(q))return n;return null;}
    querySelectorAll(q){return this.children.flatMap(n=>[...(n.matches(q)?[n]:[]),...n.querySelectorAll(q)]);}
    querySelector(q){return this.querySelectorAll(q)[0]??null;}
  }
  const doc=new El('document'),body=doc.append(new El('body')),root=body.append(new El('main',{class:'thread-pane'}));
  root.hidden=!rootVisible;
  const row=(id,self,text)=>{
    const a=root.append(new El('article',{class:'message-row'+(self?' self':''),'data-message-id':id}));
    const t=a.append(new El('div',{class:'message-text',name:id},text));
    return {a,t};
  };
  const old=row('old',false,'Secret historical text'),user=row('user',true,'User private request'),reply=row('reply',false,'Current private reply');
  const unrelated=root.append(new El('div',{class:'animation'}));
  const form=root.append(new El('form'));const editor=form.append(new El('textarea'));editor.value='';
  form.append(new El('button',{'aria-label':'Send message'}));
  doc.body=body;doc.contains=e=>e===root&&rootVisible;
  class MutationObserver{
    constructor(cb){this.cb=cb;this.disconnected=false;observers.push(this);}
    observe(el,opts){}
    disconnect(){this.disconnected=true;}
  }
  const ctx=vm.createContext({document:doc,location:{href:target},URL,MutationObserver,console:{debug:m=>logs.push(m)},
    getComputedStyle:()=>({display:'block',visibility:'visible'}),setTimeout:cb=>{timers.set(++timerId,cb);return timerId;},clearTimeout:id=>timers.delete(id),
    addEventListener:(k,cb)=>listeners.set(k,cb),removeEventListener:(k,cb)=>{if(listeners.get(k)===cb)listeners.delete(k);}});
  ctx.window=ctx;
  function flush(){for(const [id,cb] of [...timers]){timers.delete(id);cb();}}
  function change(target,type='characterData',addedNodes=[],removedNodes=[]){const o=observers.at(-1);if(o&&!o.disconnected)o.cb([{target,type,addedNodes,removedNodes}]);}
  return {ctx,logs,observers,timers,reads,listeners,root,reply,user,old,unrelated,row,change,flush,evaluate:s=>vm.runInContext(s,ctx),
    button:name=>body.append(new El('button',{'aria-label':name}))};
}
test('verified target, invalid nonce and hidden/mismatched pages fail closed',()=>{
  for(const opts of [{target:'https://chatgpt.com/c/abc'},{rootVisible:false},{target:'https://chatgpt.com/dots/other-id'}]){
    const f=fixture(opts);assert.equal(f.evaluate(replyObserverScript(url,nonce)).ok,false);assert.equal(f.observers.length,0);
  }
  const f=fixture();assert.equal(f.evaluate(replyObserverScript(url,'not safe!')).ok,false);assert.equal(f.observers.length,0);
});
test('observer has no initial output, ignores unrelated changes and coalesces streaming updates',()=>{
  const f=fixture();assert.equal(f.evaluate(replyObserverScript(url,nonce)).ok,true);
  assert.deepEqual(f.logs,[]);
  f.change(f.unrelated,'attributes');assert.equal(f.timers.size,0);
  f.reply.t.textContent='Private first chunk';f.change(f.reply.t);
  f.reply.t.textContent='Secret second chunk';f.change(f.reply.t);assert.equal(f.timers.size,1);
  f.flush();assert.deepEqual(f.logs,['[DOTTY_EVENT:'+nonce+']']);
  f.change(f.reply.t);f.flush();assert.equal(f.logs.length,1);
  assert.equal(f.reads.includes('old'),false);
});
test('new user/message rows trigger marker and observer never emits text',()=>{
  const f=fixture();f.evaluate(replyObserverScript(url,nonce));
  const newUser=f.row('new-user',true,'very sensitive filename');
  f.change(f.root,'childList',[newUser.a]);f.flush();
  assert.deepEqual(f.logs,['[DOTTY_EVENT:'+nonce+']']);
  const newReply=f.row('new-reply',false,'another private answer');
  f.change(f.root,'childList',[newReply.a]);f.flush();
  assert.deepEqual(f.logs,Array(2).fill('[DOTTY_EVENT:'+nonce+']'));
});
test('same installation idempotent; replacement and exact nonce cleanup disconnect observers',()=>{
  const f=fixture();f.evaluate(replyObserverScript(url,nonce));
  assert.equal(f.evaluate(replyObserverScript(url,nonce)).reason,'already-installed');assert.equal(f.observers.length,1);
  const nonce2='112233445566778899aabbcc';
  f.evaluate(replyObserverScript(url,nonce2));assert.equal(f.observers.length,2);assert.equal(f.observers[0].disconnected,true);
  assert.equal(f.evaluate(removeReplyObserverScript(nonce)),false);
  assert.equal(f.evaluate(removeReplyObserverScript(nonce2)),true);assert.equal(f.observers[1].disconnected,true);
  assert.equal(f.listeners.size,0);
});
test('route change before the scheduled marker suppresses signal and disconnects',()=>{
  const f=fixture();f.evaluate(replyObserverScript(url,nonce));
  f.reply.t.textContent='new answer';f.change(f.reply.t);
  f.ctx.location.href='https://chatgpt.com/c/ordinary';f.flush();
  assert.deepEqual(f.logs,[]);assert.equal(f.observers[0].disconnected,true);assert.equal(f.timers.size,0);
});
test('status reads just the latest user and nonempty assistant, call state is conservative',async()=>{
  const f=fixture();const blank=f.row('blank',false,'');
  let s=await f.evaluate(dotStatusScript);
  assert.equal(s.latestAssistant.id,'reply');assert.equal(s.latestUser.id,'user');assert.equal(s.callActive,null);assert.equal(f.reads.includes('old'),false);
  const start=f.button('Anruf starten');s=await f.evaluate(dotStatusScript);assert.equal(s.callActive,false);
  const end=f.button('Auflegen');s=await f.evaluate(dotStatusScript);assert.equal(s.callActive,null);
  start.hidden=true;s=await f.evaluate(dotStatusScript);assert.equal(s.callActive,true);
  end.hidden=true;s=await f.evaluate(dotStatusScript);assert.equal(s.callActive,null);
});
test('native observer context gate consumes exact harmless signal from live-shaped DOM fixture',()=>{
 const {spawnSync}=require('node:child_process'),path=require('node:path');
 const run=message=>spawnSync(path.join(process.env.DOTTY_NATIVE_FIXTURE_DIR||path.join(__dirname,'..'),'transport-fixture.exe'),['observer'],{input:JSON.stringify(message),encoding:'utf8',windowsHide:true});
 const f=fixture();f.evaluate(replyObserverScript(url,nonce));f.reply.t.textContent='Synthetic change';f.change(f.reply.t);f.flush();
 assert.equal(f.logs.length,1);const r=run(f.logs[0]);assert.equal(r.status,0);assert.equal(r.stdout,'reread-only');
 assert.notEqual(run(f.logs[0]+' action').status,0);
 assert.notEqual(run('Synthetic change').status,0);
});
