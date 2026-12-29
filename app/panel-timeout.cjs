'use strict';
const reference=require('./panel-timeout-reference.cjs');let native;
function blood(){if(native===undefined){try{const e=require('./core.cjs').loadCore();native=['dotty_panel_seconds','dotty_panel_can_fade','dotty_panel_can_dismiss'].every(k=>typeof e[k]==='function')?e:null;}catch{native=null;}}return native;}
const panelId=panel=>panel==='chat'?1:panel==='peek'?2:panel==='reply'?3:0;
function seconds(panel,prefs){const e=blood();if(!e||!prefs||![prefs.chatTimeout,prefs.peekTimeout,prefs.timeout].every(n=>Number.isSafeInteger(n)&&n>=0&&n<=180))return reference.seconds(panel,prefs);return e.dotty_panel_seconds(panelId(panel),prefs.chatTimeout,prefs.peekTimeout,prefs.timeout);}
// Coerce host state once using the same JS truthiness rules; the Blood core owns
// the deterministic fade/dismiss decision. Unknown properties remain irrelevant.
function blockers({editing,hovered,attachments,sending,dictating}){return (editing?1:0)|(hovered?2:0)|(attachments?4:0)|(sending?8:0)|(dictating?16:0);}
function canFade(work){const e=blood();return e?e.dotty_panel_can_fade(blockers(work))===1:reference.canFade(work);}
function canDismiss({panel,explicit,focused,dialog,calling,review,...work}){const e=blood();if(!e)return reference.canDismiss({panel,explicit,focused,dialog,calling,review,...work});const flags=blockers(work)|(focused?32:0)|(dialog?64:0)|(calling?128:0)|(review?256:0);return e.dotty_panel_can_dismiss(panelId(panel),explicit?1:0,flags)===1;}
module.exports={seconds,canFade,canDismiss};
