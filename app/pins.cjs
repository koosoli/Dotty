'use strict';
const fs=require('node:fs/promises');
const path=require('node:path');
const {randomUUID}=require('node:crypto');

function createBoard(profile,storage){
  const file=path.join(profile,'dotty-pins-v1.bin');
  async function requireStorage(){
    if(!await storage.isAsyncEncryptionAvailable()||(process.platform==='linux'&&storage.getSelectedStorageBackend?.()==='basic_text'))throw Error('locked');
  }
  const valid=text=>typeof text==='string'&&text.trim().length>0&&text.length<=12000;
  async function list(){
    await requireStorage();
    let stat;
    try{stat=await fs.lstat(file);}catch(e){if(e.code==='ENOENT')return [];throw e;}
    if(!stat.isFile()||stat.nlink!==1||stat.size>1048576)throw Error('invalid');
    const {result}=await storage.decryptStringAsync(await fs.readFile(file));
    const data=JSON.parse(result);
    if(data.v!==1||!Array.isArray(data.items)||data.items.length>12||!data.items.every(valid))throw Error('invalid');
    return data.items;
  }
  async function save(items){
    await requireStorage();
    if(!items.length){await fs.unlink(file);return;}
    const bytes=await storage.encryptStringAsync(JSON.stringify({v:1,items}));
    if(!bytes.length||bytes.length>1048576)throw Error('size');
    const temp=file+'.'+randomUUID();
    try{
      await fs.writeFile(temp,bytes,{flag:'wx',mode:0o600,flush:true});
      await fs.rename(temp,file);
    }finally{await fs.unlink(temp).catch(()=>{});}
  }
  async function add(text){
    if(!valid(text))throw Error('invalid');
    const items=await list();
    if(items.includes(text))return;
    if(items.length>=12)throw Error('full');
    await save([text,...items]);
  }
  async function remove(index,text){
    const items=await list();
    if(!Number.isInteger(index)||index<0||index>=items.length||items[index]!==text)throw Error('changed');
    items.splice(index,1);
    await save(items);
  }
  return {add,list,remove};
}
module.exports={createBoard};
