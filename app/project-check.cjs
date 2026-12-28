'use strict';
const path=require('node:path');
const fs=require('node:fs/promises');
const {Script}=require('node:vm');

// Compile one selected CommonJS source file without loading it or its imports.
async function readSource(folder,file){
  if(!path.isAbsolute(folder)||!path.isAbsolute(file)||!/\.(?:js|cjs|mjs|ts|json)$/i.test(file))throw Error('file');
  if(process.platform==='win32'&&(/^[\\/]{2}/.test(folder)||file.slice(2).includes(':')))throw Error('path');
  if(process.platform==='win32'&&/^[\\/]{2}/.test(file))throw Error('remote');
  const lexical=path.relative(folder,file);
  if(!lexical||path.isAbsolute(lexical)||lexical.split(path.sep).includes('..'))throw Error('outside');
  const root=await fs.realpath(folder);
  if(root!==path.resolve(folder)||root===path.parse(root).root)throw Error('root');
  const parts=path.relative(root,file).split(path.sep);
  if(parts.some(p=>!p||p.startsWith('.')||p==='node_modules'||/[\u0000-\u001f\u202a-\u202e\u2066-\u2069]/u.test(p)))throw Error('path');
  const resolved=await fs.realpath(file);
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
    text=new TextDecoder('utf8',{fatal:true,ignoreBOM:true}).decode(buffer);
    if(text.includes('\0'))throw Error('binary');
  }finally{await handle.close();}
  return {text,mode:stat.mode&0o777,relative};
}
async function check(folder,file){
  const {text}=await readSource(folder,file);
  try{new Script(text,{filename:'selected.cjs',displayErrors:false});return true;}
  catch(e){if(e instanceof SyntaxError)return false;throw e;}
}
module.exports={check,readSource};
