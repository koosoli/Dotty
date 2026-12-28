// Build-time only. Reuse the tested, route-checked public page operations.
const fs=require('node:fs');
const b=require('../app/dot-bridge.cjs');
const h=require('../app/history-bridge.cjs');
const url='https://chatgpt.com/dots/DOTTY_ID';
const ops={
 bind:'('+b.personalDotId+')(location.href)',
 status:b.dotStatusScriptFor(url),
 history:h.historyScript(url),
 send:b.sendMessageScript('DOTTY_TEXT',url),
 stop:`(()=>{if((${b.personalDotId})(location.href)!=="DOTTY_ID")return false;
 const hits=[...document.querySelectorAll('main.thread-pane article.message-row:not(.self) button:enabled')].filter(e=>e.getClientRects().length&&/^(Vorlesen stoppen|Vorlesen beenden|Stop reading aloud|Stop read aloud)$/i.test((e.getAttribute('aria-label')||e.title||'').trim()));
 if(hits.length===1)hits[0].click()})()`,
 read:`(()=>{if((${b.personalDotId})(location.href)!=="DOTTY_ID")return false;
 const visible=e=>e.getClientRects().length&&!e.closest('aside,nav,[hidden],[aria-hidden=true]');
 const roots=[...document.querySelectorAll('main.thread-pane')].filter(visible);
 if(roots.length!==1)return false;
 const row=[...roots[0].querySelectorAll('article.message-row[data-message-id]:not(.self)')].filter(visible).at(-1);
 if(!row||row.dataset.messageId!=="DOTTY_TEXT")return false;
 const buttons=[...row.querySelectorAll('button:enabled')].filter(e=>visible(e)&&/^(Vorlesen|Read aloud)$/i.test((e.getAttribute('aria-label')||e.title||e.innerText||'').trim()));
 if(buttons.length!==1)return false;buttons[0].click();return true})()`
};
let header='';
for(const [name,code] of Object.entries(ops)){
 if(name!=='bind'&&!code.includes('"DOTTY_ID"'))throw Error(name);
 if(code.includes(')DOTTY"'))throw Error('unsafe delimiter');
 header+='static const wchar_t* js_'+name+'=LR"DOTTY('+code+')DOTTY";\n';
}
fs.writeFileSync(process.argv[2],header);