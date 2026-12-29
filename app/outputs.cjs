'use strict';
const fs=require('node:fs/promises');
const path=require('node:path');
const {randomUUID}=require('node:crypto');
const {visual}=require('./protocol.js');

function destination(downloads,custom){
  const base=custom||path.join(downloads,'Dotty');
  if(!path.isAbsolute(base)||path.resolve(base)!==base||path.parse(base).root===base||
     /[\u0000-\u001f\u202a-\u202e\u2066-\u2069]/u.test(base)||
     process.platform==='win32'&&(/^[\\/]{2}/.test(base)||base.slice(2).includes(':')))throw Error('directory');
  return path.join(base,'outputs');
}
async function directory(dir,create=false){
  if(create)await fs.mkdir(dir,{mode:0o700}).catch(e=>{if(e.code!=='EEXIST')throw e;});
  if(!(await fs.lstat(dir)).isDirectory()||await fs.realpath(dir)!==dir)throw Error('redirect');
}
async function store(downloads,custom,ext,bytes){
  if(!['pdf','txt','csv','xlsx','pptx','png','jpg'].includes(ext)||!Buffer.isBuffer(bytes)||!bytes.length||bytes.length>16*1024*1024)throw Error('output');
  return publish(downloads,custom,'outputs',ext,bytes);
}
async function saveRecipe(downloads,custom,recipe){
  const bytes=Buffer.from(JSON.stringify(require('./recipe.cjs').validate(recipe)));
  return publish(downloads,custom,'workflows','json',bytes);
}
async function publish(downloads,custom,folder,ext,bytes){
  const dir=path.join(path.dirname(destination(downloads,custom)),folder);
  if(!custom)await directory(downloads);
  await directory(path.dirname(dir),!custom);
  await directory(dir,true);
  const id=randomUUID(),temp=path.join(dir,'.'+id+'.tmp');
  const file=path.join(dir,'Dotty-'+new Date().toISOString().slice(0,10)+'-'+id.slice(0,8)+'.'+ext);
  const handle=await fs.open(temp,'wx',0o600);
  try{
    try{await handle.writeFile(bytes);await handle.sync();}finally{await handle.close();}
    await directory(dir);
    await fs.link(temp,file); // Publish the complete file only if the name is unused.
    return file;
  }finally{await fs.unlink(temp).catch(()=>{});}
}
function csv(raw){
  const card=visual(raw)?.item;
  if(card?.type!=='table')throw Error('table');
  function escape(v){
    let s=String(v);
    if(typeof v==='string'&&/^\s*[=+\-@＝＋－＠]/u.test(s))s="'"+s;
    return '"'+s.replaceAll('"','""')+'"';
  }
  return Buffer.from('\ufeff'+[card.columns,...card.rows].map(r=>r.map(escape).join(',')).join('\r\n')+'\r\n');
}
function documentText(raw){
  const card=visual(raw);
  if(!card)return raw;
  const {before,after,item}=card;
  let rows;
  switch(item.type){
    case 'scene3d':rows=item.objects.map(o=>o.label+' ('+o.shape+') '+o.at.join(', '));break;
    case 'bar':rows=item.bars.map(([k,v])=>k+'   '+v);break;
    case 'table':rows=[item.columns,...item.rows].map(row=>row.join('   |   '));break;
    case 'calculator':rows=[item.a+' '+item.op+' '+item.b];break;
    default:rows=(item.items||item.options).map(x=>'[ ] '+x);
  }
  return [before,item.title,...rows,after].filter(Boolean).join('\n');
}
async function pdf(BrowserWindow,raw){
  const w=new BrowserWindow({show:false,webPreferences:{contextIsolation:true,nodeIntegration:false,sandbox:true,
    webSecurity:true,devTools:false,partition:'dotty-print'}});
  try{
    w.webContents.setWindowOpenHandler(()=>({action:'deny'}));
    w.webContents.on('will-navigate',e=>e.preventDefault());
    await w.loadFile(path.join(__dirname,'print.html'));
    await w.webContents.executeJavaScript("document.querySelector('main').textContent="+JSON.stringify(documentText(raw))+";void 0");
    return await w.webContents.printToPDF({pageSize:'A4',printBackground:false});
  }finally{if(!w.isDestroyed())w.destroy();}
}
function pngCopy(nativeImage,bytes){
  if(bytes.length<33||bytes.length>12000000||bytes.subarray(0,16).toString('hex')!=='89504e470d0a1a0a0000000d49484452')throw Error('png');
  const width=bytes.readUInt32BE(16),height=bytes.readUInt32BE(20);
  if(!width||!height||width>8192||height>8192||width*height>12000000)throw Error('dimensions');
  const image=nativeImage.createFromBuffer(bytes);
  if(image.isEmpty()||image.getSize().width!==width||image.getSize().height!==height)throw Error('decode');
  return (width>1280?image.resize({width:1280,quality:'best'}):image).toPNG();
}
module.exports={saveRecipe,xlsx:require('./xlsx.cjs').xlsx,destination,directory,store,csv,documentText,pdf,pngCopy};
