'use strict';
const {spawn}=require('node:child_process'),path=require('node:path');
function start(onChat,onStatus){
 if(process.platform!=='win32'){onStatus('conflict');return ()=>{};}
 const exe=path.join(__dirname,'dotty-chord.exe');
 let child,active=true,ready=false,partial='';
 const report=value=>{if(active)onStatus(value);};
 try{child=spawn(exe,[],{stdio:['pipe','pipe','ignore'],shell:false,windowsHide:true,cwd:__dirname,env:{SystemRoot:process.env.SystemRoot||''}});}
 catch{report('conflict');return ()=>{};}
 function stop(){
  if(!active)return;active=false;
  clearTimeout(timer);
  child.stdin?.end();
  const fallback=setTimeout(()=>{if(child.exitCode===null)child.kill();},500);fallback.unref();
 }
 const timer=setTimeout(()=>{if(!ready){report('conflict');stop();}},2000);timer.unref();
 child.stdin?.on('error',()=>{});
 child.on('error',()=>{report('conflict');stop();});
 child.on('close',()=>{report('conflict');active=false;clearTimeout(timer);});
 child.stdout.setEncoding('ascii');
 child.stdout.on('data',data=>{
  if(!active)return;
  partial+=data;
  if(partial.length>128){report('conflict');stop();return;}
  while(partial.includes('\n')){
    const next=partial.slice(0,partial.indexOf('\n')).trim();partial=partial.slice(partial.indexOf('\n')+1);
    if(next==='READY'&&!ready){ready=true;clearTimeout(timer);report('registered');}
    else if(next==='CHAT'&&ready)onChat();
    else {report('conflict');stop();return;}
  }
 });
 return stop;
}
module.exports={start};
