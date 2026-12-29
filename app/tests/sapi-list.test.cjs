'use strict';
const test=require('node:test'),assert=require('node:assert/strict');
const {parse,createParityList}=require('../sapi-list.cjs');
function frame(voices){
 const h=Buffer.alloc(6);h.write('DSV1',0);h.writeUInt16LE(voices.length,4);
 const parts=[h];
 for(const v of voices){const a=Buffer.from(v.name),b=Buffer.from(v.lang),n=Buffer.alloc(4);n.writeUInt16LE(a.length,0);n.writeUInt16LE(b.length,2);parts.push(n,a,b);}
 return Buffer.concat(parts);
}
test('bounded protocol preserves UTF8 name, order, duplicate labels and exact bytes',()=>{
 const list=[{name:'Voice Demo äé',lang:'de-DE'},{name:'Voice Demo äé',lang:'fr-FR'},{name:'English Demo',lang:'en-US'}];
 const body=frame(list);
 assert.deepEqual(parse(body),list);
 assert.deepEqual(parse(frame([])),[]);
 for(let i=0;i<body.length;i++)assert.equal(parse(body.subarray(0,i)),null,'truncated '+i);
 assert.equal(parse(Buffer.concat([body,Buffer.alloc(1)])),null);
 const invalid=frame([{name:'ok',lang:'en-US'}]);
 invalid[10]=0xff;assert.equal(parse(invalid),null);
 assert.equal(parse(frame([{name:'a\u0000b',lang:'en-US'}])),null);
 assert.equal(parse(frame([{name:'',lang:'en-US'}])),null);
 assert.equal(parse(frame([{name:'Voice',lang:'../../bad'}])),null);
 assert.equal(parse(frame([{name:'a'.repeat(2049),lang:'en-US'}])),null);
 assert.equal(parse(frame(Array.from({length:129},()=>({name:'Voice',lang:'en-US'})))),null);
});
test('native list must match reference initially and after any list change',async()=>{
 const A=[{name:'A',lang:'en-US'}],B=[{name:'B',lang:'de-DE'}],AB=[...A,...B];
 let candidate=A,current=A,nativeCalls=0,referenceCalls=0;
 const list=createParityList({native:async()=>{nativeCalls++;return candidate;},reference:async()=>{referenceCalls++;return current;}});
 assert.deepEqual(await list(),A);assert.equal(referenceCalls,1);
 assert.deepEqual(await list(),A);assert.equal(referenceCalls,1);assert.equal(nativeCalls,2);
 candidate=AB;assert.deepEqual(await list(),A);assert.equal(referenceCalls,2,'mismatch must use reference');
 current=AB;assert.deepEqual(await list(),AB);assert.equal(referenceCalls,3);
 assert.deepEqual(await list(),AB);assert.equal(referenceCalls,3);
 candidate=[...AB].reverse();assert.deepEqual(await list(),AB);assert.equal(referenceCalls,4,'order must be checked');
 candidate=null;assert.deepEqual(await list(),AB);assert.equal(referenceCalls,5);
 current=null;assert.deepEqual(await list(),[]);assert.equal(referenceCalls,6);
});
test('concurrent list calls coalesce and return independent arrays',async()=>{
 const expected=[{name:'Voice',lang:'en-US'}];let nativeCalls=0,referenceCalls=0;
 const list=createParityList({native:async()=>{nativeCalls++;return expected;},reference:async()=>{referenceCalls++;return expected;}});
 const [a,b]=await Promise.all([list(),list()]);
 assert.deepEqual(a,b);assert.equal(nativeCalls,1);assert.equal(referenceCalls,1);
 a[0].name='changed';assert.equal(b[0].name,'Voice');assert.equal(expected[0].name,'Voice');
});

test('periodic same-token revalidation and explicit engine failure invalidation',async()=>{
 const expected=[{name:'Voice',lang:'en-US'}];let time=10,calls=0;
 const list=createParityList({native:async()=>expected,reference:async()=>{calls++;return expected;},clock:()=>time,ttl:100});
 await list();assert.equal(calls,1);
 time=109;await list();assert.equal(calls,1);
 time=110;await list();assert.equal(calls,2);
 list.invalidate();await list();assert.equal(calls,3);
 time=9;await list();assert.equal(calls,4);
});

const fs=require('node:fs/promises'),os=require('node:os'),path=require('node:path');
const {createHash}=require('node:crypto');
const {createNativeList,verifyHelper,listNative}=require('../sapi-list.cjs');
const appVersion=require('../package.json').version;
const archiveSha='99ce754484151e748bb0a02d67c5e2889c25ba56f1b1a805a28bc4d96d3f3cbb';
function syntheticPE(){
 const out=Buffer.alloc(128);out.write('MZ');out.writeUInt32LE(64,0x3c);out.write('PE\x00\x00',64,'latin1');out.writeUInt16LE(0x8664,68);
 return out;
}
function metadata(data,version=appVersion){
 return {schema:1,helper:'dotty-sapi-list.exe',appVersion:version,size:data.length,
  sha256:createHash('sha256').update(data).digest('hex'),sourceSha256:'0'.repeat(64),
  compilerArchiveSha256:archiveSha,compilerVersion:'blood 0.0.26 (#fixture)'};
}
test('missing, corrupt or stale helper cannot spawn; packaged hash must match exactly',async t=>{
 const base=await fs.realpath(process.env.DOTTY_SAPI_TEST_TMP||os.tmpdir());
 const dir=await fs.mkdtemp(path.join(base,'dotty-sapi-'));
 t.after(async()=>{const target=await fs.realpath(dir);if(path.dirname(target)!==base||!path.basename(target).startsWith('dotty-sapi-'))throw Error('unexpected fixture directory');await fs.rm(target,{recursive:true,force:true});});
 const exe=path.join(dir,'dotty-sapi-list.exe'),manifest=path.join(dir,'dotty-sapi-list.integrity.json');
 const bytes=syntheticPE(),expected=[{name:'Voice',lang:'en-US'}];
 let spawned=0;
 const native=createNativeList({directory:dir,version:appVersion,platform:'win32',launch:async()=>{spawned++;return expected;}});
 assert.equal(await native(),null);assert.equal(spawned,0,'missing helper or integrity file');
 await fs.writeFile(exe,bytes);
 assert.equal(await native(),null);assert.equal(spawned,0,'missing manifest');
 await fs.writeFile(manifest,JSON.stringify(metadata(bytes,'0.0.0')));
 assert.equal(await native(),null);assert.equal(spawned,0,'previous package version');
 await fs.writeFile(manifest,JSON.stringify(metadata(bytes)));
 assert.deepEqual(await native(),expected);assert.equal(spawned,1);
 const changed=Buffer.from(bytes);changed[127]^=1;await fs.writeFile(exe,changed);
 assert.equal(await native(),null);assert.equal(spawned,1,'same-size altered executable');
 const list=createParityList({native,reference:async()=>expected});
 assert.deepEqual(await list(),expected);assert.equal(spawned,1,'fall back to System.Speech');
 await fs.writeFile(exe,bytes);
 await fs.writeFile(manifest,JSON.stringify({...metadata(bytes),compilerArchiveSha256:'f'.repeat(64)}));
 assert.equal(await native(),null);assert.equal(spawned,1,'unrecognised compiler artifact');
 await fs.writeFile(manifest,JSON.stringify({...metadata(bytes),helper:'../../bad.exe'}));
 assert.equal(await native(),null);assert.equal(spawned,1,'manifest cannot choose an executable path');
 await fs.writeFile(manifest,JSON.stringify({...metadata(bytes),size:1024*1024}));
 assert.equal(await native(),null);assert.equal(spawned,1,'manifest may not expand file bound');
 await fs.writeFile(manifest,Buffer.alloc(4097));
 assert.equal(await native(),null);assert.equal(spawned,1,'oversized manifest');
 const bad=Buffer.alloc(128);await fs.writeFile(exe,bad);await fs.writeFile(manifest,JSON.stringify(metadata(bad)));
 assert.equal(await native(),null);assert.equal(spawned,1,'non-PE bytes');
});
test('native loader rejects redirected executable file even when target hash matches',async t=>{
 const base=await fs.realpath(process.env.DOTTY_SAPI_TEST_TMP||os.tmpdir());
 const dir=await fs.mkdtemp(path.join(base,'dotty-sapi-'));
 t.after(async()=>{const target=await fs.realpath(dir);if(path.dirname(target)!==base||!path.basename(target).startsWith('dotty-sapi-'))throw Error('unexpected fixture directory');await fs.rm(target,{recursive:true,force:true});});
 const data=syntheticPE(),target=path.join(dir,'target.exe'),link=path.join(dir,'dotty-sapi-list.exe');
 await fs.writeFile(target,data);
 await fs.writeFile(path.join(dir,'dotty-sapi-list.integrity.json'),JSON.stringify(metadata(data)));
 try{await fs.symlink(target,link,'file');}catch(e){if(['EPERM','EACCES'].includes(e.code))return t.skip('file symlink not available');throw e;}
 assert.equal(await verifyHelper(dir,appVersion),null);
});
test('same-account Windows voice labels and selected voice match actual System.Speech', {
 skip:process.platform!=='win32'||process.env.DOTTY_TEST_SAPI!=='1'
},async t=>{
 const directory=process.env.DOTTY_SAPI_PACKAGE_APP||path.dirname(require.resolve('../sapi-list.cjs'));
 if(!await verifyHelper(directory,appVersion))return t.skip('optional verified helper not packaged');
 const system=require('../local-speech.cjs');const native=createNativeList({directory,version:appVersion});
 const expected=await system.listSystem();
 const actual=await native();
 assert.ok(expected!==null&&actual!==null,'installed voice lists must be available');
 assert.deepEqual(actual,expected);
 const guarded=createParityList({native,reference:system.listSystem});
 assert.deepEqual(await guarded(),expected);
 assert.deepEqual(await guarded(),expected);
 for(const language of ['de','en','fr'])for(const preferred of [undefined,expected[0]?.name,'missing']){
   assert.deepEqual(system.selectVoice(actual,language,preferred),system.selectVoice(expected,language,preferred));
 }
});
