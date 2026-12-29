'use strict';
function prepareCodingRequest(task,mode,folder=''){
 if(typeof task!=='string'||!task.trim()||!['coding','coding-work'].includes(mode))throw Error('invalid coding request');
 const prefix=folder?'Folder: '+folder+'\n':'';
 if(mode==='coding-work')return prefix+'Task: '+task;
 return prefix+'Please respond in normal chat with a proposed change only. Do not start Work/Codex or use tools for this request. If context is missing, ask for a user-selected snippet. For a small change, propose one fenced dotty-patch JSON block with v:1, file (relative project path), before (unique complete original lines), after (replacement complete lines), each at most 900 characters. No automatic application or command execution; the user reviews and applies it through Dotty.\nTask: '+task;
}
module.exports={prepareCodingRequest};
