'use strict';
const assert=require('node:assert/strict'),test=require('node:test');
const {gate}=require('./mic-gate.cjs');
const MAX=Number.MAX_SAFE_INTEGER;
function model(){
 const s=Array(12).fill(0);
 const valid=()=>s[0]===1||s[0]===2;
 const promptable=os=>os<=2;
 const current=(scope,ticket)=>valid()&&scope===s[1]&&ticket!==0&&ticket===s[2]&&ticket===s[7]&&s[8]!==8;
 const eligible=(f,o,n)=>f===15&&promptable(o)&&s[6]>n;
 const dict=(scope,ticket,focus,f,o,n)=>current(scope,ticket)&&s[0]===2&&focus===s[9]&&eligible(f,o,n);
 const bump=()=>s[2]<MAX?++s[2]:0;
 const clear=()=>{for(const i of [6,7,8,9,10,11])s[i]=0;};
 const stop=()=>{if(!valid())return 0;bump();s[6]=s[10]=s[11]=0;if(!s[7]){s[8]=0;return 10;}s[8]=8;return 9;};
 const ops={
 init(p,scope,r,a){if(s.some(Boolean)||![1,2].includes(p)||!scope||scope>MAX||r>1||a>1)return 0;s[0]=p;s[1]=scope;s[2]=1;s[3]=r;s[4]=r&&a?1:0;return 1;},
 stop,
 scope(scope){if(!valid()||!scope||scope>MAX)return 0;if(scope===s[1])return 10;s[1]=scope;s[3]=s[4]=0;return stop();},
 remember(e){if(!valid()||e>1)return 0;if(e){s[3]=1;return 10;}s[3]=s[4]=0;return stop();},
 begin(scope,g,focus,n,f,o){
  if(!valid()||scope!==s[1]||s[7]||s[8]||g>MAX||g+1<=s[5]||n>MAX-30000||focus>MAX||f!==15||!promptable(o))return 0;
  const t=bump();if(!t)return 0;s[5]=g+1;s[6]=n+(s[0]===1?30000:18000);s[7]=t;s[9]=focus;
  if(s[0]===1){s[8]=1;return 10;}
  if(s[3]&&s[4]){s[8]=4;return 3;}s[8]=2;s[11]=t;return 1;
 },
 check(scope,t,f,o,n){return current(scope,t)&&s[0]===1&&s[3]===1&&s[4]===1&&[1,3].includes(s[8])&&eligible(f,o,n)?1:0;},
 request(scope,t,r,f,o,n){
  if(!current(scope,t)||s[0]!==1||!r||r>MAX||!eligible(f,o,n))return 0;
  if(s[8]===3)return s[3]&&s[4]?2:0;if(s[8]!==1)return 0;
  if(s[3]&&s[4]){s[8]=3;return 2;}s[8]=2;s[11]=r;return 1;
 },
 resolve(scope,t,r,d,f,o,n,focus){
  if(!current(scope,t)||s[8]!==2||s[11]!==r||!r||d>3)return 0;
  const ok=eligible(f,o,n)&&(s[0]===1||s[9]===focus);s[11]=0;
  if(!ok||!(d&1)){clear();return 0;}s[3]=s[4]=(d&2)?1:0;
  if(s[0]===1){s[8]=3;return 2;}s[8]=4;return 3;
 },
 armed(scope,t,focus,f,o,n){
  if(!current(scope,t)||s[0]!==2||s[8]!==4)return 0;
  if(!dict(scope,t,focus,f,o,n))return stop();if(o!==2)return 5;s[8]=5;return 4;
 },
 listening(scope,t,focus,f,o,n){
  if(!current(scope,t)||s[0]!==2||s[8]!==5)return 0;
  if(!dict(scope,t,focus,f,o,n)||o!==2)return stop();s[8]=6;return 6;
 },
 result(scope,t,focus,f,o,n,u){
  if(!current(scope,t)||s[0]!==2||s[8]!==6)return 0;
  if(!dict(scope,t,focus,f,o,n)||o!==2||!u||u>8000)return stop();s[8]=7;s[10]=u;return 7;
 },
 closed(scope,t,focus,f,o,n){
  if(!valid()||!t||t!==s[7])return 0;
  const deliver=s[0]===2&&s[8]===7&&s[10]>0&&o===2&&dict(scope,t,focus,f,o,n);
  clear();return deliver?8:10;
 },
 poll(scope,t,focus,f,o,n){
  if(!current(scope,t))return 0;
  if(s[0]===1){if(f!==15||!promptable(o)||(s[8]!==3&&n>=s[6]))return stop();return 10;}
  if(!dict(scope,t,focus,f,o,n)||(s[8]>=5&&o!==2))return stop();return 10;
 }
 };
 return{snapshot:()=>[...s],invoke:(op,...a)=>ops[op](...a)};
}
function rng(seed){return n=>{seed=(Math.imul(seed,1664525)+1013904223)>>>0;return(seed>>>8)%n;};}
test('20,000 deterministic proposed-policy differential state transitions, exact returns and all words',()=>{
 const rnd=rng(0xd077cafe);const coverage=new Set();
 for(let trace=0;trace<40;trace++){
  const a=model(),b=gate(),p=trace%2+1;
  assert.equal(a.invoke('init',p,1,1,rnd(2)),1);
  const init=a.snapshot();assert.equal(b.invoke('init',p,1,init[3],init[4]),1);
  let now=100,gesture=0;
  for(let i=0;i<500;i++){
   const s=a.snapshot(),scope=rnd(8)===0?s[1]+1:s[1],t=rnd(8)===0?s[7]+1:s[7],focus=rnd(8)===0?s[9]+1:s[9],
     flags=rnd(8)===0?rnd(15):15,os=rnd(8)===0?rnd(6):2;
   now+=rnd(7)===0?20000:rnd(80);
   let op,args;
   // Prefer legal next stage, but interleave adversarial stale, revoke,
   // OS/focus/route mismatch and out-of-order events.
   const kind=rnd(10);
   if(kind===0){op='scope';args=[s[1]+1];}
   else if(kind===1){op='remember';args=[rnd(2)];}
   else if(kind===2){op='stop';args=[];}
   else if(kind===3){op='poll';args=[scope,t,focus,flags,os,now];}
   else if(kind===4){op='closed';args=[scope,t,focus,flags,os,now];}
   else if(s[8]===0){op='begin';args=[scope,gesture++,1+rnd(4),now,flags,os];}
   else if(s[8]===1){op='request';args=[scope,t,1+rnd(100),flags,os,now];}
   else if(s[8]===2){op='resolve';args=[scope,t,s[11],rnd(4),flags,os,now,focus];}
   else if(s[8]===3){op=rnd(2)?'check':'request';args=op==='check'?[scope,t,flags,os,now]:[scope,t,1+rnd(100),flags,os,now];}
   else if(s[8]===4){op='armed';args=[scope,t,focus,flags,os,now];}
   else if(s[8]===5){op='listening';args=[scope,t,focus,flags,os,now];}
   else if(s[8]===6){op='result';args=[scope,t,focus,flags,os,now,[0,1,8000,8001][rnd(4)]];}
   else{op='closed';args=[scope,t,focus,flags,os,now];}
   const av=a.invoke(op,...args),bv=b.invoke(op,...args);coverage.add(op+':'+av);
   assert.equal(av,bv,JSON.stringify({trace,i,op,args,s}));assert.deepEqual(a.snapshot(),b.snapshot());
  }
 }
 console.log('distinct command/outcome paths',coverage.size);
 assert.ok(coverage.size>=25);
});
