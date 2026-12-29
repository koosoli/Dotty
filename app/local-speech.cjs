'use strict';
const {spawn}=require('node:child_process');
const path=require('node:path');

// Only this fixed program reaches the command line. Text and voice are stdin data.
const program=String.raw`
$ErrorActionPreference='Stop'
[Console]::InputEncoding=[Console]::OutputEncoding=[Text.UTF8Encoding]::new($false)
Add-Type -AssemblyName System.Speech
$s=[System.Speech.Synthesis.SpeechSynthesizer]::new()
try {
  $r=[Console]::In.ReadToEnd() | ConvertFrom-Json
  $voices=@($s.GetInstalledVoices() | Where-Object Enabled | ForEach-Object {
    @{name=$_.VoiceInfo.Name;lang=$_.VoiceInfo.Culture.Name}
  })
  if ($r.list) {ConvertTo-Json -Compress -InputObject $voices;exit}
  $s.SelectVoice($r.name)
  if ($r.test) {
    $stream=[IO.MemoryStream]::new()
    $s.SetOutputToWaveStream($stream)
  }
  $s.Speak($r.text)
  if ($r.test) {$s.SetOutputToNull();$stream.Length}
} finally {$s.Dispose()}
`;
function selectVoice(voices,language,preferred){
  const explicit=voices.find(v=>v.name===preferred);
  if(explicit)return explicit;
  const score=v=>/\b(hd|natural|neural)\b/i.test(v.name)?2:/desktop/i.test(v.name)?0:1;
  for(const lang of [language,'en']){
    const matches=voices.filter(v=>v.lang.toLowerCase().split('-')[0]===lang);
    if(matches.length)return matches.sort((a,b)=>score(b)-score(a))[0];
  }
  return null;
}
function run(request,signal){
  return new Promise((resolve,reject)=>{
    if(process.platform!=='win32')return reject(Error('Windows required'));
    const exe=path.join(process.env.SystemRoot,'System32','WindowsPowerShell','v1.0','powershell.exe');
    const p=spawn(exe,['-NoProfile','-NonInteractive','-Command',program],
      {windowsHide:true,signal,timeout:request.list?12000:1200000,stdio:['pipe','pipe','ignore']});
    let out='';
    p.stdout.setEncoding('utf8').on('data',chunk=>out+=chunk);
    p.on('error',reject);
    p.stdin.on('error',reject);
    p.on('close',code=>code===0?resolve(out.trim()):reject(Error('Speech unavailable')));
    p.stdin.end(JSON.stringify(request));
  });
}
async function listSystem(){
  try{return JSON.parse(await run({list:true}));}catch{return null;}
}
const list=require('./sapi-list.cjs').createParityList({reference:listSystem});
let active;
function stop(){active?.abort();active=null;}
async function speak(text,prefs,test=false,onVoice){
  stop();
  const session=active=new AbortController();
  const neural=require('./neural.cjs');
  const local=!test&&prefs.language==='de'&&['auto','nano'].includes(prefs.speechEngine);
  try{
    const parts=local?neural.segments(text.slice(0,12000)):[text.slice(0,12000)];
    let voice;
    for(const part of parts){
      if(session.signal.aborted)return false;
      if(local&&await neural.play(part,prefs,session.signal,onVoice))continue;
      if(session.signal.aborted||prefs.speechEngine==='nano')return false;
      voice??=selectVoice(await list(),prefs.language,prefs.localVoice);
      if(!voice||session.signal.aborted)return false;
      onVoice?.('Windows · '+voice.name);
      const result=await run({name:voice.name,text:part,test},session.signal);
      if(test)return Number(result);
    }
    return true;
  }catch(error){list.invalidate();throw error;}
  finally{if(active===session)active=null;}
}
module.exports={list,speak,stop,selectVoice,listSystem};
