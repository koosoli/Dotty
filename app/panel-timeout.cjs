'use strict';
function seconds(panel,prefs){return panel==='chat'?prefs.chatTimeout:panel==='peek'?prefs.peekTimeout:panel==='reply'?prefs.timeout:0;}
function canFade({editing,hovered,attachments,sending,dictating}){return !(editing||hovered||attachments||sending||dictating);}
function canDismiss({panel,explicit,focused,dialog,calling,review,...work}){
  return panel==='reply' && explicit && !focused && !dialog && !calling && !review && canFade(work);
}
module.exports={seconds,canFade,canDismiss};
