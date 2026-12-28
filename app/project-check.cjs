'use strict';
const path=require('node:path');
const fs=require('node:fs/promises');
const {Script}=require('node:vm');

// Compile one selected CommonJS source file without loading it or its imports.
async function check(folder,file){
  if(!path.isAbsolute(folder)||!path.isAbsolute(file)||!/\.(?:js|cjs)$/i.test(file))throw Error('file');
  if(process.platform==='win32'&&(/^[\\/]{2}/.test(folder)||file.slice(2).includes(':')))throw Error('path');
  const root=await fs.realpath(folder),resolved=await fs.realpath(file);
  const relative=path.relative(root,resolved);
  if(!relative||relative.startsWith('..')||path.isAbsolute(relative)||path.resolve(file)!==resolved)throw Error('outside');
  const stat=await fs.lstat(file);
  if(!stat.isFile()||stat.nlink!==1||stat.size>262144)throw Error('file');
  const handle=await fs.open(file,'r');
  let text;
  try{
    const actual=await handle.stat();
    if(actual.dev!==stat.dev||actual.ino!==stat.ino||actual.size!==stat.size)throw Error('changed');
    const buffer=Buffer.alloc(stat.size);
    const result=await handle.read(buffer,0,stat.size,0);
    if(result.bytesRead!==stat.size)throw Error('changed');
    text=new TextDecoder('utf8',{fatal:true}).decode(buffer);
  }finally{await handle.close();}
  try{new Script(text,{filename:'selected.cjs',displayErrors:false});return true;}
  catch(e){if(e instanceof SyntaxError)return false;throw e;}
}
module.exports={check};
