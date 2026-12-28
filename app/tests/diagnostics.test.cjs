'use strict';
const test=require('node:test'),assert=require('node:assert/strict');
const {server}=require('../../tools/diagnostics.cjs');
test('MCP requires capability, scoped launch and zero arguments',async()=>{
 const token=require('crypto').randomBytes(32).toString('hex');
 const api=server(token);
 const call=(method,params)=>api.dispatch({jsonrpc:'2.0',id:1,method,params});
 assert.ok((await call('tools/list')).error);
 assert.ok((await call('initialize',{_meta:{dottyToken:'bad'}})).error);
 await call('initialize',{_meta:{dottyToken:token}});
 await call('notifications/initialized');
 assert.ok((await call('tools/call',{name:'dotty_tests'})).error);
 for(const name of ['send','shell','dotty_info']){
   assert.ok((await call('tools/call',{name,arguments:{file:'../outside'}})).error);
 }
 const info=JSON.stringify(await call('tools/call',{name:'dotty_info'}));
 assert.ok(!info.includes(token)&&!info.includes('Users')&&!info.includes('chatgpt.com'));
 assert.match((await call('tools/call',{name:'dotty_fixture'})).result.content[0].text,/eligible.*true/);
});

test('only opt-in offline jobs run and the matching request can be canceled',async()=>{
 const token=require('crypto').randomBytes(32).toString('hex'),api=server(token,true);
 const call=(method,params)=>api.dispatch({jsonrpc:'2.0',id:77,method,params});
 await call('initialize',{_meta:{dottyToken:token}});
 await call('notifications/initialized');
 const job=call('tools/call',{name:'dotty_tests'});
 assert.equal((await call('tools/call',{name:'dotty_tests'})).error.code,-32002);
 await call('notifications/cancelled',{requestId:77});
 assert.equal(JSON.parse((await job).result.content[0].text).ok,false);
});
