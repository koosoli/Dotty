'use strict';
const fs=require('node:fs'),path=require('node:path'),crypto=require('node:crypto'),assert=require('node:assert/strict'),zlib=require('node:zlib');
const {app,nativeImage,BrowserWindow}=require('electron'),root=__dirname;
const profile=path.join(root,'synthetic-profile');fs.mkdirSync(profile,{recursive:true});app.setName('NativeExportContractAudit');app.setPath('userData',profile);
const core=require('./app/core.cjs'),calls=[];
for(const fn of ['loadCore','transientCore']){
 const old=core[fn];core[fn]=()=>{
  const e=old(),wrapped={...e};
  for(const key of ['dotty_document_text','dotty_csv_table','dotty_xlsx_rows','dotty_pptx_slides','dotty_office_archive']){
   const f=e[key];if(typeof f!=='function')continue;
   wrapped[key]=(src,n,dst,cap)=>{
    const input=Buffer.from(new Uint8Array(e.memory.buffer,src,n));
    const length=Number(f(src,n,dst,cap)),output=Buffer.from(new Uint8Array(e.memory.buffer,dst,length));
    calls.push({name:key,input:input.toString('base64'),cap,length,output:output.toString('base64')});return length;
   };
  }
  return wrapped;
 };
}
const outputs=require('./app/outputs.cjs'),images=require('./app/image-copy.cjs'),recipes=require('./app/recipe.cjs'),protocol=require('./app/protocol.js');
const fence=(kind,item)=>'before\n```dotty-'+kind+'\n'+JSON.stringify(item)+'\n```\nafter';
const table=fence('visual',{v:1,type:'table',title:'Synthetic report',columns:['Label','Value'],rows:[['é',3],[' =2+2',-1],['🙂',0],['& <not allowed>',5]].slice(0,3)});
const deck=fence('slides',{v:1,slides:[{title:'Synthetic slides',points:['One','Two & three']},{title:'Second',points:['Chart','Example']}]});
function chunk(tag,data=Buffer.alloc(0)){const body=Buffer.concat([Buffer.from(tag,'ascii'),data]),out=Buffer.alloc(body.length+8);out.writeUInt32BE(data.length);body.copy(out,4);out.writeUInt32BE(zlib.crc32(body),body.length+4);return out;}
function png(w,h){const header=Buffer.alloc(13);header.writeUInt32BE(w);header.writeUInt32BE(h,4);header[8]=8;header[9]=2;const row=Buffer.alloc(w*3+1);for(let i=1;i<row.length;i+=3){row[i]=132;row[i+1]=80;row[i+2]=221;}return Buffer.concat([Buffer.from('89504e470d0a1a0a','hex'),chunk('IHDR',header),chunk('IDAT',zlib.deflateSync(Buffer.concat(Array(h).fill(row)))),chunk('IEND')]);}
function record(kind,bytes,start,raw=null){return{kind,raw,bytes:bytes.toString('base64'),sha256:crypto.createHash('sha256').update(bytes).digest('hex'),calls:calls.slice(start)};}
app.whenReady().then(()=>{
 const records=[];
 for(const [kind,raw,fn] of [['txt',table,r=>Buffer.from(outputs.documentText(r))],['csv',table,outputs.csv],['xlsx',table,outputs.xlsx],['pptx',deck,require('./app/pptx.cjs').pptx]]){
  const start=calls.length;records.push(record(kind,fn(raw),start,raw));
 }
 const sources=[png(360,240),png(240,360)],recipe=recipes.validate({v:1,mode:'wide',edge:256,format:'png'});
 const preview=outputs.pngCopy(nativeImage,sources[0]);
 const converted=sources.map(b=>images.convert(nativeImage,b,recipe.mode,recipe.format,recipe.edge));
 const pngMeta=sources.map(b=>({bytes:b.toString('base64'),dimensions:images.dimensions(b),area:images.bounds(images.dimensions(b),recipe.mode)}));
 const previewMeta={bytes:preview.toString('base64'),size:nativeImage.createFromBuffer(preview).getSize()};
 const conversionMeta=converted.map(b=>({bytes:b.toString('base64'),size:nativeImage.createFromBuffer(b).getSize()}));
 const imageMatrix=[];
 for(let index=0;index<sources.length;index++)for(const mode of ['full','square','wide'])for(const edge of [256,640,1280])for(const format of ['png','jpg']){
  const b=images.convert(nativeImage,sources[index],mode,format,edge);
  imageMatrix.push({index,mode,edge,format,bytes:b.toString('base64'),size:nativeImage.createFromBuffer(b).getSize()});
 }
 assert.equal(BrowserWindow.getAllWindows().length,0);
 fs.writeFileSync(path.join(root,'oracle.json'),JSON.stringify({records,recipe,recipeBytes:Buffer.from(JSON.stringify(recipe)).toString('base64'),pngMeta,previewMeta,conversionMeta,imageMatrix,windowCount:0},null,2));app.quit();
}).catch(e=>{console.error(e);app.exit(1);});
