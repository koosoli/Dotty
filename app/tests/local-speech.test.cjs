'use strict';
const test=require('node:test');
const assert=require('node:assert/strict');
const {selectVoice,speak,list}=require('../local-speech.cjs');
const {clean}=require('../preferences.cjs');
const voices=[{name:'English Natural',lang:'en-US'},{name:'Deutsch',lang:'de-DE'},{name:'Deutsch HD',lang:'de-AT'}];
test('prefer language then accessible quality',()=>{
  assert.equal(selectVoice(voices,'de'),voices[2]);
  assert.equal(selectVoice(voices.slice(0,2),'de'),voices[1]);
});
test('explicit voice survives settings roundtrip',()=>{
  const p=clean(clean({localVoice:'Deutsch',speechEngine:'windows'}));
  assert.equal(selectVoice(voices,'en',p.localVoice),voices[1]);
});
test('missing voice falls back to English or no voice',()=>{
  assert.equal(selectVoice(voices.slice(0,1),'de','missing'),voices[0]);
  assert.equal(selectVoice([],'de'),null);
});
test('automatic reading remains opt-in and existing official auto users retain provider',()=>{
  assert.equal(clean({}).autoReadAloud,false);
  assert.equal(clean({autoReadAloud:true}).speechEngine,'official');
  assert.equal(clean({speechEngine:'official'}).speechEngine,'official');
});
test('Windows renders plain text to memory without playing it',{skip:process.platform!=='win32'},async t=>{
  if(!(await list()).length)return t.skip('No compatible voice available');
  assert.ok(await speak('Hallo, dies ist Test Nummer 42.',{language:'de'},true)>1000);
});
