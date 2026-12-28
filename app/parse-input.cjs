'use strict';
// Fixed worker. Never evaluate selected content, resolve imports or load project config.
const {readFileSync}=require('node:fs');
const {stripTypeScriptTypes}=require('node:module');
try{
  const bytes=readFileSync(0);
  if(bytes.length>262144)throw Error('size');
  const source=new TextDecoder('utf-8',{fatal:true}).decode(bytes);
  if(process.argv[2]==='json')JSON.parse(source);
  else if(process.argv[2]==='ts')stripTypeScriptTypes(source,{mode:'strip'});
  else throw Error('format');
}catch(err){
  console.error(err.code==='ERR_UNSUPPORTED_TYPESCRIPT_SYNTAX'?'Unsupported TypeScript construct':'Invalid input');
  process.exitCode=1;
}
