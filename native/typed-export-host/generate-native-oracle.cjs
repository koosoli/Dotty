'use strict';
// Test-only original JS/WASM reference, no Electron or browser required.
const fs=require('node:fs'),path=require('node:path'),zlib=require('node:zlib'),assert=require('node:assert/strict');
const app=path.resolve(process.argv[2]),out=path.resolve(process.argv[3]);const core=require(path.join(app,'core.cjs')),calls=[];
for(const method of ['loadCore','transientCore']){const original=core[method];core[method]=()=>{const e=original(),wrapped={...e};for(const key of ['dotty_document_text','dotty_csv_table','dotty_xlsx_rows','dotty_pptx_slides','dotty_office_archive']){const fn=e[key];if(typeof fn!=='function')continue;wrapped[key]=(src,n,dst,cap)=>{const input=Buffer.from(new Uint8Array(e.memory.buffer,src,n));const length=Number(fn(src,n,dst,cap));const output=Buffer.from(new Uint8Array(e.memory.buffer,dst,length));calls.push({name:key,input:input.toString('base64'),cap,output:output.toString('base64')});return length;};}return wrapped;};}
const {documentText}=require(path.join(app,'document-text.cjs')), {csv}=require(path.join(app,'csv.cjs')), {xlsx}=require(path.join(app,'xlsx.cjs')), {pptx}=require(path.join(app,'pptx.cjs'));
const images=require(path.join(app,'image-copy.cjs'));const fence=(kind,item)=>'before\n```dotty-'+kind+'\n'+JSON.stringify(item)+'\n```\nafter';
const table=fence('visual',{v:1,type:'table',title:'Synthetic report',columns:['Label','Value'],rows:[['\u00e9',3],[' =2+2',-1],['\ud83d\ude42',0]]});
const deck=fence('slides',{v:1,slides:[{title:'Synthetic slides',points:['One','Two & three']},{title:'Second',points:['Chart','Example']}]});
function record(kind,raw,fn){const start=calls.length;const bytes=Buffer.from(fn(raw));const frames=calls.slice(start);assert(frames.length>0,kind+' native oracle frame');return{kind,raw,bytes:bytes.toString('base64'),calls:frames};}
const records=[record('txt',table,documentText),record('csv',table,csv),record('xlsx',table,xlsx),record('pptx',deck,pptx)];
for(let n=1;n<=8;n++){const raw=fence('slides',{v:1,slides:Array.from({length:n},(_,i)=>({title:'Slide '+(i+1),points:['First & second','Point '+i]}))});records.push(record('pptx',raw,pptx));}
for(let n=1;n<=5;n++){const raw=fence('visual',{v:1,type:'table',title:'Table '+n,columns:Array.from({length:n},(_,i)=>'Column '+i),rows:Array.from({length:3},(_,j)=>Array.from({length:n},(_,i)=>i%2===0?'=literal '+j:j*17.5-i))});records.push(record('xlsx',raw,xlsx));}
function chunk(tag,data=Buffer.alloc(0)){const body=Buffer.concat([Buffer.from(tag,'ascii'),data]),out=Buffer.alloc(body.length+8);out.writeUInt32BE(data.length);body.copy(out,4);out.writeUInt32BE(zlib.crc32(body),body.length+4);return out;}
function png(w,h){const header=Buffer.alloc(13);header.writeUInt32BE(w);header.writeUInt32BE(h,4);header[8]=8;header[9]=2;const row=Buffer.alloc(w*3+1);for(let i=1;i<row.length;i+=3){row[i]=132;row[i+1]=80;row[i+2]=221;}return Buffer.concat([Buffer.from('89504e470d0a1a0a','hex'),chunk('IHDR',header),chunk('IDAT',zlib.deflateSync(Buffer.concat(Array(h).fill(row)))),chunk('IEND')]);}
const pngMeta=[png(360,240),png(240,360)].map(b=>({bytes:b.toString('base64'),dimensions:images.dimensions(b),area:images.bounds(images.dimensions(b),'wide')}));
fs.writeFileSync(out,JSON.stringify({records,pngMeta,imageMatrix:[],recipeBytes:Buffer.from(JSON.stringify({v:1,mode:'wide',edge:256,format:'png'})).toString('base64')},null,2));
