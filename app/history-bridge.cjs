'use strict';
const {personalDotId}=require('./dot-bridge.cjs');
// Read only the currently loaded, rendered messages of the exact selected Dot.
// No scrolling, networking, messages from other threads, credentials or storage.
function historyScript(expectedUrl){
 const expected=personalDotId(expectedUrl);
 return `(() => {const idFromUrl=${personalDotId.toString()};const expected=${JSON.stringify(expected)};
 if(!expected||idFromUrl(location.href)!==expected)return {ok:false,reason:'wrong-dot'};
 const visible=el=>!!el&&el.getClientRects().length&&!el.closest('aside,nav,[hidden],[aria-hidden=true]')&&(!globalThis.getComputedStyle||!['hidden','collapse'].includes(getComputedStyle(el).visibility)&&getComputedStyle(el).display!=='none');
 const roots=[...document.querySelectorAll('main.thread-pane')].filter(visible);if(roots.length!==1)return {ok:false,reason:'not-ready'};
 const rows=[...roots[0].querySelectorAll('article.message-row[data-message-id]')].filter(visible).slice(-60);
 const messages=[];for(const row of rows){const t=row.querySelector('.message-text');if(!visible(t))continue;const text=String(t.innerText??t.textContent??'').trim();if(!text)continue;messages.push({role:row.classList.contains('self')?'user':'assistant',text:text.length>12000?text.slice(0,12000)+'…':text});}
 return {ok:true,messages};})()`;
}
module.exports={historyScript};
