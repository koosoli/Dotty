'use strict';
const test=require('node:test'),assert=require('node:assert/strict');
const {eligible,verified}=require('../neural.cjs');
const {clean}=require('../preferences.cjs');
const prefs=clean({language:'de'});
test('automatic German selection respects explicit providers',()=>{
  assert.equal(eligible('Hallo, Test 42.',prefs),true);
  for(const speechEngine of ['windows','official'])assert.equal(eligible('Hallo',clean({...prefs,speechEngine})),false);
  assert.equal(eligible('Hallo',clean({language:'en'})),false);
});
test('unsupported text falls back whole before audio',()=>{
  for(const text of ['a'.repeat(351),'','A+B','abc\u0000def','https://example.org'])assert.equal(eligible(text,prefs),false);
});
test('verified German voice pack synthesizes PCM',{skip:process.platform!=='win32'},async t=>{
  const exe=await verified();
  if(!exe)return t.skip('Optional voice absent');
  const r=require('node:child_process').spawnSync(exe,['--render'],{windowsHide:true,input:Buffer.from('Hallo. Dies ist Test Nummer 42.','utf16le')});
  assert.equal(r.status,0);
  assert.equal(r.stdout.readUInt32LE(24),24000);
  assert.equal(r.stdout.readUInt32LE(40),r.stdout.length-44);
  assert.ok(r.stdout.length>48044);
});

test('realistic formatted replies split without losing words',()=>{
 const {segments}=require('../neural.cjs');
 const sentence='**Hallo**. Heute testen wir das Mini-Chat Fenster. ';
 const parts=segments(sentence.repeat(15));
 assert.ok(parts.length>1);
 assert.ok(parts.every(v=>eligible(v,prefs)));
 assert.equal(parts.join(' '),'Hallo. Heute testen wir das Mini Chat Fenster. '.repeat(15).trim());
 assert.equal(clean({speechEngine:'nano'}).speechEngine,'nano');
});
