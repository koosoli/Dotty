'use strict';
const test=require('node:test');
const assert=require('node:assert/strict');
const {eligible}=require('../microphone.cjs');
const {clean}=require('../preferences.cjs');
const call={origin:'https://chatgpt.com',mainFrame:true,selected:true,audioOnly:true,os:'granted',until:500,now:100};
test('only deliberate verified audio-only call is eligible',()=>{
 assert.equal(eligible(call),true);
 for(const bad of [{origin:'https://chatgpt.com.invalid'},{mainFrame:false},{mainFrame:undefined},{selected:false},{audioOnly:false},{os:'denied'},{os:'restricted'},{now:500}]){
   assert.equal(eligible({...call,...bad}),false);
 }
});
test('remember toggle cannot grant microphone, revoke clears approval across restarts',()=>{
 assert.equal(clean({rememberMic:true}).micApproved,false);
 const saved=clean(JSON.parse(JSON.stringify(clean({rememberMic:true,micApproved:true}))));
 assert.equal(saved.micApproved,true);
 assert.equal(clean({...saved,rememberMic:false}).micApproved,false);
});
