'use strict';
const appSource=require('node:path').resolve(process.env.DOTTY_NATIVE_APP_DIR||require('node:path').join(__dirname,'../../../app'));

const test=require('node:test');
const assert=require('node:assert/strict');
const vm=require('node:vm');
const {validateAttachmentMetadata,prepareAttachmentScript,attachmentStatusScript,clearAttachmentMarkerScript}=require(require('node:path').join(appSource,'attachment-bridge.cjs'));
const {sendMessageScript}=require(require('node:path').join(appSource,'dot-bridge.cjs'));
const url='https://chatgpt.com/dots/0123456789abcdef~abcdef01234567';
const files=[{name:'document.txt',size:1024},{name:'nice photo.png',size:2048}];
const marker='abcdef0123456789abcdef0123456789';
function fixture({target=url,draft='',ambiguous=false,multiple=true,existing=false,enabled=true,posted=true}={}){
  const events=[];
  class El{
    constructor(tag,attrs={},text=''){this.tagName=tag.toUpperCase();this.attrs=attrs;this.textContent=this.innerText=text;this.children=[];this.parentElement=null;this.disabled=false;this.readOnly=false;this.hidden=false;this.multiple=multiple;}
    get className(){return this.attrs.class||'';}
    get classList(){return{contains:x=>this.className.split(' ').includes(x)};}
    getAttribute(k){return this.attrs[k]??null;}
    hasAttribute(k){return k in this.attrs;}
    setAttribute(k,v){this.attrs[k]=v;}
    removeAttribute(k){delete this.attrs[k];}
    append(e){e.parentElement=this;this.children.push(e);return e;}
    getClientRects(){return this.hidden?[]:[{}];}
    matches(q){
      return q.split(',').some(s=>{
        if(s==='[hidden]')return this.hidden;
        if(s==='[aria-hidden=true]')return this.attrs['aria-hidden']==='true';
        if(s.startsWith('[')){
          const m=s.match(/^\[([^=*\]]+)(?:([*]?)=(?:"?)([^"\]]+)(?:"?))?\]$/);
          if(!m)return false;
          const [,key,star,val]=m;
          return this.hasAttribute(key)&&(val===undefined||(star==='*'?String(this.attrs[key]).includes(val):this.attrs[key]===val));
        }
        if(s==='input[type=file]')return this.tagName==='INPUT'&&this.attrs.type==='file';
        if(s==='article.message-row[data-message-id]')return this.tagName==='ARTICLE'&&this.classList.contains('message-row')&&this.hasAttribute('data-message-id');
        if(s==='article.message-row')return this.tagName==='ARTICLE'&&this.classList.contains('message-row');
        if(s==='main.thread-pane')return this.tagName==='MAIN'&&this.classList.contains('thread-pane');
        if(s.startsWith('.'))return this.classList.contains(s.slice(1));
        return this.tagName===s.toUpperCase();
      });
    }
    closest(q){for(let n=this;n;n=n.parentElement){if(n.matches(q))return n;}return null;}
    querySelectorAll(q){return this.children.flatMap(n=>[...(n.matches(q)?[n]:[]),...n.querySelectorAll(q)]);}
    querySelector(q){return this.querySelectorAll(q)[0]??null;}
    focus(){}
    dispatchEvent(e){events.push(e.type);}
    click(){events.push('click');if(posted){const row=root.append(new El('article',{class:'self message-row','data-message-id':'posted'}));row.append(new El('span',{class:'message-text'},editor.value));for(const c of composer.children.filter(e=>e.classList.contains('attachment-chip')))row.append(new El('div',{class:'attachment-chip','data-file-name':c.attrs['data-file-name']},c.textContent));}}
  }
  class TextArea extends El{constructor(){super('textarea');this.data=draft;}get value(){return this.data;}set value(v){this.data=v;}}
  const doc=new El('document'),body=doc.append(new El('body')),root=body.append(new El('main',{class:'thread-pane'})),composer=root.append(new El('form'));
  doc.body=body;doc.contains=e=>e===root;
  const editor=composer.append(new TextArea());
  const input=composer.append(new El('input',{type:'file'}));input.hidden=true;input.files=[];
  if(ambiguous)composer.append(new El('input',{type:'file'}));
  const send=composer.append(new El('button',{'aria-label':'Send message'}));send.disabled=!enabled;
  const chip=n=>composer.append(new El('div',{class:'attachment-chip','data-file-name':n},n));
  if(existing)chip('unrelated.zip');
  function add(){files.forEach(f=>chip(f.name));input.files=files;}
  const ctx=vm.createContext({document:doc,location:{href:target},URL,getComputedStyle:()=>({display:'block',visibility:'visible'}),HTMLTextAreaElement:TextArea,InputEvent:class{constructor(type){this.type=type;}},setTimeout:fn=>queueMicrotask(fn)});
  return {events,root,editor,input,composer,send,add,chip,evaluate:s=>vm.runInContext(s,ctx)};
}
test('validates names, sizes, count and never accepts private paths as metadata',()=>{
  assert.equal(validateAttachmentMetadata(files).length,2);
  for(const item of [{name:'../secret',size:1},{name:'C:\\private.txt',size:1},{name:'bad\u0000.txt',size:1},{name:'photo.jpg',size:20*1024*1024+1},{name:'archive.zip',size:512*1024*1024+1},{name:'doc.txt',size:-1}])assert.equal(validateAttachmentMetadata([item]),null);
  assert.equal(validateAttachmentMetadata(Array.from({length:21},(_,i)=>({name:i+'.txt',size:1}))),null);
  assert.equal(validateAttachmentMetadata([{name:'Doc.txt',size:1},{name:'doc.TXT',size:1}]),null);
});
test('only unique hidden official file input is marked, never ordinary chat or existing drafts/files',()=>{
  for(const opts of [{target:'https://chatgpt.com/c/abc'},{draft:'keep it'},{ambiguous:true},{existing:true},{multiple:false}]){
    const f=fixture(opts),r=f.evaluate(prepareAttachmentScript(url,files,marker));
    assert.equal(r.ok,false,JSON.stringify(opts));assert.equal(f.input.getAttribute('data-dotty-attachment-target'),null);
  }
  const f=fixture(),r=f.evaluate(prepareAttachmentScript(url,files,marker));
  assert.equal(r.ok,true);assert.equal(r.selector,'input[type="file"][data-dotty-attachment-target="'+marker+'"]');
  assert.equal(f.input.getAttribute('data-dotty-attachment-target'),marker);
  assert.equal(f.evaluate(prepareAttachmentScript(url,files,marker)).ok,false);
  assert.equal(f.evaluate(clearAttachmentMarkerScript(url,marker)),true);assert.equal(f.input.getAttribute('data-dotty-attachment-target'),null);
});
test('rejects invalid metadata and marker and mismatched Dot',()=>{
  const f=fixture();
  for(const script of [prepareAttachmentScript(url,files,'"><evil>'),prepareAttachmentScript(url,[{name:'../private',size:1}],marker),prepareAttachmentScript('https://chatgpt.com/dots/different-id',files,marker)]){
    assert.equal(f.evaluate(script).ok,false);assert.equal(f.input.getAttribute('data-dotty-attachment-target'),null);
  }
});
test('observes exact visible filenames and enabled send, not simply selected input',()=>{
  const f=fixture();f.evaluate(prepareAttachmentScript(url,files,marker));f.input.files=files;
  assert.equal(f.evaluate(attachmentStatusScript(url,files,marker)).ready,false);
  f.add();assert.equal(f.evaluate(attachmentStatusScript(url,files,marker)).ready,true);
  f.send.disabled=true;assert.equal(f.evaluate(attachmentStatusScript(url,files,marker)).ready,false);
  f.send.disabled=false;f.chip('unexpected.txt');assert.equal(f.evaluate(attachmentStatusScript(url,files,marker)).ready,false);
});
test('file-only and text+files submissions click once and require posted attachments',async()=>{
  for(const text of ['', 'Please read these.']){
    const f=fixture();f.evaluate(prepareAttachmentScript(url,files,marker));f.add();
    const r=await f.evaluate(sendMessageScript(text,url,{attachments:files,marker}));
    assert.equal(r.confirmed,true,JSON.stringify(r));assert.equal(f.events.filter(e=>e==='click').length,1);
  }
  const f=fixture({posted:false});f.evaluate(prepareAttachmentScript(url,files,marker));f.add();
  const r=await f.evaluate(sendMessageScript('',url,{attachments:files,marker}));
  assert.equal(r.submitted,true);assert.equal(r.confirmed,false);assert.equal(f.events.filter(e=>e==='click').length,1);
});
test('no send if previews become ambiguous or draft already exists',async()=>{
  for(const opts of [{existing:true},{draft:'other draft'},{}]){
    const f=fixture(opts);if(opts.existing||opts.draft)f.add();
    const r=await f.evaluate(sendMessageScript('',url,{attachments:files,marker}));
    assert.equal(r.submitted,false);assert.equal(f.events.filter(e=>e==='click').length,0);
  }
});
test('native selected-file transfer gate consumes exact prepare/ready fixture once',()=>{
 const {spawnSync}=require('node:child_process'),path=require('node:path');
 const run=payload=>spawnSync(path.join(process.env.DOTTY_NATIVE_FIXTURE_DIR||path.join(__dirname,'..'),'transport-fixture.exe'),['transfer'],{input:JSON.stringify(payload),encoding:'utf8',windowsHide:true});
 const f=fixture(),prepared=f.evaluate(prepareAttachmentScript(url,files,marker));
 const pending=f.evaluate(attachmentStatusScript(url,files,marker));assert.notEqual(run({prepared,ready:pending}).status,0);
 f.add();const ready=f.evaluate(attachmentStatusScript(url,files,marker));
 const r=run({prepared,ready});assert.equal(r.status,0);assert.equal(r.stdout,'accepted-once');
 assert.notEqual(run({prepared:{...prepared,selector:'input[type=file]'},ready}).status,0);
 assert.notEqual(run({prepared,ready:{...ready,found:[files[0].name,files[0].name]}}).status,0);
 const wrong=fixture({target:'https://chatgpt.com/c/abc'});
 assert.notEqual(run({prepared:wrong.evaluate(prepareAttachmentScript(url,files,marker)),ready}).status,0);
});
