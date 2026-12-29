'use strict';
// The parent owns the private stdio pipes. No listener, network, console logging or file arguments.
const {timingSafeEqual}=require('node:crypto');
const {spawn}=require('node:child_process');
const path=require('node:path');
const root=path.resolve(__dirname,'..');
const version=require('../app/package.json').version;
function valid(expected,provided){
  return typeof expected==='string'&&typeof provided==='string'&&/^[a-f0-9]{64}$/.test(expected)&&
    /^[a-f0-9]{64}$/.test(provided)&&timingSafeEqual(Buffer.from(expected),Buffer.from(provided));
}
function server(secret,allowTests=false){
  let authenticated=false,ready=false,job=null;
  const tools=[['dotty_info','Version, platform and local pack integrity. No live account data.'],
    ['dotty_fixture','Simulate long German text segmentation. No audio or network.']];
  if(allowTests)tools.push(['dotty_tests','Run the approved offline regression suite in this checkout.']);
  const stop=()=>{if(job)job.child.kill();};
  async function dispatch(msg){
    if(msg?.jsonrpc!=='2.0')return null;
    const {id,method,params={}}=msg;
    const error=(code,message)=>({jsonrpc:'2.0',id,error:{code,message}});
    const result=value=>({jsonrpc:'2.0',id,result:value});
    if(method==='notifications/initialized'&&authenticated){ready=true;return null;}
    if(method==='notifications/cancelled'&&ready&&job&&params?.requestId===job.id){stop();return null;}
    if(typeof id!=='number'&&typeof id!=='string')return null;
    if(method==='initialize'&&!authenticated){
      if(!valid(secret,params?._meta?.dottyToken))return error(-32001,'Unauthorized');
      authenticated=true;
      return result({protocolVersion:'2025-06-18',capabilities:{tools:{}},serverInfo:{name:'dotty-local',version}});
    }
    if(!ready)return error(-32001,'Unauthorized');
    if(method==='ping')return result({});
    if(method==='tools/list')return result({tools:tools.map(([name,description])=>({name,description,
      inputSchema:{type:'object',properties:{},additionalProperties:false}}))});
    if(method!=='tools/call')return error(-32601,'Unsupported method');
    const name=params?.name,args=params?.arguments;
    if(!tools.some(([key])=>key===name)||args!==undefined&&(!args||typeof args!=='object'||Array.isArray(args)||Object.keys(args).length))
      return error(-32602,'Unsupported tool or arguments');
    const output=value=>result({content:[{type:'text',text:JSON.stringify(value)}]});
    if(name==='dotty_info')return output({version,platform:process.platform,
      nanoVerified:!!await require('../app/neural.cjs').verified(),liveState:process.platform==='win32'&&process.env.APPDATA
        ? require('../app/live.cjs').read(path.join(process.env.APPDATA,'Dotty')) : 'unavailable'});
    if(name==='dotty_fixture'){
      const {segments,eligible}=require('../app/neural.cjs');
      const pieces=segments('**Hallo**. Test Nummer 42. '.repeat(22));
      return output({parts:pieces.length,eligible:pieces.every(s=>eligible(s,{language:'de',speechEngine:'auto'}))});
    }
    if(job)return error(-32002,'Busy');
    const start=Date.now();
    const isolation=process.allowedNodeEnvironmentFlags.has('--test-isolation')?'--test-isolation=none':'--experimental-test-isolation=none';
    const child=spawn(process.execPath,['--test',isolation,'app/tests/dot-bridge.test.cjs','app/tests/project-check.test.cjs','app/tests/protocol.test.cjs'],{
      cwd:root,stdio:'ignore',shell:false,windowsHide:true,timeout:15000,
      env:{SystemRoot:process.env.SystemRoot||'',TEMP:require('node:os').tmpdir(),TMP:require('node:os').tmpdir()}});
    job={id,child};
    try{
      const exit=await new Promise(resolve=>{child.once('error',()=>resolve(null));child.once('close',resolve);});
      return output({exit,durationMs:Date.now()-start,ok:exit===0});
    }finally{job=null;}
  }
  return {dispatch,stop};
}
module.exports={server};
if(require.main===module){
 const secret=process.env.DOTTY_MCP_SECRET;
 delete process.env.DOTTY_MCP_SECRET;
 if(!valid(secret,secret))process.exit(2);
 const api=server(secret,process.argv.length===3&&process.argv[2]==='--allow-offline-tests');
 let line='',oversize=false;
 async function receive(raw){
   try{
     const response=await api.dispatch(JSON.parse(raw));
     if(response)process.stdout.write(JSON.stringify(response)+'\n');
   }catch{process.stdout.write('{"jsonrpc":"2.0","id":null,"error":{"code":-32600,"message":"Invalid request"}}\n');}
 }
 process.stdin.setEncoding('utf8');
 process.stdin.on('data',data=>{
   for(const c of data){
     if(c==='\n'){
       if(!oversize&&line.trim())void receive(line);
       line='';oversize=false;
     }else if(line.length>=8192)oversize=true;
     else if(!oversize)line+=c;
   }
 });
 process.stdin.on('end',api.stop);
}
