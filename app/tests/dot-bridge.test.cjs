'use strict';
const test=require('node:test');
const assert=require('node:assert/strict');
const vm=require('node:vm');
const {isPersonalDotUrl,personalDotId,sendMessageScript,dotStatusScript,dotStatusScriptFor}=require('../dot-bridge.cjs');

const good='https://chatgpt.com/dots/0123456789abcdef~abcdef01234567';
function fixture({url=good,draft='',ambiguousEditor=false,ambiguousButton=false,stop=false,conditionalSend=false,confirm=true,contenteditable=false,visibleRoot=true,scrollUp=false,ambiguousScroll=false,pending=false,workingStatus=false}={}){
  const events=[];
  class El {
    constructor(tag,attrs={},text=''){this.tagName=tag.toUpperCase();this.attrs=attrs;this.textContent=text;this.innerText=text;this.parentElement=null;this.children=[];this.hidden=false;this.disabled=false;this.readOnly=false;this.classList={contains:name=>(attrs.class||'').split(' ').includes(name)};}
    getAttribute(key){return this.attrs[key]??null;}
    hasAttribute(key){return key in this.attrs;}
    getClientRects(){return this.hidden?[]:[{}];}
    closest(selector){
      for(let node=this;node;node=node.parentElement){
        if(selector==='form'&&node.tagName==='FORM')return node;
        if(selector==='article.message-row'&&node.tagName==='ARTICLE'&&node.classList.contains('message-row'))return node;
        if(selector.includes('[hidden]')&&(node.hidden||node.attrs['aria-hidden']==='true'))return node;
      }
      return null;
    }
    matches(selector){
      if(selector==='main.thread-pane')return this.tagName==='MAIN'&&this.classList.contains('thread-pane');
      if(selector==='textarea,[contenteditable=true]')return this.tagName==='TEXTAREA'||this.attrs.contenteditable==='true';
      if(selector==='button,[role=button]')return this.tagName==='BUTTON'||this.attrs.role==='button';
      if(selector==='article.message-row[data-message-id]')return this.tagName==='ARTICLE'&&this.classList.contains('message-row')&&!!this.attrs['data-message-id'];
      if(selector==='.message-text')return this.classList.contains('message-text');
      if(selector.startsWith('[role=status]'))return this.attrs.role==='status';
      return false;
    }
    querySelectorAll(selector){
      let all=[]; for(const node of this.children){if(node.matches(selector))all.push(node);all.push(...node.querySelectorAll(selector));} return all;
    }
    querySelector(selector){return this.querySelectorAll(selector)[0]??null;}
    append(node){this.children.push(node);node.parentElement=this;return node;}
    focus(){events.push('focus');}
    dispatchEvent(event){events.push(event.type);if(event.type==='input'){button.disabled=false; if(conditionalSend&&!form.children.includes(button))form.append(button);}}
    click(){events.push('click');if(confirm){row('posted','self message-row',contenteditable?editor.textContent:editor.value);if(contenteditable){editor.textContent='';editor.innerText='';}else editor.value='';}}
  }
  class TextArea extends El {
    constructor(value){super('textarea');this._value=value;}
    get value(){return this._value;}
    set value(v){this._value=v;}
  }
  const doc=new El('document'),body=doc.append(new El('body')),root=body.append(new El('main',{class:'thread-pane'})),form=root.append(new El('form'));
  root.hidden=!visibleRoot;
  doc.body=body;doc.contains=node=>node===root&&visibleRoot;
  const editor=contenteditable?form.append(new El('div',{contenteditable:'true'},draft)):form.append(new TextArea(draft));
  const button=new El('button',{'aria-label':'Nachricht senden'});button.disabled=true;
  if(!conditionalSend)form.append(button);
  if(ambiguousEditor)form.append(new TextArea(''));
  if(ambiguousButton)form.append(new El('button',{'aria-label':'Send message'}));
  if(stop)root.append(new El('button',{'aria-label':'Stop generating'}));
  function row(id,cls,value){
    const article=root.append(new El('article',{class:cls,'data-message-id':id}));
    article.append(new El('span',{class:'message-text'},value));
  }
  row('old-user','self message-row','Private previous request');
  row('old-assistant','message-row','Visible answer');
  if(pending)row('new-user','self message-row','Pending request');
  if(workingStatus)root.append(new El('span',{role:'status'},'Working…'));
  if(scrollUp){
    const jump=root.append(new El('button',{'aria-label':'Nach unten scrollen'}));
    jump.click=()=>{events.push('jump');jump.hidden=true;row('latest-assistant','message-row','Latest answer');};
    if(ambiguousScroll)root.append(new El('button',{'aria-label':'Scroll to bottom'}));
  }
  // Simulate renderer-hidden Electron page: CSS is laid out, document.visibilityState isn't visible.
  doc.visibilityState='hidden';
  class InputEvent {constructor(type,options){this.type=type;Object.assign(this,options);}}
  const ctx=vm.createContext({document:doc,location:{href:url},URL,HTMLTextAreaElement:TextArea,HTMLInputElement:TextArea,InputEvent,
    setTimeout:fn=>{queueMicrotask(fn);return 1;},getComputedStyle:()=>({display:'block',visibility:'visible'}),window:null});
  ctx.window=ctx;
  ctx.getSelection=()=>({removeAllRanges(){},addRange(){}});
  doc.createRange=()=>({selectNodeContents(){},collapse(){}});
  doc.execCommand=(method,unused,text)=>{if(!contenteditable)return false;editor.textContent=text;editor.innerText=text;editor.dispatchEvent(new InputEvent('input',{}));return true;};
  return {events,editor,ctx,evaluate:s=>vm.runInContext(s,ctx)};
}
test('only actual personal Dot routes, not overview or lookalike or non-default port',()=>{
  assert.equal(isPersonalDotUrl(good),true);
  assert.equal(personalDotId(good),'0123456789abcdef~abcdef01234567');
  assert.equal(isPersonalDotUrl('https://chatgpt.com/dots?id=0123456789abcdef~abc'),true);
  for(const u of ['https://chatgpt.com/dots','https://chatgpt.com/dots/overview','https://chatgpt.com/c/0123456789abcdef','https://chatgpt.com.evil.example/dots/0123456789abcdef','http://chatgpt.com/dots/0123456789abcdef','https://chatgpt.com:9999/dots/0123456789abcdef','https://user@chatgpt.com/dots/0123456789abcdef','https://chatgpt.com/dots/0123456789abcdef/settings']) assert.equal(isPersonalDotUrl(u),false,u);
});
test('read-only status includes only latest actual answer and user message ID',async()=>{
  const f=fixture(),s=await f.evaluate(dotStatusScript);
  assert.equal(s.connected,true);assert.equal(s.ready,true);assert.equal(s.busy,false);assert.equal(s.latestAssistant.text,'Visible answer');assert.equal(s.latestUser.id,'old-user');assert.equal('value' in s.latestUser,false);assert.deepEqual(f.events,[]);
});
test('ordinary web chat and hidden thread cannot send',async()=>{
  for(const f of [fixture({url:'https://chatgpt.com/c/ordinary'}),fixture({visibleRoot:false})]){
    const r=await f.evaluate(sendMessageScript('Test',good));assert.equal(r.submitted,false);assert.equal(r.ok,false);assert.deepEqual(f.events,[]);
  }
});
test('target mismatch and invalid explicit expected target fail closed',async()=>{
  for(const target of ['https://chatgpt.com/dots/otherpersonalid','https://chatgpt.com/dots','https://evil.example/']){
    const f=fixture(),r=await f.evaluate(sendMessageScript('Test',target));assert.equal(r.submitted,false);assert.deepEqual(f.events,[]);
  }
});
test('even a hidden Electron window with laid-out DOM can send exactly once',async()=>{
  const f=fixture(),payload='Hi from mini chat\nMessage with "quotes"; <script>alert(1)</script>';
  const r=await f.evaluate(sendMessageScript(payload,good));assert.equal(r.ok,true);assert.equal(r.confirmed,true);assert.equal(r.submitted,true);assert.equal(r.userId,'posted');assert.equal(f.events.filter(x=>x==='click').length,1);assert.equal(f.editor.value,'');
});
test('conditional send button and contenteditable compose are supported',async()=>{
  for(const f of [fixture({conditionalSend:true}),fixture({contenteditable:true})]){
    const r=await f.evaluate(sendMessageScript('One explicit message',good));assert.equal(r.confirmed,true);assert.equal(f.events.filter(x=>x==='click').length,1);
  }
});
test('preserves an existing draft and never submits ambiguous editor/button or ongoing reply',async()=>{
  for(const opts of [{draft:'Do not overwrite'},{ambiguousEditor:true},{ambiguousButton:true},{stop:true}]){
    const f=fixture(opts),r=await f.evaluate(sendMessageScript('Test',good));assert.equal(r.submitted,false,JSON.stringify(opts));assert.equal(f.events.filter(x=>x==='click').length,0);
    if(opts.draft) assert.equal(f.editor.value,opts.draft);
  }
});
test('unconfirmed click is marked submitted so host must never retry blindly',async()=>{
  const f=fixture({confirm:false}),r=await f.evaluate(sendMessageScript('Test',good));assert.equal(r.submitted,true);assert.equal(r.confirmed,false);assert.equal(r.ok,false);assert.equal(r.reason,'submitted-unconfirmed');assert.equal(f.events.filter(x=>x==='click').length,1);
});

test('historical rows are never returned as latest; only the hidden follow path can jump',async()=>{
 const f=fixture({scrollUp:true});
 const visible=await f.evaluate(dotStatusScriptFor(good));assert.equal(visible.atLatest,false);assert.equal(visible.latestAssistant,null);assert.deepEqual(f.events,[]);
 const hidden=await f.evaluate(dotStatusScriptFor(good,true));assert.equal(hidden.atLatest,false);assert.equal(hidden.latestAssistant,null);assert.deepEqual(f.events,['jump']);
 const atEnd=await f.evaluate(dotStatusScriptFor(good,true));assert.equal(atEnd.atLatest,true);assert.equal(atEnd.latestAssistant.id,'latest-assistant');assert.deepEqual(f.events,['jump']);
});
test('ambiguous jump controls are not clicked',async()=>{
 const f=fixture({scrollUp:true,ambiguousScroll:true});const status=await f.evaluate(dotStatusScriptFor(good,true));
 assert.equal(status.atLatest,false);assert.equal(status.latestAssistant,null);assert.deepEqual(f.events,[]);
});

test('new pending user and visible working statuses are cosmetic and do not claim a stop control',async()=>{const idle=await fixture().evaluate(dotStatusScript);assert.equal(idle.pendingUser,false);assert.equal(idle.workingIndicator,false);const pending=await fixture({pending:true}).evaluate(dotStatusScript);assert.equal(pending.pendingUser,true);assert.equal(pending.latestUser.id,'new-user');assert.equal(pending.busy,false);const working=await fixture({workingStatus:true}).evaluate(dotStatusScript);assert.equal(working.workingIndicator,true);assert.equal(working.busy,false);const old=await fixture({pending:true,scrollUp:true}).evaluate(dotStatusScriptFor(good));assert.equal(old.pendingUser,false);});
