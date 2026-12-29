const {test}=require('node:test'),assert=require('node:assert/strict'),{targetForClick}=require('../navigation.js');
test('unread reply clicks show latest answer rather than empty chat',()=>{assert.equal(targetForClick('none',true,true),'reply');assert.equal(targetForClick('peek',true,true),'reply');assert.equal(targetForClick('none',false,true),'chat');assert.equal(targetForClick('reply',true,true),'none');});
test('hover-only controls are default and can be disabled',()=>{const {clean}=require('../preferences.cjs');assert.equal(clean({}).hideToolsOnIdle,true);assert.equal(clean({hideToolsOnIdle:false}).hideToolsOnIdle,false);});

test('double tap is close in both time and position',()=>{const {isDoubleTap}=require('../navigation.js');const a={time:100,x:20,y:10};assert.equal(isDoubleTap(a,{time:300,x:24,y:12}),true);assert.equal(isDoubleTap(a,{time:650,x:20,y:10}),false);assert.equal(isDoubleTap(a,{time:200,x:50,y:10}),false);assert.equal(isDoubleTap(null,a),false);});
