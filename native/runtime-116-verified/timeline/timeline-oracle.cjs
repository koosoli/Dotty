 'use strict';
const fs=require('node:fs'),vm=require('node:vm'),crypto=require('node:crypto'),assert=require('node:assert/strict');
const [file,out]=process.argv.slice(2);const raw=fs.readFileSync(file),sha=crypto.createHash('sha256').update(raw).digest('hex');
assert.equal(sha,'d0b6f520bb1f9d76d2f99f026e44eff7c9879ce60d1a9270d533a0e75ab683ac');
let src=raw.toString('utf8');const anchor='let t=0,frame=0,origin=0,last=-1;';assert.equal(src.split(anchor).length,2);
src=src.replace(anchor,anchor+'globalThis.__filmClock=()=>[t,origin,last,frame?1:0];globalThis.__filmPause=()=>pause();');
let random=0x65a24c1b;const rand=()=>{random^=random<<13;random^=random>>>17;random^=random<<5;return random>>>0;};
const hex=x=>{const b=Buffer.alloc(8);b.writeDoubleLE(x);return b.toString('hex');};
function model(duration){
 let now=0,id=0,draw=0,schedule=0,cancel=0;const frames=new Map();
 class Element{constructor(tag){this.tagName=tag;this.children=[];this.parent=null;this.attributes=new Map();this.style={};this.textContent='';this.value='';this.rect=true;}append(...xs){for(const x of xs){if(x&&typeof x==='object'){x.parent=this;this.children.push(x);}}}replaceChildren(...xs){for(const x of this.children)x.parent=null;this.children=[];this.append(...xs);}get isConnected(){return this.tagName==='root'||!!this.parent?.isConnected;}getClientRects(){return this.isConnected&&this.rect?[{width:560,height:300}]:[];}setAttribute(n,v){this.attributes.set(n,String(v));}get valueAsNumber(){return Number(this.value);}getContext(){return {fillRect(){draw++;},beginPath(){},lineTo(){},stroke(){},arc(){},rect(){},moveTo(){},fill(){},fillText(){}};}}
 const document={hidden:false,createElement:t=>new Element(t)},env={document,performance:{now:()=>now},requestAnimationFrame:cb=>{schedule++;frames.set(++id,cb);return id;},cancelAnimationFrame:n=>{cancel++;frames.delete(n);}};
 vm.createContext(env);vm.runInContext(src,env);const film=vm.runInContext('dottyFilm',env),root=new Element('root');
 const item={v:1,title:'Synthetic',duration,tracks:[{shape:'circle',label:'Ball',keys:[[0,10,20],[duration,30,40]]}]};
 assert(film.valid(item)&&film.render(root,{item,before:'',after:''},false));const figure=root.children[0],[btn,slider]=figure.children[2].children;
 const result=()=>({state:Array.from(env.__filmClock(),hex),flags:(draw?1:0)|(schedule?2:0)|(cancel?4:0)});
 const initial=result();
 function event(op,n,v,show){draw=schedule=cancel=0;now=n;document.hidden=!show;figure.rect=!!show;
  if(op===1)btn.onclick();else if(op===2){const current=[...frames];frames.clear();for(const [,cb]of current)cb(now);}
  else if(op===3){slider.value=Object.is(v,-0)?'-0':String(v);slider.oninput();}
  else if(op===4)env.__filmPause();
  return result();
 }
 return {initial,event};
}
const cases=[];
for(let i=0;i<160;i++){
 const duration=1+(rand()%19001)/1000,m=model(duration);let state=m.initial.state,clock=(i%2?0:1000);
 cases.push({event:0,duration:hex(duration),now:hex(0),slider:hex(0),visible:1,before:[hex(0),hex(0),hex(0),hex(0)],...m.initial});
 for(let j=0;j<320;j++){
  const playing=state[3]===hex(1),pick=rand()%10;let op=pick<2?1:pick<4?3:pick===4?4:2;
  if(op===2&&!playing)op=1;
  const delta=[0,1,39,40,41,250,1000,20000][rand()%8];clock+=delta;
  const now=(j===0&&i%8===0)?-0:clock,slider=rand()%7===0?duration:rand()%11===0?-0:duration*(rand()%1001)/1000,visible=rand()%10?1:0;
  let got=m.event(op,now,slider,visible);cases.push({event:op,duration:hex(duration),now:hex(now),slider:hex(slider),visible,before:state,...got});state=got.state;
 }
}
fs.writeFileSync(out,JSON.stringify({sourceSha256:sha,cases}));console.log('Exact original film clock oracle: '+cases.length+' events');
