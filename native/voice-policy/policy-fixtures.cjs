'use strict';
const assert=require('node:assert/strict'),fs=require('node:fs'),path=require('node:path'),Module=require('node:module'),{EventEmitter}=require('node:events');
const app=path.resolve(process.argv[2]||'../app');
const original=path.join(app,'local-speech.cjs');
const {selectVoice}=require(original),{eligible}=require(path.join(app,'speech-text-reference.cjs'));
const {clean}=require(path.join(app,'preferences-reference.cjs'));
const engines=['auto','nano','windows','official'],languages=['en','de'];
const units=s=>Array.from({length:s.length},(_,i)=>s.charCodeAt(i));
function frame(voices,lang,pref){return [0x5356,1,languages.indexOf(lang),pref.length,voices.length,...units(pref),...voices.flatMap(v=>[v.name.length,...units(v.name),v.lang.length,...units(v.lang)])]}
const select=[];
function add(v,l,p){const expected=selectVoice(v,l,p);select.push({frame:frame(v,l,p),expected:expected?v.indexOf(expected)+1:0})}
let seed=9237283;const rand=n=>((seed=(Math.imul(seed,1664525)+1013904223)>>>0)%n);
const labels=['Desktop','x HD','x_hd','xHD','x NEURAL','neural-voice','Natural','NATURAL desktop','ordinary','A','a','', '😀 HD','äHDß','HDK','HDſ',' HD_','\u0000 HD','Désktop','DesktopHD','hD','HDé','Desktop ordinary'];
const langs=['de-DE','DE','De-at','en-US','EN','eN-gb','fr-FR','de_DE','de-','en-','de-DE-extra','', 'de😀','en\u0000'];
for(let i=0;i<8000;i++){const voices=Array.from({length:rand(20)},()=>({name:labels[rand(labels.length)],lang:langs[rand(langs.length)]}));add(voices,languages[rand(2)],rand(4)===0&&voices.length?voices[rand(voices.length)].name:rand(4)===0?'':labels[rand(labels.length)]+' no match')}
// All single UTF16 units test exact ECMAScript ASCII word boundary, i-only
// case-fold, and locale equality. A rank-two contender would beat ordinary;
// an ordinary tie must preserve first position.
for(let i=0;i<65536;i++){const c=String.fromCharCode(i);add([{name:'ordinary',lang:'de'},{name:c+'HD'+c,lang:'de'}],'de','!')}
const elig=[];for(let i=0;i<65536;i++){const t='A'+String.fromCharCode(i)+'Z';elig.push([units(t),eligible(t,{speechEngine:'auto',language:'de'})?1:0])}
for(const t of ['','Guten Morgen!','A'.repeat(350),'A'.repeat(351),'😀','Ärger, Öl, üben.'])elig.push([units(t),eligible(t,{speechEngine:'nano',language:'de'})?1:0]);
// Import actual module under a completely synthetic I/O boundary. No process
// spawn, files, package verification, audio playback or profile access.
const old=Module._load;let ctx;
Module._load=function(name,parent,...args){if(parent?.filename===original){
  if(name==='node:child_process')return {spawn(){assert(ctx);ctx.events.push('windows');const p=new EventEmitter();p.stdout=new EventEmitter();p.stdout.setEncoding=()=>p.stdout;p.stdin=new EventEmitter();p.stdin.end=raw=>{const a=JSON.parse(raw);assert.equal(a.name,'Fixture English HD');assert.equal(a.text,'Hallo!');queueMicrotask(()=>{p.stdout.emit('data',a.test?'123':'');p.emit('close',0)})};return p}};
  if(name==='./sapi-list.cjs')return {createParityList(){const f=async()=>ctx.available?[{name:'Fixture English HD',lang:'en-US'}]:[];f.invalidate=()=>{};return f}};
  if(name==='./neural.cjs')return {segments(t){ctx.events.push('segment');return [t]},async play(t,p){ctx.events.push('nano');assert(eligible(t,p));return ctx.nano}};
}return old.call(this,name,parent,...args)};
delete require.cache[original];const mocked=require(original);
async function run(){const provider=[];for(const e of [0,1,2])for(const l of [0,1])for(const t of [0,1])for(const n of [0,1])for(const w of [0,1]){ctx={nano:!!n,available:!!w,events:[]};let oldResult=await mocked.speak('Hallo!',{speechEngine:engines[e],language:languages[l],localVoice:''},!!t);const plan=1+(ctx.events.includes('segment')?2:0)+(e!==1?8:0);const expected=ctx.events.includes('windows')?2:ctx.events.includes('nano')&&n?1:0;assert.equal(!!oldResult,expected!==0);provider.push([e,l,t,n,w,plan,expected])}Module._load=old;
// Normalized migration defaults and enum order authoritative in settings.
assert.equal(clean({}).speechEngine,'auto');assert.equal(clean({autoReadAloud:true}).speechEngine,'official');for(const e of engines)assert.equal(clean({speechEngine:e}).speechEngine,e);
const main=fs.readFileSync(path.join(app,'main.cjs'),'utf8');assert(main.includes("if(prefs.speechEngine!=='official')"));assert(main.includes('localRead(lastReply)'));assert(main.includes('readAloudScript(route,id)'));
for(const l of [0,1])for(const n of [0,1])for(const w of [0,1])provider.push([3,l,0,n,w,4,3]);
process.stdout.write(JSON.stringify({select,elig,provider}));}
run().catch(e=>{Module._load=old;console.error(e);process.exitCode=1});
