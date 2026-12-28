'use strict';
function seconds(panel,prefs){return panel==='chat'?prefs.chatTimeout:panel==='peek'?prefs.peekTimeout:panel==='reply'?prefs.timeout:0;}
function canFade({editing,hovered,attachments,sending,dictating}){return !(editing||hovered||attachments||sending||dictating);}
module.exports={seconds,canFade};
