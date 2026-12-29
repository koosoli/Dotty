 'use strict';
const fs=require('node:fs'),path=require('node:path'),vm=require('node:vm'),crypto=require('node:crypto'),assert=require('node:assert/strict');
const [app,out,oracle]=process.argv.slice(2);if(!app||!out)throw Error('app output [oracle]');
const pins={'xlsx.cjs':'94a41ed89dcef285fecf80537040ee14c7867fd6b5a74e251ee8ac59d0bdae14','pptx.cjs':'e79d3daa1dcb2c2c9d91231dde67562c2c06b3d4b71957798d54692ede8cc4b8','office-zip-reference.cjs':'2af50058b2f2259f15c6eb5f79fec65539eed949f9b827ca02db0ddf3431894b'};
function pinned(n){const data=fs.readFileSync(path.join(app,n));assert.equal(crypto.createHash('sha256').update(data).digest('hex'),pins[n]);return data.toString('utf8');}
function load(n){const module={exports:{}};vm.runInNewContext(pinned(n),{module,exports:module.exports,require:p=>p==='./office-zip.cjs'?{archive:x=>x}:['./protocol.js','./xlsx-rows.cjs','./pptx-slides.cjs'].includes(p)?{}:(()=>{throw Error('Unexpected dependency '+p)})()});return module.exports;}
const xlsx=load('xlsx.cjs'),pptx=load('pptx.cjs');pinned('office-zip-reference.cjs');
const marker='DOTTY_DYNAMIC_ROWS_0123456789',slide=i=>'DOTTY_DYNAMIC_SLIDE_'+i+'_0123456789';
const variants=[xlsx.packRows(marker)];for(let n=1;n<=8;n++)variants.push(pptx.packSlides(Array(n).fill({}),Array.from({length:n},(_,i)=>slide(i))));
const strings=[],ids=new Map(),entries=[],ranges=[];
function id(s){assert(!/[^\x00-\x7f]/.test(s));if(!ids.has(s)){ids.set(s,strings.length);strings.push(s);}return ids.get(s);}
for(let [n,v] of variants.entries()){let start=entries.length;for(let [name,xml]of Object.entries(v)){let m=xml.match(/DOTTY_DYNAMIC_(?:ROWS|SLIDE_(\d+))_0123456789/),pre=xml,post='',slot=0;if(m){[pre,post]=xml.split(m[0]);slot=n?Number(m[1])+1:1;assert(slot<=Math.max(1,n));}entries.push(id(name),id(pre),id(post),slot);}ranges.push(start/4,(entries.length-start)/4);}
let pool='',segments=[],meta=[];
for(let s of strings){const first=segments.length/2;let at=0;while(at<s.length){let best=-1,n=0,needle=s.slice(at,at+16);if(needle.length===16)for(let k=pool.indexOf(needle);k>=0;k=pool.indexOf(needle,k+1)){let len=16;while(at+len<s.length&&k+len<pool.length&&s[at+len]===pool[k+len])len++;if(len>n){best=k;n=len;}}
 if(!n){best=pool.length;pool+=s[at];n=1;}if(segments.length/2>first&&segments.at(-2)+segments.at(-1)===best)segments[segments.length-1]+=n;else segments.push(best,n);at+=n;}
 const count=segments.length/2-first;meta.push(first,count,s.length);let rebuild='';for(let i=first;i<first+count;i++)rebuild+=pool.slice(segments[2*i],segments[2*i]+segments[2*i+1]);assert.equal(rebuild,s);
}
assert(pool.length<65536&&segments.every(x=>x<=65535)&&meta.every(x=>x<=65535)&&entries.every(x=>x<=65535));
function arr(name,type,data){return '    let '+name+':['+type+';'+data.length+']=['+data.join(',')+'];\n';}
const body=fs.readFileSync(path.join(__dirname,'office-template.body.blood'),'utf8'),table=arr('pool','u8',Array.from(Buffer.from(pool,'ascii')))+arr('segments','u16',segments)+arr('meta','u16',meta)+arr('entries','u16',entries)+arr('ranges','u16',ranges);
assert.equal(body.split('    // GENERATED_TABLES').length,2);fs.writeFileSync(out,body.replace('    // GENERATED_TABLES',table));
console.log('Fixed static plan: '+pool.length+' pool bytes, '+segments.length/2+' segments, '+strings.length+' strings, '+entries.length/4+' entries, '+(pool.length+2*(segments.length+meta.length+entries.length+ranges.length))+' table bytes; 9 variants');
if(!oracle)process.exit(0);
function frame(parts){let bytes=22,items=[];for(let [name,xml] of Object.entries(parts)){const n=Buffer.from(name,'ascii'),b=Buffer.from(xml,'utf8');bytes+=76+2*n.length+b.length;const header=Buffer.alloc(6);header.writeUInt16LE(n.length,0);header.writeUInt32LE(b.length,2);items.push(header,n,b);}return bytes<=65536?Buffer.concat(items):null;}
const ref=require(path.resolve(app,'office-zip-reference.cjs'));let state=0x9b2d67c1;const rand=()=>{state^=state<<13;state^=state>>>17;state^=state<<5;return state>>>0;};const cases=[];
function add(kind,parts,native){let expected=frame(parts),zip=expected?ref.archive(parts):null;cases.push({kind,input:native.toString('base64'),frame:expected?.toString('base64')||null,zip:zip?.toString('base64')||null});}
for(let n=0;n<9;n++)for(let j=0;j<90;j++){const text=(i)=>{let l=j<6?[0,1,16,128,5000,65000][j]:(rand()%6000);let block='<r>Aé&amp;'+i+'𐐷</r>';return block.repeat(Math.floor(l/block.length)).concat('x'.repeat(l%block.length));};
 if(n===0){let s=text(0);add(1,xlsx.packRows(s),Buffer.from(s));}
 else{let pages=Array.from({length:n},(_,i)=>text(i)||'x');let chunks=[];for(let s of pages){let b=Buffer.from(s),len=Buffer.alloc(4);len.writeUInt32LE(b.length);chunks.push(len,b);}add(2,pptx.packSlides(Array(n).fill({}),pages),Buffer.concat(chunks));}
}
fs.writeFileSync(oracle,JSON.stringify({pins,cases,tableBytes:pool.length+2*(segments.length+meta.length+entries.length+ranges.length)}));console.log('Exact original pack/frame/ZIP oracle '+cases.length+' cases');
