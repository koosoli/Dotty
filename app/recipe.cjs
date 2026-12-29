'use strict';
const fs=require('node:fs/promises');
const path=require('node:path');
const images=require('./image-copy.cjs');
const outputs=require('./outputs.cjs');

function validate(r){
  if(!r||Object.keys(r).sort().join()!=='edge,format,mode,v'||r.v!==1||
     ![256,640,1280].includes(r.edge)||!['jpg','png'].includes(r.format)||
     !['full','square','wide'].includes(r.mode))throw Error('recipe');
  return {v:1,mode:r.mode,edge:r.edge,format:r.format};
}

async function load(dir,file){
  if(path.dirname(file)!==dir||!/^Dotty-\d{4}-\d\d-\d\d-[a-f0-9]{8}\.json$/.test(path.basename(file)))throw Error('path');
  await outputs.directory(dir);
  const stat=await fs.lstat(file);
  if(!stat.isFile()||stat.size>256||await fs.realpath(file)!==file)throw Error('recipe');
  const handle=await fs.open(file,'r');
  try{
    const data=Buffer.alloc(257);
    const {bytesRead}=await handle.read(data,0,data.length,0);
    if(bytesRead!==stat.size||(await handle.stat()).ino!==stat.ino)throw Error('changed');
    return validate(JSON.parse(data.toString('utf8',0,bytesRead)));
  }finally{await handle.close();}
}

async function workflow({downloads,root,nativeImage,tr,ask,pick,reveal}){
  const target=outputs.destination(downloads,root);
  const dir=path.join(path.dirname(target),'workflows');
  const cancel=tr('Cancel','Abbrechen');
  const choose=async(message,options,detail='')=>{
    const {response}=await ask({title:'Dotty',message,detail,buttons:[...options,cancel],
      cancelId:options.length,defaultId:options.length,noLink:true});
    return response>=0&&response<options.length?response:-1;
  };
  const modes=['full','square','wide'],labels=[tr('Full image','Ganzes Bild'),'1:1','16:9'];
  const summary=r=>labels[modes.indexOf(r.mode)]+' · max '+r.edge+' px · '+r.format.toUpperCase();
  const action=await choose(tr('Image recipe','Bildrezept'),[tr('Create','Erstellen'),tr('Reuse','Wiederverwenden')]);
  if(action<0)return;
  if(action===0){
    const mode=modes[await choose(tr('Centered crop','Mittiger Zuschnitt'),labels)];
    if(!mode)return;
    const edge=[256,640,1280][await choose(tr('Longest edge','Längste Seite'),['256 px','640 px','1280 px'])];
    if(!edge)return;
    const format=['png','jpg'][await choose(tr('Format','Format'),['PNG','JPEG'])];
    if(!format)return;
    const recipe=validate({v:1,mode,edge,format});
    if(await choose(summary(recipe),[tr('Save recipe','Rezept speichern')],dir)!==0)return;
    reveal(await outputs.saveRecipe(downloads,root,recipe));
    return;
  }
  const saved=await pick({defaultPath:dir,properties:['openFile'],filters:[{name:'Dotty',extensions:['json']}]});
  if(saved.canceled||saved.filePaths.length!==1)return;
  const r=await load(dir,saved.filePaths[0]);
  const selection=await pick({title:summary(r)+' · 1–4',properties:['openFile','multiSelections'],
    filters:[{name:'PNG / JPEG',extensions:['png','jpg','jpeg']}]});
  if(selection.canceled)return;
  const files=selection.filePaths;
  if(!files.length||files.length>4||new Set(files).size!==files.length)throw Error('selection');
  const batch=[];
  for(const file of files){
    if(!path.isAbsolute(file)||path.resolve(file)!==file||/[\x00-\x1f\u202a-\u202e\u2066-\u2069]/u.test(file))throw Error('path');
    const data=await images.readImage(file);
    images.bounds(images.dimensions(data),r.mode);
    batch.push(data);
  }
  const warning=r.format==='jpg'?tr('JPEG loses transparency.','JPEG entfernt Transparenz.'):'';
  if(await choose(summary(r),[tr('Save copies','Kopien speichern')],
    files.join('\n')+'\n\n→ '+target+'\n'+warning)!==0)return;
  const copies=[];
  for(const data of batch)copies.push(await images.convertApproved(nativeImage,data,r.mode,r.format,r.edge));
  let last;
  for(const bytes of copies)last=await outputs.store(downloads,root,r.format,bytes);
  reveal(last);
}
module.exports={validate,load,workflow};
