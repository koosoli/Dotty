'use strict';
const {contextBridge, ipcRenderer}=require('electron');
contextBridge.exposeInMainWorld('dotty',Object.freeze({
  state:()=>ipcRenderer.invoke('dotty:state'),dictate:()=>ipcRenderer.invoke('dotty:dictate'),onState:fn=>{if(typeof fn==='function')ipcRenderer.on('dotty:state',(_e,v)=>fn(v));},
  panel:name=>ipcRenderer.send('dotty:panel',name),panelActivity:()=>ipcRenderer.send('dotty:panel-activity'),markRead:()=>ipcRenderer.send('dotty:mark-read'),fitBubble:v=>ipcRenderer.send('dotty:fit-bubble',v),sendText:(text,mode='chat')=>ipcRenderer.invoke('dotty:send-text',text,mode),chooseFolder:()=>ipcRenderer.invoke('dotty:choose-folder'),chooseAttachments:()=>ipcRenderer.invoke('dotty:choose-attachments'),removeAttachment:id=>ipcRenderer.invoke('dotty:remove-attachment',id),
  save:v=>ipcRenderer.invoke('dotty:save',v),brainState:()=>ipcRenderer.invoke('dotty:brain-state'),saveBrain:v=>ipcRenderer.invoke('dotty:save-brain',v),shareBrain:v=>ipcRenderer.invoke('dotty:share-brain',v),
  voice:()=>ipcRenderer.send('dotty:voice'),voiceSettings:()=>ipcRenderer.send('dotty:voice-settings'),voices:()=>ipcRenderer.invoke('dotty:voices'),stopSpeech:()=>ipcRenderer.send('dotty:stop-speech'),toggleAuto:()=>ipcRenderer.send('dotty:toggle-auto'),readAloud:()=>ipcRenderer.send('dotty:read-aloud'),openFullChat:()=>ipcRenderer.send('dotty:open-full'),
  vision:()=>ipcRenderer.send('dotty:vision'),dismiss:()=>ipcRenderer.send('dotty:dismiss'),closeApp:()=>ipcRenderer.send('dotty:close'),sleepNow:()=>ipcRenderer.invoke('dotty:sleep-now'),drag:v=>ipcRenderer.send('dotty:drag',v),resizePanel:v=>ipcRenderer.send('dotty:resize-panel',v),resizeAvatar:v=>ipcRenderer.send('dotty:resize-avatar',v),
  sources:()=>ipcRenderer.invoke('dotty:sources'),selectSource:id=>ipcRenderer.invoke('dotty:select-source',id),captureReady:v=>ipcRenderer.invoke('dotty:capture-ready',v),shareCapture:v=>ipcRenderer.invoke('dotty:share-capture',v),cancelCapture:()=>ipcRenderer.send('dotty:cancel-capture'),
  menu:()=>ipcRenderer.send('dotty:menu'),copyReply:()=>ipcRenderer.send('dotty:copy-reply'),preview:()=>ipcRenderer.send('dotty:preview'),external:()=>ipcRenderer.send('dotty:external')
}));
