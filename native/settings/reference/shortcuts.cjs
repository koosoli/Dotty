'use strict';
// Require multi-modifier shortcuts; never capture typing keys by themselves.
const defaults={shortcutChat:'Control+Alt+Shift+D',shortcutVoice:'Control+Alt+Shift+V'};
const modifierChord='Control+Alt+Shift';
function normalize(value,allowChord=false){
 if(typeof value!=='string')return null;
 if(!value.trim())return '';
 const parts=value.trim().split('+').map(s=>s.trim().toLowerCase());
 const aliases={ctrl:'Control',control:'Control',strg:'Control',alt:'Alt',shift:'Shift',umschalt:'Shift',super:'Super',win:'Super',meta:'Super',cmd:'Super'};
 if(allowChord&&parts.length===3&&['Control','Alt','Shift'].every(m=>parts.map(x=>aliases[x]).includes(m)))return modifierChord;
 const key=parts.pop(),modifiers=parts.map(x=>aliases[x]);if(modifiers.some(x=>!x)||new Set(modifiers).size!==modifiers.length||modifiers.length<2||!(/^[a-z0-9]$|^f(?:[1-9]|1[0-9]|2[0-4])$/.test(key)))return null;
 if(!modifiers.includes('Control')&&!modifiers.includes('Super'))return null;
 return ['Control','Alt','Shift','Super'].filter(x=>modifiers.includes(x)).concat(key.toUpperCase()).join('+');
}
function register(api,prefs,actions){
 api.unregisterAll();const status={};const seen=new Set();
 for(const key of Object.keys(defaults)){
  const shortcut=prefs[key];if(!shortcut){status[key]='disabled';continue;}
  if(seen.has(shortcut)){status[key]='conflict';continue;}
  seen.add(shortcut);if(shortcut===modifierChord){status[key]='pending';continue;}try{status[key]=api.register(shortcut,actions[key])?'registered':'conflict';}catch{status[key]='conflict';}
 }
 return status;
}
module.exports={defaults,modifierChord,normalize,register};
