'use strict';
const fs=require('node:fs'),path=require('node:path');
let compiled;
const safe=n=>Number.isSafeInteger(n)&&n>=0;
const int=n=>{if(!safe(n))throw Error('gate integer');return BigInt(n);};
const bit=v=>v===true?1:0;
const DECISIONS=[null,'stale','not-authorized','duplicate','malformed'];
function createGate(){
 compiled??=new WebAssembly.Module(fs.readFileSync(path.join(__dirname,'audio-gate.wasm')));
 const e=new WebAssembly.Instance(compiled,{}).exports;
 e.__wasm_call_ctors?.();
 const ptr=e.blood_alloc(48,8)>>>0;
 if(!ptr)throw Error('audio gate allocation');
 const state=()=>new DataView(e.memory.buffer,ptr,48);
 new Uint8Array(e.memory.buffer,ptr,48).fill(0);
 return Object.freeze({
  generation:()=>Number(state().getBigUint64(0,true)),
  admit:(route,seq,gesture,mode,flags)=>{
   if(!safe(route)||!safe(seq)||!safe(gesture)||![0,1].includes(mode)||!Number.isInteger(flags)||flags<0||flags>7)return 'malformed';
   const answer=e.dotty_gate_admit(ptr,6,int(route),int(seq),int(gesture),mode,flags);
   return answer>=0&&answer<DECISIONS.length?DECISIONS[answer]:'malformed';
  },
  next:()=>Number(e.dotty_gate_next(ptr,6)),
  activate:(ticket,fresh)=>e.dotty_gate_activate(ptr,6,int(ticket),bit(fresh))===1,
  current:(ticket,fresh,notAborted)=>e.dotty_gate_current(ptr,6,int(ticket),bit(fresh),bit(notAborted))===1,
  advance:(ticket,phase,fresh,notAborted)=>e.dotty_gate_advance(ptr,6,int(ticket),int(phase),bit(fresh),bit(notAborted))===1,
  finish:(ticket)=>e.dotty_gate_finish(ptr,6,int(ticket))===1,
  snapshot:()=>Array.from({length:6},(_,i)=>Number(state().getBigUint64(8*i,true)))
 });
}
module.exports={createGate};
