const {test}=require('node:test'),assert=require('node:assert/strict');
const e=require('../core.cjs').loadCore(),p=require('../preferences.cjs'),pr=require('../preferences-reference.cjs'),t=require('../panel-timeout.cjs'),tr=require('../panel-timeout-reference.cjs');
test('native numeric preferences preserve all defaults, bounds, exact rounding and invalid input handling',()=>{
 assert.equal(typeof e.dotty_preference_number,'function');
 const ranges=[[50,150,75],[0,180,30],[0,180,18],[0,180,0],[0,100,30],[2,5,5],[320,1100,320],[430,1100,430]];
 const values=[undefined,null,NaN,Infinity,-Infinity,'75',true,false,{},[],0.49999999999999994,-0,1e99,-1e99];for(let i=-5;i<1200;i++)values.push(i+.49,i+.5,i+.51);
 for(const val of values){const raw={size:val,timeout:val,peekTimeout:val,chatTimeout:val,replyVolume:val,pollSeconds:val,panelSizes:{chat:[val,val],coding:[val,val]},rememberMic:true,micApproved:true};assert.deepEqual(p.clean(raw),pr.clean(raw));for(const [lo,hi,fb] of ranges){const expected=Number.isFinite(val)?Math.min(hi,Math.max(lo,Math.round(val))):fb;assert.equal(e.dotty_preference_number(Number.isFinite(val)?val:0,lo,hi,fb,Number.isFinite(val)?1:0),expected);}}
});
test('all panel timeout/close blockers match the JS reference',()=>{
 for(const x of ['dotty_panel_seconds','dotty_panel_can_fade','dotty_panel_can_dismiss'])assert.equal(typeof e[x],'function');
 const keys=['editing','hovered','attachments','sending','dictating','focused','dialog','calling','review'];const panels=['none','chat','peek','reply','settings','brain','coding','history','unknown'];
 for(let mask=0;mask<512;mask++){const work=Object.fromEntries(keys.map((k,i)=>[k,!!(mask&(1<<i))]));assert.equal(t.canFade(work),tr.canFade(work));assert.equal(e.dotty_panel_can_fade(mask&31)===1,tr.canFade(work));for(const panel of panels)for(const explicit of [true,false]){const args={panel,explicit,...work};assert.equal(t.canDismiss(args),tr.canDismiss(args));assert.equal(e.dotty_panel_can_dismiss(panel==='reply'?3:panel==='peek'?2:panel==='chat'?1:0,explicit?1:0,mask)===1,tr.canDismiss(args));}}
 for(let i=0;i<=180;i++)for(const panel of panels){const prefs={chatTimeout:i,peekTimeout:180-i,timeout:Math.floor(i/2)};assert.equal(t.seconds(panel,prefs),tr.seconds(panel,prefs));}
 assert.equal(t.seconds('chat',{chatTimeout:undefined}),undefined);
});
