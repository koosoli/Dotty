'use strict';
const test = require('node:test');
const assert = require('node:assert/strict');
const { separateProfile, assess } = require('../session.cjs');
const path = require('node:path').win32;
const valid = { connected:true, ready:true };

test('Windows restart and test directories stay distinct', () => {
  const normal = 'C:/Roaming/Dotty';
  assert.equal(separateProfile(path,'c:/roaming/DOTTY/',normal),false);
  assert.equal(separateProfile(path,'C:/dist/dev2/dictation-profile',normal),true);
});
test('stale or generic chat cannot authorize send', () => {
  assert.equal(assess(valid,false,true),'offline');
  assert.equal(assess({connected:true},true,true),'offline');
  assert.equal(assess(null,true),'offline');
  assert.equal(assess(valid,true),'ready');
});
test('drafts and attachments survive even on exact route', () => {
  for(const flag of ['draftPresent','attachmentsPresent'])
    assert.equal(assess({...valid,[flag]:true},true),'draft');
});
test('busy and call transitions cannot authorize sending', () => {
  for(const flag of ['busy','callActive']) {
    const status = {...valid,[flag]:true};
    assert.equal(assess(status,true),'offline');
    assert.equal(assess(status,true,true),'active');
  }
});
