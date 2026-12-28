'use strict';
const $=id=>document.getElementById(id);function render(s){if(!s)return;document.body.dataset.theme=s.preferences.theme;$('name').textContent=s.preferences.name;$('tag').textContent=s.replyDemo?'Vorschau · keine echte KI-Antwort':s.replyHint?'Hinweis':'Neue Antwort';$('reply').textContent=s.reply||'Noch keine Antwort.';$('copy').disabled=!s.reply;$('read').hidden=!s.preferences.readAloudButton;$('read').disabled=!!(s.replyDemo||s.replyHint||!s.reply);}window.dotty.onState(render);window.dotty.state().then(render);$('dismiss').onclick=()=>window.dotty.dismiss();$('write').onclick=()=>window.dotty.write();$('voice').onclick=()=>window.dotty.voice();$('copy').onclick=()=>window.dotty.copyReply();

$('read').onclick=()=>window.dotty.readAloud();
