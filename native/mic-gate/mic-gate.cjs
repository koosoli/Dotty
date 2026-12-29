'use strict';
const fs=require('node:fs'),path=require('node:path');
let compiled;
const safe=x=>Number.isSafeInteger(x)&&x>=0;
const big=x=>{if(!safe(x))throw Error('mic gate integer');return BigInt(x);};
const u32=x=>{if(!Number.isInteger(x)||x<0||x>0xffffffff)throw Error('mic gate flag');return x;};
const OS=Object.freeze({unknown:0,'not-determined':1,granted:2,denied:3,restricted:4});
function gate(){
 compiled??=new WebAssembly.Module(fs.readFileSync(path.join(__dirname,'mic-gate.wasm')));
 const e=new WebAssembly.Instance(compiled,{}).exports;e.__wasm_call_ctors?.();
 const p=e.blood_alloc(96,8)>>>0;if(!p)throw Error('gate allocation');
 new Uint8Array(e.memory.buffer,p,96).fill(0);
 const signatures={init:'bbii',stop:'',scope:'b',remember:'i',begin:'bbbbii',check:'bbiib',request:'bbbiib',resolve:'bbbiiibb',armed:'bbbiib',listening:'bbbiib',result:'bbbiibb',closed:'bbbiib',poll:'bbbiib'};
 function invoke(name,...args){
  const types=signatures[name];
  if(types===undefined||args.length!==types.length)throw Error('gate ABI');
  return e['mic_'+name](p,12,...args.map((x,i)=>types[i]==='b'?big(x):u32(x)))>>>0;
 }
 return {invoke,eligible:(flags,os,until,now)=>e.mic_eligible(u32(flags),u32(os),big(until),big(now))===1,
         snapshot:()=>Array.from({length:12},(_,i)=>Number(new DataView(e.memory.buffer,p,96).getBigUint64(8*i,true)))};
}
module.exports={gate,OS};
