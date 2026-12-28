'use strict';
const test=require('node:test');
const assert=require('node:assert/strict');
const {recognize}=require('../dictation.cjs');

test('cancel before starting a recognizer never opens the mic',async()=>{
  const result=await recognize({signal:AbortSignal.abort()},()=>assert.fail());
  assert.equal(result.reason,'cancel');
});
test('recognize an in-memory German waveform on configured Windows', {
  skip:process.env.DOTTY_TEST_DE!=='1'
},async()=>{
  const opts={language:'de',fixture:true,signal:new AbortController().signal,onListening:()=>{}};
  const result=await recognize({...opts,focused:()=>true});
  assert.equal(result.text,'Guten Morgen wie geht es dir');
  let count=0;
  assert.equal((await recognize({...opts,focused:()=>++count===1})).reason,'cancel');
  assert.equal((await recognize({...opts,focused:()=>false})).reason,'cancel');
});
