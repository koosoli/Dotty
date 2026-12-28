const {test}=require('node:test'),assert=require('node:assert/strict');
const {seconds,canFade}=require('../panel-timeout.cjs'),{clean}=require('../preferences.cjs');
test('separate panel timeouts respect zero, defaults and bounds',()=>{let p=clean({timeout:25,peekTimeout:0,chatTimeout:999});assert.equal(seconds('reply',p),25);assert.equal(seconds('peek',p),0);assert.equal(seconds('chat',p),180);assert.equal(seconds('settings',p),0);assert.equal(seconds('chat',clean({})),0);});
test('draft, hover, attachments, sending and dictation each protect panel from fade',()=>{assert.equal(canFade({}),true);for(const key of ['editing','hovered','attachments','sending','dictating'])assert.equal(canFade({[key]:true}),false);});
