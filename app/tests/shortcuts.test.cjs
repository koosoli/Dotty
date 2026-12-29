const {test}=require('node:test'),assert=require('node:assert/strict');
const {normalize,register,defaults}=require('../shortcuts.cjs');
test('shortcut normalization and safe modifiers',()=>{assert.equal(normalize('Strg+Alt+Umschalt+d'),defaults.shortcutChat);assert.equal(normalize(''), '');for(const v of ['D','Ctrl+D','Alt+Shift+D','Ctrl+Alt+Ctrl+D','Ctrl+Alt+Delete'])assert.equal(normalize(v),null);});
test('global registration reports conflicts and does not double-register',()=>{const calls=[];const a={unregisterAll(){calls.push('clear')},register(k,f){calls.push(k);return true;}};assert.deepEqual(register(a,{shortcutChat:defaults.shortcutChat,shortcutVoice:defaults.shortcutChat},{}),{shortcutChat:'registered',shortcutVoice:'conflict'});assert.equal(calls.length,2);});
test('registration failure is reported; empty disables',()=>{assert.deepEqual(register({unregisterAll(){},register(){return false;}},{shortcutChat:defaults.shortcutChat,shortcutVoice:''},{}),{shortcutChat:'conflict',shortcutVoice:'disabled'});});

test('modifier-only chord is optional and chat-only',()=>{assert.equal(normalize('Strg+Alt+Umschalt',true),'Control+Alt+Shift');assert.equal(normalize('Ctrl+Alt+Shift'),null);assert.equal(normalize('Ctrl+Alt',true),null);assert.equal(normalize('Ctrl+Alt+Shift+Shift',true),null);});
