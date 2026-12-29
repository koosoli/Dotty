'use strict';
const test=require('node:test');
const assert=require('node:assert/strict');
const fs=require('node:fs'),path=require('node:path'),vm=require('node:vm');
const native=require('../core.cjs').loadCore();
const {assess}=require('../session.cjs'),{assess:ref}=require('../session-reference.cjs');
const {classify}=require('../live.cjs'),{classify:refLive}=require('../live-reference.cjs');
const bit=(x,n)=>Boolean(x&(1<<n));
test('all 256 session boolean combinations match original public classification',()=>{
  for(let f=0;f<256;f++){
    const s={connected:bit(f,1),callActive:bit(f,2),busy:bit(f,3),draftPresent:bit(f,5),attachmentsPresent:bit(f,6),ready:bit(f,7)};
    assert.equal(assess(s,bit(f,0),bit(f,4)),ref(s,bit(f,0),bit(f,4)));
  }
});
test('null/malformed/truthy data preserves JS strict versus truthy semantics',()=>{
  const vals=[undefined,null,false,true,0,1,'','yes',[],{},NaN];
  for(const a of vals)for(const d of vals)for(const r of vals)for(const c of vals){
    const s={connected:c,callActive:a,draftPresent:d,ready:r};
    assert.equal(assess(s,1,'yes'),ref(s,1,'yes'));
    assert.equal(assess(s,0,'yes'),ref(s,0,'yes'));
  }
  for(const s of vals)assert.equal(assess(s,true),ref(s,true));
});
test('short-circuit reads existing route and status facts in same order',()=>{
  const seen=[];
  const status={get connected(){seen.push('connected');return true;},get callActive(){seen.push('callActive');return true;},get busy(){throw Error('must not read busy');},get draftPresent(){throw Error('must not read draft');},get ready(){throw Error('must not read ready');}};
  assert.equal(assess(status,false,true),'offline');assert.deepEqual(seen,[]);
  assert.equal(assess(status,true,true),'active');assert.deepEqual(seen,['connected','callActive']);
});
test('all 64 session and 256 diagnostic raw ABI flags match original decisions',()=>{
  const states=['offline','ready','draft','active'];
  for(let f=0;f<64;f++){
    const s={connected:bit(f,1),callActive:bit(f,2),draftPresent:bit(f,4),ready:bit(f,5)};
    assert.equal(states[native.dotty_session_assess(f)],ref(s,bit(f,0),bit(f,3)));
  }
  const keys=['selected','open','exact','loading','call','busy','draft','ready'];
  const reasons=['choose-dot','sleeping','route-mismatch','loading','call','busy','draft','ready','waiting-for-editor'];
  for(let f=0;f<256;f++){
    const s=Object.fromEntries(keys.map((k,i)=>[k,bit(f,i)]));
    assert.deepEqual(classify(s),refLive(s));
    assert.equal(reasons[native.dotty_live_classify(f)],refLive(s).reason);
  }
});
test('diagnostic truthiness and priority always match original, no extra fields',()=>{
  const vals=[undefined,null,false,true,0,1,'','yes',[],{},NaN];
  for(const x of vals)for(const y of vals)for(const z of vals){
    const s={selected:x,open:y,exact:z,loading:y,call:z,busy:x,draft:y,ready:z,url:'private',reply:'secret'};
    assert.deepEqual(classify(s),refLive(s));
  }
  assert.throws(()=>classify(null),TypeError);
  const a=classify({selected:true,open:true,exact:true,ready:true});
  const b=classify({selected:true,open:true,exact:true,ready:true});
  assert.notEqual(a,b);
});
test('missing/invalid native implementation falls back; erroneous ready cannot broaden authorisation',()=>{
  const source=fs.readFileSync(path.join(__dirname,'../session.cjs'),'utf8');
  function load(fn){
    const module={exports:{}};
    vm.runInNewContext(source,{module,require:key=>key==='./session-reference.cjs'?{assess:ref}:key==='./core.cjs'?{loadCore:()=>({dotty_session_assess:fn})}:null});
    return module.exports.assess;
  }
  for(const fn of [undefined,()=>9,()=>{throw Error('ABI');},()=>1]){
    const f=load(fn);
    for(const s of [{connected:true,ready:true},{connected:true,busy:true,ready:true},{connected:true,draftPresent:true,ready:true},null]){
      assert.equal(f(s,false,true),ref(s,false,true));
      assert.equal(f(s,true,true),ref(s,true,true));
    }
  }
  assert.equal(load(()=>0)({connected:true,ready:true},true),'ready');
});
