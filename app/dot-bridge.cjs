'use strict';

// We use the ordinary personal Dot page's on-screen controls only.
// No credentials, account APIs, hidden transport, message reconstruction, or network calls.
function personalDotId(value) {
  try {
    const u = new URL(value);
    if (u.protocol !== 'https:' || u.hostname !== 'chatgpt.com' || u.username ||
        u.password || (u.port && u.port !== '443')) return null;
    const relative = u.pathname.replace(/\/$/, '');
    let candidate = null;
    if (relative === '/dots') candidate = u.searchParams.get('id');
    else if (/^\/dots\/[^/]+$/.test(relative)) candidate = decodeURIComponent(relative.slice(6));
    if (typeof candidate !== 'string' || !/^[A-Za-z0-9._~-]{8,512}$/.test(candidate)) return null;
    if (/^(overview|settings|discover|new|create|manage|welcome|onboarding|customize|activity|notifications)$/i.test(candidate)) return null;
    return candidate;
  } catch { return null; }
}
function isPersonalDotUrl(url) { return personalDotId(url) !== null; }

// Only real, displayed response images; never fetch URLs or credentials.
function replyImageCandidate(row){
 if(!row||row.classList.contains('self'))return null;
 const visible=el=>!!el.getClientRects().length&&!el.closest('aside,nav,[hidden],[aria-hidden=true],[role=dialog]')&&
   getComputedStyle(el).visibility==='visible'&&Number(getComputedStyle(el).opacity||1)>0;
 const valid=img=>visible(img)&&img.complete&&img.naturalWidth>=64&&img.naturalHeight>=64&&
   img.clientWidth>=32&&img.clientHeight>=32&&img.naturalWidth*img.naturalHeight<=12000000&&Math.max(img.naturalWidth,img.naturalHeight)<=8192;
 const inline=[...row.querySelectorAll('.message-text img')].filter(valid);
 const attachments=[...row.querySelectorAll('button img')].filter(img=>{
   if(!valid(img))return false;
   const button=img.closest('button');
   if(!button||typeof button.getAttribute!=='function')return false;
   const name=String(button?.getAttribute('aria-label')||'')+' '+String(button?.getAttribute('title')||'')+' '+String(img.alt||'');
   return !!button&&(/(?:image|bild).*(?:expand|vergr|ausklapp)|(?:expand|view|vergr).*(?:image|bild)/i.test(name)||/\.(?:png|jpe?g|webp|gif)(?:\s|$)/i.test(name));
 });
 const images=[...new Set([...inline,...attachments])];
 return images.length===1?images[0]:null;
}

// This function is serialised into the browser's main world; all helpers are local.
async function uiBridge(idFromUrl, request, attachmentUi=null, imageCandidate=null) {
  const personalId = idFromUrl(location.href);
  const roots = [...document.querySelectorAll('main.thread-pane')].filter(el => isVisible(el));
  function isVisible(el) {
    if (!el || el.closest('aside,nav,[hidden],[aria-hidden=true]')) return false;
    if (!el.getClientRects().length) return false;
    if (typeof getComputedStyle === 'function') {
      const s = getComputedStyle(el);
      if (s.display === 'none' || s.visibility === 'hidden' || s.visibility === 'collapse') return false;
    }
    return true;
  }
  const statusOnly = request.kind === 'status';
  const base = { connected:false, ready:false, busy:false, reason:'not-personal-dot',
    latestAssistant:null, latestUser:null, draftPresent:false, attachmentsPresent:false, callActive:null };
  const failed = (reason, extra={}) => ({ok:false, submitted:false, confirmed:false, reason, ...extra});
  if (!personalId || (request.expectedId && request.expectedId !== personalId)) {
    return statusOnly ? base : failed('not-personal-dot');
  }
  if (roots.length !== 1) {
    return statusOnly ? {...base, reason:'personal-dot-thread-not-ready'} : failed('personal-dot-thread-not-ready');
  }
  const root = roots[0];
  const excluded = 'aside,nav,[role=dialog],[role=alert],[role=status],[hidden],[aria-hidden=true]';
  const sendLabels = new Set([
    'send','send message','send prompt','senden','nachricht senden','nachricht abschicken',
    'abschicken','envoyer','envoyer un message','envoyer le message',
    'send message to dot','nachricht an dot senden','send to dot','an dot senden',
  ]);
  const stopLabels = new Set([
    'stop generating','stop response','stop responding','stop generation','stoppen',
    'antwort stoppen','antwort abbrechen','generierung stoppen','génération arrêter',
    'arrêter la génération','arrêter la réponse',
  ]);
  const sendTestIds = new Set(['send-button','composer-send-button','send-message','send-message-button','dot-send-button']);
  const normal = s => String(s ?? '').replace(/\r\n?/g, '\n').trim();
  const comparable = s => normal(s).replace(/\s+/gu,' ');
  const name = el => normal(el.getAttribute('aria-label') || el.getAttribute('title') || el.textContent).toLowerCase();
  const candidates = 'textarea,[contenteditable=true]';
  function editorValue(el) {
    if (!el) return '';
    if (el.tagName === 'TEXTAREA' || el.tagName === 'INPUT') return String(el.value ?? '');
    return String(el.innerText ?? el.textContent ?? '').replace(/\u200b/g,'');
  }
  function editorCandidates(scope) {
    return [...scope.querySelectorAll(candidates)].filter(el =>
      isVisible(el) && !el.disabled && !el.readOnly && el.getAttribute('aria-disabled') !== 'true' &&
      !el.closest(excluded) && !el.closest('article.message-row')
    );
  }
  function findEditor() {
    const inside = editorCandidates(root);
    if (inside.length === 1) return inside[0];
    if (inside.length > 1) return null;
    // Some supported Dot layouts put the composer beside the scrollable timeline.
    // The verified Dot thread must still exist, and the page-wide editor must be unique.
    const all = editorCandidates(document);
    return all.length === 1 ? all[0] : null;
  }
  function buttonCandidates(scope) {
    return [...scope.querySelectorAll('button,[role=button]')].filter(el => {
      if (!isVisible(el) || el.closest(excluded)) return false;
      const label = name(el);
      if (sendLabels.has(label)) return true;
      return !label && sendTestIds.has(el.getAttribute('data-testid'));
    });
  }
  function findSend(editor) {
    if (!editor) return null;
    // Prefer a shared form or nearby compose region. A duplicate in the same scope refuses to send.
    const form = editor.closest('form');
    if (form) {
      const b = buttonCandidates(form);
      if (b.length) return b.length === 1 ? b[0] : null;
    }
    let container = editor.parentElement;
    for (let i=0; container && i<6 && container !== document.body; i++, container=container.parentElement) {
      const b = buttonCandidates(container);
      if (b.length) return b.length === 1 ? b[0] : null;
    }
    const b = buttonCandidates(root);
    if (b.length) return b.length === 1 ? b[0] : null;
    const all = buttonCandidates(document);
    return all.length === 1 ? all[0] : null;
  }
  function isEnabled(el) { return !!el && !el.disabled && el.getAttribute('aria-disabled') !== 'true'; }
  function assistantAndUser() {
    let assistant = null, user = null, assistantIndex=-1, userIndex=-1;
    const rows = root.querySelectorAll('article.message-row[data-message-id]');
    // Walk backward and stop when both latest relevant rows have been found.
    // Avoid reading historical message text, which can trigger layout on long threads.
    for (let i=rows.length-1;i>=0&&(!assistant||!user);i--) {
      const row=rows[i];
      if(row.closest(excluded)||row.hasAttribute('hidden')||row.getAttribute('aria-hidden')==='true')continue;
      const id=row.getAttribute('data-message-id');
      if(!id)continue;
      const self=row.classList.contains('self');
      if((self&&user)||(!self&&assistant))continue;
      const t=row.querySelector('.message-text');
      const value=normal(t?.innerText??t?.textContent??'');
      if(self){user={id,value,row};userIndex=i;}
      else if(value){assistant={id,text:value.slice(0,12000)};assistantIndex=i;}
    }
    return {assistant,user,pendingUser:userIndex>assistantIndex};
  }
  function hasAttachmentDraft(editor) {
    if (!editor) return false;
    const scopes=[]; const form=editor.closest('form'); if(form)scopes.push(form);
    let container=editor.parentElement;
    for(let i=0;container&&i<6&&container!==document.body;i++,container=container.parentElement)if(!scopes.includes(container))scopes.push(container);
    const selector='[data-file-name],[data-filename],[data-testid*="attachment"],[data-testid*="file-preview"],[data-testid*="file-chip"],.attachment-chip,.file-chip,.attachment-preview,.file-preview,[class*="attachment-card"],[class*="file-card"]';
    return scopes.filter(el=>!el.querySelector('article.message-row')).some(scope=>
      scope.hasAttribute('data-dotty-attachment-scope')||[...scope.querySelectorAll('input[type=file]')].some(el=>el.files?.length>0||el.hasAttribute('data-dotty-attachment-target'))||
      [...scope.querySelectorAll(selector)].some(el=>isVisible(el)&&!['BUTTON','INPUT','LABEL'].includes(el.tagName)&&!el.closest('button,[role=button]')&&
        (el.hasAttribute('data-file-name')||el.hasAttribute('data-filename')||/(?:chip|preview|card|item)/i.test(String(el.getAttribute('data-testid')||'')+' '+String(el.className||''))||!!el.querySelector('button,[role=button]'))));
  }
  function activeStop() {
    return [...root.querySelectorAll('button,[role=button]')].some(el => stopLabels.has(name(el)) && isEnabled(el) &&
      !el.closest(excluded) && isVisible(el));
  }
  function workingIndicator() {
    // Read only explicitly labelled, visible activity indicators in the verified conversation.
    // This is cosmetic status, never a permission or send-control decision.
    const labels=/^(thinking|working|processing|dot is working|dot is thinking|ich arbeite|ich denke nach|denkt nach|arbeitet|wird verarbeitet)[.!… ]*$/iu;
    return [...root.querySelectorAll('[role=status],[data-testid="typing-indicator"],[data-testid="assistant-thinking"],[data-testid="dot-working"],[aria-busy=true]')].some(el=>{
      if(!isVisible(el)||el.closest('article.message-row.self'))return false;
      const test=el.getAttribute('data-testid');
      if(['typing-indicator','assistant-thinking','dot-working'].includes(test))return true;
      const label=normal(el.getAttribute('aria-label')||el.getAttribute('title')||(el.getAttribute('role')==='status'?el.textContent:'' )).slice(0,100);
      return labels.test(label);
    });
  }
  function callActive() {
    // The official call controls may be in an overlay outside the message timeline.
    const start=new Set(['start call','start voice call','start voice','sprachchat starten','anruf starten','sprachanruf starten','démarrer un appel','commencer un appel']);
    const end=new Set(['end call','end voice call','hang up','hangup','leave call','auflegen','anruf beenden','sprachanruf beenden','sprachchat beenden','raccrocher','terminer l’appel',"terminer l'appel"]);
    let starts=0,ends=0;
    for(const button of document.querySelectorAll('button,[role=button]')){
      const label=name(button);
      if(!start.has(label)&&!end.has(label))continue;
      if(!isEnabled(button)||!isVisible(button))continue;
      if(start.has(label))starts++;
      else ends++;
    }
    return ends===1&&starts===0?true:starts===1&&ends===0?false:null;
  }
  // Read only explicitly identified controls in the latest official assistant row.
  // Normal question choices can invoke the original button. Setup and approval
  // controls are displayed as a deliberate handoff to the official UI.
  function languagePicker(){
    const row=[...root.querySelectorAll('article.message-row[data-message-id]')].at(-1);
    if(!row||row.classList.contains('self')||row.closest(excluded)||!isVisible(row)||!row.querySelectorAll)return null;
    const id=row.getAttribute('data-message-id');
    if(!id)return null;
    const groupMode=g=>{
      const label=g.getAttribute('aria-label')||'';
      if(/^(language|sprache|choose language|sprache ausw\u00e4hlen)$/i.test(label))return 'language';
      if(/^(action approval|genehmigung der aktion|approve action|approval controls)$/i.test(label))return 'approval';
      const marker=g.getAttribute('data-testid')||'';
      if(/^(option-picker|question-option-picker|dot-option-picker|option-picker-options)$/i.test(marker)||
         /^(choose an option|choose one option|select an option|answer options|antwortoptionen|option ausw\u00e4hlen)$/i.test(label))return 'choice';
      // The live Dot picker uses the complete question as its group name and native toggle buttons.
      const options=[...g.querySelectorAll('button,[role=radio],input,a,[role=button]')];
      const rowText=normal(row.innerText??row.textContent??'');
      if(label.length>0&&label.length<=400&&rowText.includes(label)&&
         !/^(message actions|nachrichtenaktionen|dot controls|dot-steuerelemente)$/i.test(label)&&
         options.length>=2&&options.length<=8&&options.every(n=>n.tagName==='BUTTON'&&(n.hasAttribute('aria-pressed')||n.hasAttribute('aria-checked'))))return 'question';
      return '';
    };
    const groups=[...row.querySelectorAll('[role=radiogroup],[role=group],[data-testid="option-picker"],[data-testid="question-option-picker"],[data-testid="dot-option-picker"],[data-testid="option-picker-options"]')]
      .filter(g=>isVisible(g)&&groupMode(g));
    if(groups.length>1)return null;
    if(groups.length===0){
      const setup=[...row.querySelectorAll('button,[role=button]')].filter(n=>{
        const label=normal(n.innerText);
        return isVisible(n)&&isEnabled(n)&&!n.closest(excluded+',form,a,[role=alertdialog]')&&
          /^(connect computer|connect your computer|connect this computer|connect device|computer verbinden|deinen computer verbinden|pc verbinden|ger\u00e4t verbinden)$/i.test(label);
      });
      return setup.length===1?{card:{id,labels:[normal(setup[0].innerText)],selected:null,kind:'setup'},nodes:[]}:null;
    }
    const group=groups[0],mode=groupMode(group);
    if(group.closest(excluded+',form,a,[role=alertdialog]'))return null;
    const nodes=[...group.querySelectorAll('button,[role=radio],input,a,[role=button]')];
    if(nodes.length<2||nodes.length>8)return null;
    const labels=[];
    let selected=null,requiresOfficial=mode==='approval';
    for(const n of nodes){
      const label=normal(n.innerText);
      const pressed=n.getAttribute('aria-checked')==='true'||n.getAttribute('aria-pressed')==='true';
      if(n.tagName!=='BUTTON'||!isVisible(n)||n.form||n.hasAttribute('formaction')||
        n.closest(excluded+',a,form,[role=alertdialog]')||
        (n.hasAttribute('aria-label')&&n.getAttribute('aria-label')!==label)||
        labels.some(v=>v.toLowerCase()===label.toLowerCase()))return null;
      if(mode==='language'&&(!isEnabled(n)||!/^(Deutsch|English|German|Englisch|Fran\u00e7ais|French|Italiano|Espa\u00f1ol|Portugu\u00eas|Nederlands)$/i.test(label)))return null;
      if(mode==='choice'||mode==='question'||mode==='approval'){
        if(!label||label.length>160||/[\x00-\x1f\x7f]/u.test(label))return null;
        // Never forward consent, confirmation or sensitive actions through a generic picker.
        if(/\b(allow|approve|confirm|accept|authorize|authorise|yes|no|grant|permission|pay|buy|delete|send|access|connect|enable|agree|ja|nein|erlauben|zustimmen|best\u00e4tigen|genehmigen|kaufen|l\u00f6schen|zugriff|senden|verbinden|aktivieren)\b/i.test(label))requiresOfficial=true;
        if(!isEnabled(n)&&!pressed)requiresOfficial=true;
      }
      labels.push(label);
      if(pressed){if(selected)return null;selected=label;}
    }
    const card={id,labels,selected};
    if(mode!=='language')card.kind=requiresOfficial?'setup':'choice';
    if(mode==='question'||mode==='approval')card.prompt=normal(group.getAttribute('aria-label')).slice(0,400);
    return {card,nodes};
  }
  if(request.kind==='language'){
    const match=languagePicker();
    if(!match||match.card.kind==='setup'||match.card.selected||activeStop()||callActive()===true||
       JSON.stringify(match.card)!==JSON.stringify(request.card))return false;
    const index=match.card.labels.indexOf(request.label);
    if(index<0)return false;
    match.nodes[index].click();
    return true;
  }
  if (statusOnly) {
    // The real conversation is virtualized. When the original window is hidden
    // and its own jump-to-bottom button is shown, follow that official UI once.
    // Never use an unseen historic row as the latest message.
    const bottomButtons=[...root.querySelectorAll('button,[role=button]')].filter(n=>{
      const label=normal(n.getAttribute('aria-label')||n.getAttribute('title')||n.innerText);
      return n.tagName==='BUTTON'&&isVisible(n)&&isEnabled(n)&&!n.form&&
        !n.closest(excluded+',form,article.message-row,a,[role=alertdialog]')&&
        /^(scroll to bottom|scroll to end|jump to latest|go to latest message|nach unten scrollen|zum ende scrollen|zu den neuesten nachrichten)$/i.test(label);
    });
    const atLatest=bottomButtons.length===0;
    if(request.followLatest===true&&bottomButtons.length===1)bottomButtons[0].click();
    const editor = findEditor(), send = findSend(editor);
    const {assistant,user,pendingUser} = assistantAndUser();
    const card=atLatest?languagePicker()?.card??null:null;
    const latestRow=[...root.querySelectorAll('article.message-row[data-message-id]')].at(-1);
    const imageId=atLatest&&imageCandidate?.(latestRow)?latestRow.getAttribute('data-message-id'):null;
    const latest=card&&card.id!==assistant?.id?{id:card.id,text:card.prompt||card.labels.join(' / ')}:imageId&&imageId!==assistant?.id?{id:imageId,text:'Image'}:assistant;
    return {
      connected:true, ready:!!editor && !!send,
      busy:activeStop(), workingIndicator:workingIndicator(), pendingUser:atLatest&&pendingUser&&!card&&!imageId, callActive:callActive(), draftPresent:!!editor && normal(editorValue(editor)).length > 0, attachmentsPresent:hasAttachmentDraft(editor),
      reason:editor && send ? 'ready' : !editor ? 'composer-not-unique' : 'send-control-not-unique',
      latestAssistant: atLatest?latest:null, languageCard:card, imageId, atLatest,
      latestUser:user ? {id:user.id} : null,
    };
  }
  const text = request.text;
  const attachmentRequest = request.attachments || null;
  if (typeof text !== 'string' || (!text.trim() && !attachmentRequest) || text.length > 30000) return failed('invalid-message');
  const attachmentsReady = () => !attachmentRequest || (attachmentUi && attachmentUi(idFromUrl,attachmentRequest).ready);
  if (!attachmentsReady()) return failed('attachments-not-verified');
  if (activeStop()) return failed('response-in-progress');
  let editor = findEditor();
  if (!editor) return failed('composer-not-unique');
  if (normal(editorValue(editor))) return failed('existing-draft');
  if (!attachmentRequest && hasAttachmentDraft(editor)) return failed('existing-attachments');
  const priorUserId = assistantAndUser().user?.id ?? null;
  let submitted = false;
  try {
    if (normal(text)) editor.focus();
    if (idFromUrl(location.href) !== personalId) return failed('dot-changed');
    // React-controlled inputs require the native setter + input event.
    if (!normal(text)) { /* Attachment-only: leave the official composer empty. */ }
    else if (editor.tagName === 'TEXTAREA' || editor.tagName === 'INPUT') {
      const proto = editor.tagName === 'TEXTAREA' ? HTMLTextAreaElement.prototype : HTMLInputElement.prototype;
      const setter = Object.getOwnPropertyDescriptor(proto,'value')?.set;
      if (!setter) return failed('native-input-unavailable');
      setter.call(editor,text);
      editor.dispatchEvent(new InputEvent('input',{bubbles:true,composed:true,inputType:'insertText',data:text}));
    } else {
      let inserted = false;
      try {
        const sel = window.getSelection(), range = document.createRange();
        range.selectNodeContents(editor); range.collapse(false);
        sel.removeAllRanges(); sel.addRange(range);
        inserted = document.execCommand('insertText',false,text);
      } catch {}
      if (!inserted && normal(editorValue(editor)) !== normal(text)) {
        // Plain text only. Never assign innerHTML or execute instructions from the page.
        if (normal(editorValue(editor))) return failed('editor-insert-uncertain',{draft:true});
        editor.textContent = text;
        editor.dispatchEvent(new InputEvent('input',{bubbles:true,composed:true,inputType:'insertText',data:text}));
      }
    }
    // Wait for UI state to reflect precisely the requested text. Never overwrite another draft.
    const pause = ms => new Promise(resolve => setTimeout(resolve,ms));
    let button = null;
    for(let i=0;i<30;i++){
      await pause(40);
      if (idFromUrl(location.href) !== personalId || !document.contains(root)) return failed('dot-changed',{draft:true});
      editor = findEditor();
      if (!editor || normal(editorValue(editor)) !== normal(text)) continue;
      button = findSend(editor);
      if (isEnabled(button)) break;
      button = null;
    }
    if (!editor || normal(editorValue(editor)) !== normal(text) || !isEnabled(button)) {
      return failed('could-not-confirm-draft-and-button',{draft:true,priorUserId});
    }
    if (activeStop() || idFromUrl(location.href)!==personalId) return failed('dot-or-response-changed',{draft:true,priorUserId});
    if (!attachmentsReady() || (!attachmentRequest&&hasAttachmentDraft(editor))) return failed('attachments-changed',{draft:true,priorUserId});
    // Exactly one explicit on-screen send action. No form submits, keyboard-enter fallback,
    // refresh, hidden service, or retries. Even an unconfirmed click must never be repeated.
    submitted=true;
    button.click();
    for(let i=0;i<40;i++){
      await pause(50);
      if (idFromUrl(location.href)!==personalId) return {ok:false,submitted:true,confirmed:false,reason:'submitted-route-changed',priorUserId};
      const current = assistantAndUser().user;
      if(current && current.id!==priorUserId && comparable(current.value)===comparable(text) &&
         (!attachmentRequest || attachmentUi(idFromUrl,{...attachmentRequest,kind:'posted'},current.row).ready)){
        return {ok:true,submitted:true,confirmed:true,reason:'user-message-observed',priorUserId,userId:current.id};
      }
    }
    return {ok:false,submitted:true,confirmed:false,reason:'submitted-unconfirmed',priorUserId,
      composerCleared: !!findEditor() && !normal(editorValue(findEditor()))};
  } catch(er) {
    return {ok:false,submitted,confirmed:false,reason:submitted?'submitted-unconfirmed':'ui-send-failed',priorUserId};
  }
}

function scriptFor(request, attachmentUi=null) {
  // JSON encoding is sufficient inside executeJavaScript, not HTML. U+2028/2029 escaped for older engines.
  const data = JSON.stringify(request).replace(/\u2028/g,'\\u2028').replace(/\u2029/g,'\\u2029');
  return `(${uiBridge.toString()})(${personalDotId.toString()},${data},${attachmentUi?attachmentUi.toString():'null'},${replyImageCandidate.toString()})`;
}
function sendMessageScript(text, expectedUrl=null, options=null) {
  // expectedUrl is optional for testing; host should pass its verified active personal Dot URL.
  const expectedId = expectedUrl === null ? null : personalDotId(expectedUrl) || '!invalid-target';
  if (options?.attachments) {
    // Lazy load prevents circular dependency with the attachment bridge's route validator.
    const {attachmentUi,requestFor}=require('./attachment-bridge.cjs');
    const attach=requestFor('status',expectedUrl,options.attachments,options.marker);
    if(!attach.files||!attach.marker)return '({ok:false,submitted:false,confirmed:false,reason:"invalid-attachments"})';
    return scriptFor({kind:'send',text:typeof text==='string'?text:'',expectedId,attachments:attach},attachmentUi);
  }
  return scriptFor({kind:'send',text:typeof text==='string'?text:'',expectedId});
}
const dotStatusScript = scriptFor({kind:'status'});
function dotStatusScriptFor(expectedUrl,followLatest=false){return scriptFor({kind:'status',expectedId:personalDotId(expectedUrl)||'!invalid-target',followLatest:followLatest===true});}
// This observer is deliberately read-only. Its sole outbound effect is an inert,
// nonce-qualified console marker; the host must re-read the verified official DOM.
function observerUi(idFromUrl, expectedId, nonce, remove=false) {
  const key='__dottyReplyObserver_v07__';
  const existing=window[key];
  if(remove) {
    if(existing?.nonce!==nonce || typeof existing.cleanup!=='function')return false;
    existing.cleanup();return true;
  }
  if(!expectedId || idFromUrl(location.href)!==expectedId)return {ok:false,reason:'not-personal-dot'};
  if(typeof MutationObserver!=='function')return {ok:false,reason:'observer-unavailable'};
  const roots=[...document.querySelectorAll('main.thread-pane')].filter(el=>{
    if(el.closest('aside,nav,[hidden],[aria-hidden=true]')||!el.getClientRects().length)return false;
    const css=getComputedStyle(el);
    return css.display!=='none'&&css.visibility!=='hidden'&&css.visibility!=='collapse';
  });
  if(roots.length!==1)return {ok:false,reason:'personal-dot-thread-not-ready'};
  const root=roots[0];
  if(existing?.nonce===nonce && existing?.root===root && existing?.expectedId===expectedId)return {ok:true,reason:'already-installed'};
  if(typeof existing?.cleanup==='function')existing.cleanup();
  const rowSelector='article.message-row[data-message-id]';
  const excluded='aside,nav,[role=dialog],[role=alert],[role=status],[hidden],[aria-hidden=true]';
  const normal=s=>String(s??'').replace(/\r\n?/g,'\n').trim();
  let timer=null,observer=null,stopped=false,fingerprint='';
  function cleanup(){
    stopped=true;
    if(timer!==null)clearTimeout(timer);
    timer=null;
    observer?.disconnect();
    window.removeEventListener('popstate',onRoute);
    window.removeEventListener('hashchange',onRoute);
    if(window[key]===state)delete window[key];
  }
  function onRoute(){
    if(idFromUrl(location.href)!==expectedId||!document.contains(root)){cleanup();return false;}
    return !stopped;
  }
  function latestFingerprint(){
    // textContent avoids expensive synchronous layout. The text is retained solely
    // inside this closure; the host receives only the fixed marker below.
    let a=null,u=null;
    const rows=root.querySelectorAll(rowSelector);
    for(let i=rows.length-1;i>=0&&(!a||!u);i--){
      const row=rows[i];
      if(row.closest(excluded)||row.hasAttribute('hidden')||row.getAttribute('aria-hidden')==='true')continue;
      const id=row.getAttribute('data-message-id');
      if(!id)continue;
      const self=row.classList.contains('self');
      if((self&&u)||(!self&&a))continue;
      const value=normal(row.querySelector('.message-text')?.textContent??'');
      const controls=self?[]:[...row.querySelectorAll('button[aria-pressed],button[aria-checked]')].slice(0,16).map(n=>[normal(n.textContent).slice(0,160),n.getAttribute('aria-pressed'),n.getAttribute('aria-checked'),n.getAttribute('aria-disabled'),n.hasAttribute('disabled')]);
      const cardText=!self&&controls.length?normal(row.textContent).slice(0,12000):'';
      if(!self&&!value&&!cardText)continue;
      // Use length plus bounded prefix/suffix rather than retaining unbounded text.
      const summary=[id,value.length,value.slice(0,12000),value.length>12000?value.slice(-256):'',cardText,controls];
      if(self)u=summary;else a=summary;
    }
    return JSON.stringify([a,u]);
  }
  function relevant(node){
    if(!node)return false;
    const el=node.nodeType===1?node:node.parentElement;
    if(!el)return false;
    return !!(el.closest?.(rowSelector)||el.querySelector?.(rowSelector));
  }
  function flush(){
    timer=null;
    if(!onRoute())return;
    const next=latestFingerprint();
    if(next===fingerprint)return;
    fingerprint=next;
    // Do not expose message text, IDs, file paths or other account information.
    console.debug('[DOTTY_EVENT:'+nonce+']');
  }
  const state={nonce,expectedId,root,cleanup};
  try{
    fingerprint=latestFingerprint();
    observer=new MutationObserver(records=>{
      if(!onRoute())return;
      if(timer!==null)return;
      // Ignore UI animations, menus and unrelated DOM changes. For child-list
      // changes inspect inserted/removed nodes and message ancestors, not root text.
      const changed=records.some(record=>{
        const target=record.target?.nodeType===1?record.target:record.target?.parentElement;
        if(target?.closest?.(rowSelector))return true;
        if(record.type==='attributes')return relevant(target);
        if(record.type==='childList')return [...record.addedNodes,...record.removedNodes].some(relevant);
        return false;
      });
      if(changed)timer=setTimeout(flush,200);
    });
    observer.observe(root,{childList:true,subtree:true,characterData:true,attributes:true,attributeFilter:['data-message-id','class','hidden','aria-hidden','aria-pressed','aria-checked','aria-disabled','disabled']});
    if(root.parentElement)observer.observe(root.parentElement,{childList:true});
    window[key]=state;
    window.addEventListener('popstate',onRoute);
    window.addEventListener('hashchange',onRoute);
    return {ok:true,reason:'observer-installed'};
  }catch{
    cleanup();return {ok:false,reason:'observer-install-failed'};
  }
}
function validObserverNonce(value){return typeof value==='string'&&/^[A-Za-z0-9_-]{16,96}$/.test(value);}
function replyObserverScript(expectedPersonalUrl,nonce){
  const id=personalDotId(expectedPersonalUrl);
  if(!id||!validObserverNonce(nonce))return '({ok:false,reason:"invalid-observer-target"})';
  return `(${observerUi.toString()})(${personalDotId.toString()},${JSON.stringify(id)},${JSON.stringify(nonce)},false)`;
}
function removeReplyObserverScript(nonce){
  if(!validObserverNonce(nonce))return 'false';
  return `(${observerUi.toString()})(${personalDotId.toString()},null,${JSON.stringify(nonce)},true)`;
}
function languageScript(url,card,label){
  return scriptFor({kind:'language',expectedId:personalDotId(url)||'!invalid-target',card,label});
}
module.exports = {replyImageCandidate,languageScript,personalDotId,isPersonalDotUrl,sendMessageScript,dotStatusScript,dotStatusScriptFor,replyObserverScript,removeReplyObserverScript};
