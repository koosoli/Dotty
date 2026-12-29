'use strict';
// Trusted host-only adapter. Existing WHATWG URL/shortcut and prefs normalization
// remain the authority. This frame is not an IPC or authorization credential.
const {clean,defaults}=require('./reference/preferences-reference.cjs');
const BOOLEAN='animations hideToolsOnIdle greeting avatarTop chatTop replyBubbles adaptiveBubbles autoPopup showWhileOpen showText badge sound clippySound ecoMode alwaysExternal showVoice showWrite enableVision attachScreenshot showBrain readAloudButton micApproved rememberMic autoReadAloud showCoding'.split(' ');
const NUMBER={size:[50,150],replyVolume:[0,100],timeout:[0,180],peekTimeout:[0,180],chatTimeout:[0,180],pollSeconds:[2,5],captureMax:[720,1080,1440,2160]};
const ENUM={language:['en','de'],uiStyle:['pixel','soft','ink','mono','terminal'],avatarStyle:['bunny','blob','robot','cat','ghost','clippy','hal'],theme:['lilac','ocean','mint','rose','amber','slate'],chatSize:['small','medium','large'],bubbleTone:['system','dark','light'],soundStyle:['pop','bubble','tap'],selectionHelp:['','E','Q'],speechEngine:['auto','nano','windows','official']};
const PANEL={chat:[320,350],reply:[350,420],peek:[280,300],brain:[340,420],coding:[350,430],history:[350,400],settings:[360,470]};
const TEXT={shortcutChat:40,shortcutVoice:40,url:32768,name:20,brainText:8000,localVoice:160,outputRoot:1024};
const KEYS=[...BOOLEAN,...Object.keys(NUMBER),...Object.keys(ENUM),'panelSizes','x','y',...Object.keys(TEXT)];
if(KEYS.length!==51||new Set(KEYS).size!==51||KEYS.some(k=>!Object.hasOwn(defaults,k)))throw Error('settings schema drift');
const exactKeys=(o,keys)=>o&&typeof o==='object'&&Object.keys(o).length===keys.length&&keys.every(k=>Object.hasOwn(o,k));
const assert=(ok)=>{if(!ok)throw Error('snapshot');};
function encode(p){
 assert(exactKeys(p,KEYS));const b=[Buffer.from('DPS1')];
 const byte=n=>{const x=Buffer.alloc(1);x.writeUInt8(n);b.push(x);};
 const u16=n=>{const x=Buffer.alloc(2);x.writeUInt16LE(n);b.push(x);};
 for(const k of BOOLEAN){assert(typeof p[k]==='boolean');byte(+p[k]);}
 assert(!p.micApproved||p.rememberMic);
 for(const [k,range] of Object.entries(NUMBER)){const n=p[k];assert(Number.isInteger(n)&&(k==='captureMax'?range.includes(n):n>=range[0]&&n<=range[1]));u16(n);}
 for(const [k,list] of Object.entries(ENUM)){const n=list.indexOf(p[k]);assert(n>=0);byte(n);}
 assert(p.panelSizes&&typeof p.panelSizes==='object'&&Object.keys(p.panelSizes).every(k=>Object.hasOwn(PANEL,k)));
 for(const [k,[w,h]] of Object.entries(PANEL)){const a=p.panelSizes[k];if(a===undefined){byte(0);u16(0);u16(0);}else{assert(Array.isArray(a)&&a.length===2&&Number.isInteger(a[0])&&Number.isInteger(a[1])&&a[0]>=w&&a[0]<=1100&&a[1]>=h&&a[1]<=1100);byte(1);u16(a[0]);u16(a[1]);}}
 for(const k of ['x','y']){const x=Buffer.alloc(9);assert(p[k]===null||Number.isInteger(p[k]));if(p[k]!==null){x[0]=1;x.writeDoubleLE(p[k],1);}b.push(x);}
 for(const [k,max] of Object.entries(TEXT)){const s=p[k];assert(typeof s==='string'&&s.length<=max&&((k!=='name'&&k!=='url')||s.length));u16(s.length);b.push(Buffer.from(s,'utf16le'));}
 return Buffer.concat(b);
}
function decode(b){
 assert(Buffer.isBuffer(b)&&b.length>=119&&b.length<=90000&&b.subarray(0,4).toString()==='DPS1');let i=4;const p={...defaults};
 const byte=()=>b.readUInt8(i++),u16=()=>{const v=b.readUInt16LE(i);i+=2;return v;};
 for(const k of BOOLEAN){const v=byte();assert(v<2);p[k]=!!v;}
 for(const k of Object.keys(NUMBER))p[k]=u16();
 for(const [k,list] of Object.entries(ENUM))p[k]=list[byte()];
 p.panelSizes={};for(const k of Object.keys(PANEL)){const tag=byte(),w=u16(),h=u16();assert(tag===0||tag===1);if(tag)p.panelSizes[k]=[w,h];else assert(!w&&!h);}
 for(const k of ['x','y']){const tag=byte();assert(tag===0||tag===1);const v=b.readDoubleLE(i);i+=8;if(!tag)assert(Object.is(v,0));p[k]=tag?v:null;}
 for(const k of Object.keys(TEXT)){const n=u16();assert(i+2*n<=b.length);p[k]=b.subarray(i,i+2*n).toString('utf16le');i+=2*n;}
 assert(i===b.length&&encode(p).equals(b));return p;
}
// Keep exact pre-existing startup migration and malformed-input fallback.
// Bounded native persistence is stricter for enormous legacy files; diagnose
// and retain original rather than silently replacing it with defaults.
function readLegacy(bytes){
 if(!Buffer.isBuffer(bytes)||bytes.length>262144)throw Error('legacy size');
 try{const old=JSON.parse(bytes.toString('utf8').replace(/^\uFEFF/,''));return clean({...old,language:old.language??'de',size:old.size===100&&old.language===undefined?75:old.size,chatTop:old.chatTop??old.top});}catch{return clean({});}
}
function saveBytes(p){const frame=encode(p);const bytes=Buffer.from(JSON.stringify(p,null,2));if(bytes.length>262144)throw Error('snapshot size');return {frame,bytes};}
// Generic settings form cannot authorize protected state. Mirrors applyPrefs
// existing field-preservation/shortcut conflict semantics; caller handles
// OS startup, speech cancellation, microphone grants/revocation and side effects.
function formUpdate(p,raw){
 const {startup,...values}=raw||{};
 const {normalize,defaults:shortcuts}=require('./reference/shortcuts.cjs');
 for(const k of Object.keys(shortcuts))if(Object.hasOwn(values,k)&&normalize(values[k],k==='shortcutChat'&&process.platform==='win32')===null)throw Error('shortcut');
 const next=clean({...p,...values});
 if(next.shortcutChat&&next.shortcutChat===next.shortcutVoice)throw Error('conflict');
 return clean({...p,...values,outputRoot:p.outputRoot,micApproved:p.micApproved&&next.rememberMic,x:p.x,y:p.y,url:p.url,brainText:p.brainText,panelSizes:p.panelSizes});
}
module.exports={encode,decode,readLegacy,saveBytes,formUpdate,KEYS};
