'use strict';
// Open the native Windows voice-typing overlay only on an explicit request
// from Dotty's own focused composer. No recording/transcription in Dotty.
const path=require('node:path');
const {execFile}=require('node:child_process');
const script=String.raw`
param([string]$ExpectedHwnd)
$ErrorActionPreference='Stop'
Add-Type -TypeDefinition @"
using System;
using System.Runtime.InteropServices;
public static class DottyVoiceTyping {
 [DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
 [DllImport("user32.dll")] public static extern short GetAsyncKeyState(int key);
 [DllImport("user32.dll")] public static extern void keybd_event(byte key, byte scan, uint flags, UIntPtr extra);
 public static bool Launch(long hwnd){
  if(GetForegroundWindow().ToInt64()!=hwnd) return false;
  foreach(int k in new int[]{0x10,0x11,0x12,0x5B,0x5C,0x48})if((GetAsyncKeyState(k)&0x8000)!=0)return false;
  keybd_event(0x5B,0,1,UIntPtr.Zero);
  try { keybd_event(0x48,0,0,UIntPtr.Zero); keybd_event(0x48,0,2,UIntPtr.Zero); }
  finally { keybd_event(0x5B,0,3,UIntPtr.Zero); }
  return true;
 }
}
"@
[Console]::Out.WriteLine('ready')
if([Console]::In.ReadLine() -ne 'launch'){exit 4}
if([DottyVoiceTyping]::Launch([long]$ExpectedHwnd)){exit 0}else{exit 3}
`;
function nativeHandle(buffer){
 if(!Buffer.isBuffer(buffer)||![4,8].includes(buffer.length))throw Error('Invalid window handle');
 return (buffer.length===8?buffer.readBigUInt64LE():BigInt(buffer.readUInt32LE())).toString();
}
async function launchDictation(hwnd,platform=process.platform,run=execFile,stillFocused=()=>true){
 if(platform!=='win32')return Promise.resolve({ok:false,reason:'unsupported'});
 if(!/^[1-9][0-9]{0,19}$/.test(hwnd))return Promise.resolve({ok:false,reason:'invalid-handle'});
 if(!await stillFocused())return {ok:false,reason:'focus-changed'};
 const code=script.replace('param([string]$ExpectedHwnd)',"$ExpectedHwnd='"+hwnd+"'");
 const encoded=Buffer.from(code,'utf16le').toString('base64');
 return new Promise(resolve=>{
   const exe=run===execFile?path.join(process.env.SystemRoot,'System32','WindowsPowerShell','v1.0','powershell.exe'):'powershell.exe';
   const child=run(exe,['-NoLogo','-NoProfile','-NonInteractive','-EncodedCommand',encoded],{windowsHide:true,timeout:12000},err=>resolve(err?{ok:false,reason:'not-focused-or-unavailable'}:{ok:true}));
   if(!child)return;
   child.stdin.on('error',()=>{});
   child.stdout.once('data',async chunk=>{
     let launch=false;
     try{launch=String(chunk).trim()==='ready'&&await stillFocused();}catch{}
     if(!child.stdin.destroyed)child.stdin.end(launch?'launch\n':'cancel\n');
   });
 });
}
module.exports={nativeHandle,launchDictation};
