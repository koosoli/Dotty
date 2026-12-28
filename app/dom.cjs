'use strict';
// Executed only in the user-selected official Dot page. Never reads storage, credentials, or network APIs.
const lastReplyScript=`(() => {
  const roots = [...document.querySelectorAll('main.thread-pane')].filter(n=>!n.closest('aside,nav,[role=dialog],[hidden],[aria-hidden=true]'));
  if(roots.length!==1)return null;
  const rows=[...roots[0].querySelectorAll('article.message-row[data-message-id]')].filter(n=>!n.classList.contains('self')&&!n.closest('aside,nav,[role=dialog],[hidden],[aria-hidden=true]'));
  for(let i=rows.length-1;i>=0;i--){const row=rows[i];const t=row.querySelector('.message-text');if(!t)continue;const text=(t.innerText||'').trim();if(text)return {id:row.getAttribute('data-message-id'),text:text.slice(0,12000)};}
  return null;
})()`;
const callScript=`(() => {
  const labels=new Set(['start call','start voice call','start voice','sprachchat starten','anruf starten','sprachanruf starten','démarrer un appel','commencer un appel']);
  const buttons=[...document.querySelectorAll('button,[role=button]')].filter(el=>{if(el.disabled||el.getAttribute('aria-disabled')==='true'||el.closest('[hidden],[aria-hidden=true]')||el.getClientRects().length===0)return false;const name=(el.getAttribute('aria-label')||el.getAttribute('title')||el.textContent||'').trim().toLowerCase();return labels.has(name);});
  if(buttons.length===1){buttons[0].click();return true;} return false;
})()`;
function actionScript(labels,rowId=null){return `(() => {const names=new Set(${JSON.stringify(labels.map(x=>x.toLowerCase()))});const id=${JSON.stringify(rowId)};let root=document;if(id){root=[...document.querySelectorAll('main.thread-pane article.message-row[data-message-id]')].find(x=>x.getAttribute('data-message-id')===id&&!x.classList.contains('self'));if(!root)return false;}const found=[...root.querySelectorAll('button,[role=button],[role=menuitem],[role=tab],a')].filter(el=>!el.disabled&&el.getAttribute('aria-disabled')!=='true'&&el.getClientRects().length&&!el.closest('[hidden],[aria-hidden=true]')&&names.has((el.getAttribute('aria-label')||el.getAttribute('title')||el.textContent||'').trim().toLowerCase()));if(found.length!==1)return false;found[0].click();return true;})()`;}
module.exports={lastReplyScript,callScript,actionScript};

const {personalDotId}=require('./dot-bridge.cjs');
// Scope to the confirmed personal Dot and exact assistant row, and require a
// unique visible official control. Never synthesize a replacement voice.
function readAloudScript(expectedUrl,rowId){
 const expected=personalDotId(expectedUrl);
 return `(() => {const idFromUrl=${personalDotId.toString()};const expected=${JSON.stringify(expected)},id=${JSON.stringify(rowId)};if(!expected||idFromUrl(location.href)!==expected||typeof id!=='string')return false;
 const visible=el=>!!el&&el.getClientRects().length&&!el.closest('aside,nav,[hidden],[aria-hidden=true]')&&(!globalThis.getComputedStyle||!['hidden','collapse'].includes(getComputedStyle(el).visibility)&&getComputedStyle(el).display!=='none');
 const roots=[...document.querySelectorAll('main.thread-pane')].filter(visible);if(roots.length!==1)return false;
 const rows=[...roots[0].querySelectorAll('article.message-row[data-message-id]')].filter(x=>x.getAttribute('data-message-id')===id&&!x.classList.contains('self')&&visible(x));if(rows.length!==1)return false;
 const labels=new Set(['read aloud','vorlesen','lire à voix haute']);
 const matches=[...rows[0].querySelectorAll('button,[role=button],[role=menuitem]')].filter(el=>visible(el)&&!el.disabled&&el.getAttribute('aria-disabled')!=='true'&&labels.has((el.getAttribute('aria-label')||el.getAttribute('title')||el.textContent||'').trim().toLowerCase()));
 if(matches.length!==1)return false;matches[0].click();return true;})()`;
}
module.exports.readAloudScript=readAloudScript;

// Some official message surfaces place actions in an accessible contextual
// menu. Only open a unique row-scoped menu with an explicit aria-controls ID,
// then operate inside that exact menu. No unrelated controls or private API.
function readAloudMenuScript(expectedUrl,rowId,phase,menuId=null){
 const expected=personalDotId(expectedUrl);
 return `(() => {const idFromUrl=${personalDotId.toString()};const expected=${JSON.stringify(expected)},id=${JSON.stringify(rowId)},phase=${JSON.stringify(phase)},menuId=${JSON.stringify(menuId)};
 if(!expected||idFromUrl(location.href)!==expected||typeof id!=='string')return false;
 const visible=el=>!!el&&el.getClientRects().length&&!el.closest('aside,nav,[hidden],[aria-hidden=true]')&&(!globalThis.getComputedStyle||!['hidden','collapse'].includes(getComputedStyle(el).visibility)&&getComputedStyle(el).display!=='none');
 const roots=[...document.querySelectorAll('main.thread-pane')].filter(visible);if(roots.length!==1)return false;
 const rows=[...roots[0].querySelectorAll('article.message-row[data-message-id]')].filter(x=>x.getAttribute('data-message-id')===id&&!x.classList.contains('self')&&visible(x));if(rows.length!==1)return false;
 const name=e=>(e.getAttribute('aria-label')||e.getAttribute('title')||e.textContent||'').trim().toLowerCase();
 const labels=new Set(['more actions','more options','message actions','message options','weitere aktionen','weitere optionen','nachrichtenoptionen','plus d’options','plus d’actions']);
 const buttons=[...rows[0].querySelectorAll('button,[role=button]')].filter(e=>visible(e)&&!e.disabled&&e.getAttribute('aria-disabled')!=='true'&&e.getAttribute('aria-haspopup')==='menu'&&e.getAttribute('aria-controls')&&labels.has(name(e)));
 if(buttons.length!==1)return false;const b=buttons[0],target=b.getAttribute('aria-controls');if(phase==='open'){if(b.getAttribute('aria-expanded')==='true'||document.getElementById(target)&&visible(document.getElementById(target)))return false;b.click();return target;}
 if(typeof menuId!=='string'||menuId!==target||b.getAttribute('aria-expanded')!=='true')return false;
 if(phase==='close'){b.click();return true;}if(phase!=='read')return false;
 const menu=document.getElementById(target);if(!menu||menu.getAttribute('role')!=='menu'||!visible(menu))return false;
 const readLabels=new Set(['read aloud','vorlesen','lire à voix haute']);
 const matches=[...menu.querySelectorAll('button,[role=button],[role=menuitem]')].filter(e=>visible(e)&&!e.disabled&&e.getAttribute('aria-disabled')!=='true'&&readLabels.has(name(e)));if(matches.length!==1)return false;matches[0].click();return true;})()`;
}
module.exports.readAloudMenuScript=readAloudMenuScript;
