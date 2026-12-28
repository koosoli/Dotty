const {test}=require('node:test'),assert=require('node:assert/strict');
const {nativeHandle,launchDictation}=require('../dictation.cjs');
test('native window handles only accept 4/8-byte buffers',()=>{let b=Buffer.alloc(8);b.writeBigUInt64LE(1234n);assert.equal(nativeHandle(b),'1234');assert.throws(()=>nativeHandle(Buffer.alloc(2)));});
test('launch validates platform and handle; foreground-guarded fixed command',async()=>{let runs=0;const run=(exe,args,opts,done)=>{runs++;assert.equal(exe,'powershell.exe');assert.equal(opts.windowsHide,true);const code=Buffer.from(args.at(-1),'base64').toString('utf16le');assert.match(code,/GetForegroundWindow/);assert.match(code,/ExpectedHwnd='1234'/);done(null);};assert.deepEqual(await launchDictation('1234','linux',run),{ok:false,reason:'unsupported'});assert.deepEqual(await launchDictation('bad','win32',run),{ok:false,reason:'invalid-handle'});assert.deepEqual(await launchDictation('1234','win32',run),{ok:true});assert.equal(runs,1);});

test('stop before injecting Win+H when composer lost focus during startup',async()=>{
 const {PassThrough}=require('node:stream');
 let sent='',checks=0;
 const run=(exe,args,opts,done)=>{
   const stdout=new PassThrough(),stdin=new PassThrough();
   stdin.on('data',v=>sent+=v);
   stdin.on('end',()=>done(Error('cancel')));
   setImmediate(()=>stdout.write('ready'));
   return {stdin,stdout};
 };
 const result=await launchDictation('1234','win32',run,()=>++checks===1);
 assert.equal(result.ok,false);assert.equal(sent.trim(),'cancel');assert.equal(checks,2);
});
