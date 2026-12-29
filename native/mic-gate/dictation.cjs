'use strict';
const {spawn}=require('node:child_process');
const path=require('node:path');
const {createInterface}=require('node:readline');

// Fixed script. No transcript, user text or file path is passed on the command line.
const script=String.raw`
$ErrorActionPreference='Stop'
$stage='engine'
try {
  Add-Type -AssemblyName System.Speech
  $info=[System.Speech.Recognition.SpeechRecognitionEngine]::InstalledRecognizers() |
    Where-Object { $_.Culture.TwoLetterISOLanguageName -eq $language } | Select-Object -First 1
  if (!$info) { throw 'engine' }
  $engine=[System.Speech.Recognition.SpeechRecognitionEngine]::new($info)
  $engine.LoadGrammar([System.Speech.Recognition.DictationGrammar]::new())
  $engine.InitialSilenceTimeout=[TimeSpan]::FromSeconds(6)
  [Console]::WriteLine('armed')
  if ([Console]::ReadLine() -ne 'start') { return }
  $stage='device'
  if ($fixture) {
    $voice=[System.Speech.Synthesis.SpeechSynthesizer]::new()
    $voice.SelectVoiceByHints([System.Speech.Synthesis.VoiceGender]::NotSet,[System.Speech.Synthesis.VoiceAge]::NotSet,0,$info.Culture)
    $audio=[IO.MemoryStream]::new()
    $voice.SetOutputToWaveStream($audio)
    $voice.Speak('Guten Morgen wie geht es dir')
    $voice.SetOutputToNull()
    $audio.Position=0
    $engine.SetInputToWaveStream($audio)
  } else {
    $engine.SetInputToDefaultAudioDevice()
  }
  [Console]::WriteLine('listening')
  $r=$engine.Recognize([TimeSpan]::FromSeconds(6))
  if (!$r -or !$r.Text.Trim()) { [Console]::WriteLine('silence'); return }
  [Console]::WriteLine('text '+[Convert]::ToBase64String([Text.Encoding]::UTF8.GetBytes($r.Text)))
} catch {
  [Console]::WriteLine($stage)
} finally {
  if ($engine) { $engine.Dispose() }
  if ($voice) { $voice.Dispose() }
  if ($audio) { $audio.Dispose() }
}
`;
function recognize({language,signal,focused,onListening,fixture=false},run=spawn){
  if(signal.aborted||process.platform!=='win32')return Promise.resolve({ok:false,reason:'cancel'});
  const lang=language==='de'?'de':'en';
  const code="$language='"+lang+"';$fixture=$"+Boolean(fixture)+";"+script;
  const exe=path.join(process.env.SystemRoot,'System32','WindowsPowerShell','v1.0','powershell.exe');
  return new Promise(resolve=>{
    const child=run(exe,['-NoLogo','-NoProfile','-NonInteractive','-Command',code],
      {windowsHide:true,stdio:['pipe','pipe','ignore']});
    let done=false,started=false,listening=false;
    const timer=setTimeout(()=>finish('timeout'),18000);
    const cancel=()=>finish('cancel');
    function finish(reason,text){
      if(done)return;
      done=true;
      clearTimeout(timer);
      signal.removeEventListener('abort',cancel);
      if(!text&&child.exitCode===null)child.kill();
      resolve(text?{ok:true,text}:{ok:false,reason});
    }
    signal.addEventListener('abort',cancel,{once:true});
    child.once('error',()=>finish('engine'));
    child.once('close',()=>finish('engine'));
    child.stdin.on('error',cancel);
    createInterface({input:child.stdout}).on('line',async line=>{
      if(done)return;
      try{
        if(line==='armed'&&!started){
          if(!await focused()||done)return cancel();
          started=true;
          child.stdin.end('start\n');
        }else if(line==='listening'&&started){
          listening=true;
          onListening();
        }else if(line.startsWith('text ')&&listening){
          const text=Buffer.from(line.slice(5),'base64').toString('utf8').trim();
          if(!text||text.length>8000)return finish('silence');
          if(!await focused())return cancel();
          finish(null,text);
        }else if(['engine','device','silence'].includes(line))finish(line);
      }catch{cancel();}
    });
  });
}
module.exports={recognize};
