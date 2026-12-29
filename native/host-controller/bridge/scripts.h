#pragma once
// Generated from current Dotty public DOM modules.
namespace templates {
inline constexpr wchar_t slot_id[]=LR"DOTTYGEN("DOTTY_NATIVE_ID_0123456789")DOTTYGEN";
inline constexpr wchar_t slot_text[]=LR"DOTTYGEN("DOTTY_NATIVE_TEXT_0123456789")DOTTYGEN";
inline constexpr wchar_t slot_nonce[]=LR"DOTTYGEN("DOTTY_NATIVE_NONCE_0123456789")DOTTYGEN";
inline constexpr wchar_t slot_row[]=LR"DOTTYGEN("DOTTY_NATIVE_ROW_0123456789")DOTTYGEN";
inline constexpr wchar_t slot_label[]=LR"DOTTYGEN("DOTTY_NATIVE_LABEL_0123456789")DOTTYGEN";
inline constexpr wchar_t slot_card[]=LR"DOTTYGEN({"id":"DOTTY_NATIVE_CARD_0123456789","labels":["DOTTY_NATIVE_A","DOTTY_NATIVE_B"],"selected":null,"kind":"choice"})DOTTYGEN";
inline constexpr wchar_t slot_files[]=LR"DOTTYGEN([{"name":"DOTTY_NATIVE_FILE_0123456789.txt","size":123}])DOTTYGEN";
inline constexpr wchar_t js_status[]=LR"DOTTYGEN((async function uiBridge(idFromUrl, request, attachmentUi=null, imageCandidate=null) {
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
    for (let i=0; co)DOTTYGEN"
LR"DOTTYGEN(ntainer && i<6 && container !== document.body; i++, container=container.parentElement) {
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
    // The official call controls m)DOTTYGEN"
LR"DOTTYGEN(ay be in an overlay outside the message timeline.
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
      if(n.tagName!=='BUTTON'||!isVis)DOTTYGEN"
LR"DOTTYGEN(ible(n)||n.form||n.hasAttribute('formaction')||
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
  const attachmentsReady = () => !attachmentReques)DOTTYGEN"
LR"DOTTYGEN(t || (attachmentUi && attachmentUi(idFromUrl,attachmentRequest).ready);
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
      composerCleared: !!findEditor() && !)DOTTYGEN"
LR"DOTTYGEN(normal(editorValue(findEditor()))};
  } catch(er) {
    return {ok:false,submitted,confirmed:false,reason:submitted?'submitted-unconfirmed':'ui-send-failed',priorUserId};
  }
})(function personalDotId(value) {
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
},{"kind":"status","expectedId":"DOTTY_NATIVE_ID_0123456789","followLatest":false},null,function replyImageCandidate(row){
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
}))DOTTYGEN";
inline constexpr wchar_t js_status_follow[]=LR"DOTTYGEN((async function uiBridge(idFromUrl, request, attachmentUi=null, imageCandidate=null) {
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
    for (let i=0; co)DOTTYGEN"
LR"DOTTYGEN(ntainer && i<6 && container !== document.body; i++, container=container.parentElement) {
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
    // The official call controls m)DOTTYGEN"
LR"DOTTYGEN(ay be in an overlay outside the message timeline.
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
      if(n.tagName!=='BUTTON'||!isVis)DOTTYGEN"
LR"DOTTYGEN(ible(n)||n.form||n.hasAttribute('formaction')||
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
  const attachmentsReady = () => !attachmentReques)DOTTYGEN"
LR"DOTTYGEN(t || (attachmentUi && attachmentUi(idFromUrl,attachmentRequest).ready);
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
      composerCleared: !!findEditor() && !)DOTTYGEN"
LR"DOTTYGEN(normal(editorValue(findEditor()))};
  } catch(er) {
    return {ok:false,submitted,confirmed:false,reason:submitted?'submitted-unconfirmed':'ui-send-failed',priorUserId};
  }
})(function personalDotId(value) {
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
},{"kind":"status","expectedId":"DOTTY_NATIVE_ID_0123456789","followLatest":true},null,function replyImageCandidate(row){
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
}))DOTTYGEN";
inline constexpr wchar_t js_history[]=LR"DOTTYGEN((() => {const idFromUrl=function personalDotId(value) {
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
};const expected="DOTTY_NATIVE_ID_0123456789";
 if(!expected||idFromUrl(location.href)!==expected)return {ok:false,reason:'wrong-dot'};
 const visible=el=>!!el&&el.getClientRects().length&&!el.closest('aside,nav,[hidden],[aria-hidden=true]')&&(!globalThis.getComputedStyle||!['hidden','collapse'].includes(getComputedStyle(el).visibility)&&getComputedStyle(el).display!=='none');
 const roots=[...document.querySelectorAll('main.thread-pane')].filter(visible);if(roots.length!==1)return {ok:false,reason:'not-ready'};
 const rows=[...roots[0].querySelectorAll('article.message-row[data-message-id]')].filter(visible).slice(-60);
 const messages=[];for(const row of rows){const t=row.querySelector('.message-text');if(!visible(t))continue;const text=String(t.innerText??t.textContent??'').trim();if(!text)continue;messages.push({role:row.classList.contains('self')?'user':'assistant',text:text.length>12000?text.slice(0,12000)+'…':text});}
 return {ok:true,messages};})())DOTTYGEN";
inline constexpr wchar_t js_send[]=LR"DOTTYGEN((async function uiBridge(idFromUrl, request, attachmentUi=null, imageCandidate=null) {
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
    for (let i=0; co)DOTTYGEN"
LR"DOTTYGEN(ntainer && i<6 && container !== document.body; i++, container=container.parentElement) {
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
    // The official call controls m)DOTTYGEN"
LR"DOTTYGEN(ay be in an overlay outside the message timeline.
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
      if(n.tagName!=='BUTTON'||!isVis)DOTTYGEN"
LR"DOTTYGEN(ible(n)||n.form||n.hasAttribute('formaction')||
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
  const attachmentsReady = () => !attachmentReques)DOTTYGEN"
LR"DOTTYGEN(t || (attachmentUi && attachmentUi(idFromUrl,attachmentRequest).ready);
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
      composerCleared: !!findEditor() && !)DOTTYGEN"
LR"DOTTYGEN(normal(editorValue(findEditor()))};
  } catch(er) {
    return {ok:false,submitted,confirmed:false,reason:submitted?'submitted-unconfirmed':'ui-send-failed',priorUserId};
  }
})(function personalDotId(value) {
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
},{"kind":"send","text":"DOTTY_NATIVE_TEXT_0123456789","expectedId":"DOTTY_NATIVE_ID_0123456789"},null,function replyImageCandidate(row){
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
}))DOTTYGEN";
inline constexpr wchar_t js_choice[]=LR"DOTTYGEN((async function uiBridge(idFromUrl, request, attachmentUi=null, imageCandidate=null) {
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
    for (let i=0; co)DOTTYGEN"
LR"DOTTYGEN(ntainer && i<6 && container !== document.body; i++, container=container.parentElement) {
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
    // The official call controls m)DOTTYGEN"
LR"DOTTYGEN(ay be in an overlay outside the message timeline.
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
      if(n.tagName!=='BUTTON'||!isVis)DOTTYGEN"
LR"DOTTYGEN(ible(n)||n.form||n.hasAttribute('formaction')||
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
  const attachmentsReady = () => !attachmentReques)DOTTYGEN"
LR"DOTTYGEN(t || (attachmentUi && attachmentUi(idFromUrl,attachmentRequest).ready);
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
      composerCleared: !!findEditor() && !)DOTTYGEN"
LR"DOTTYGEN(normal(editorValue(findEditor()))};
  } catch(er) {
    return {ok:false,submitted,confirmed:false,reason:submitted?'submitted-unconfirmed':'ui-send-failed',priorUserId};
  }
})(function personalDotId(value) {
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
},{"kind":"language","expectedId":"DOTTY_NATIVE_ID_0123456789","card":{"id":"DOTTY_NATIVE_CARD_0123456789","labels":["DOTTY_NATIVE_A","DOTTY_NATIVE_B"],"selected":null,"kind":"choice"},"label":"DOTTY_NATIVE_LABEL_0123456789"},null,function replyImageCandidate(row){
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
}))DOTTYGEN";
inline constexpr wchar_t js_attach_prepare[]=LR"DOTTYGEN((function attachmentUi(idFromUrl,request,postedRow=null) {
  const personalId=idFromUrl(location.href);
  const fail=(reason,extra={})=>({ok:false,ready:false,reason,...extra});
  if(!personalId||personalId!==request.expectedId)return fail('not-attachment-target');
  if(!request.files?.length)return fail('invalid-attachments');
  const normal=s=>String(s??'').trim().normalize('NFC');
  const names=request.files.map(f=>normal(f.name));
  const blocked='aside,nav,[role=dialog],[role=alert],[hidden],[aria-hidden=true]';
  const visible=el=>{
    if(!el||el.closest(blocked)||!el.getClientRects().length)return false;
    const css=getComputedStyle(el);
    return css.display!=='none'&&css.visibility!=='hidden'&&css.visibility!=='collapse';
  };
  const enabled=el=>!!el&&!el.disabled&&!el.readOnly&&el.getAttribute('aria-disabled')!=='true';
  const label=el=>normal(el.getAttribute('aria-label')||el.getAttribute('title')||el.textContent).toLowerCase();
  const chipSelector='[data-file-name],[data-filename],[data-testid*="attachment"],[data-testid*="file-preview"],[data-testid*="file-chip"],.attachment-chip,.file-chip,.attachment-preview,.file-preview,[class*="attachment-card"],[class*="file-card"]';
  function chips(scope) {
    const all=[...scope.querySelectorAll(chipSelector)].filter(visible);
    // Name can be inside text or a file-name label. Match a whole field, not a substring.
    return all.filter(el=>!['BUTTON','INPUT','LABEL'].includes(el.tagName)&&
      !el.closest('button,[role=button]')&&
      (el.hasAttribute('data-file-name')||el.hasAttribute('data-filename')||
       /(?:chip|preview|card|item)/i.test(String(el.getAttribute('data-testid')||'')+' '+String(el.className||''))||
       !!el.querySelector('button,[role=button]')));
  }
  function evidence(scope) {
    const found=new Set();
    function hasName(el,n) {
      const fields=[el.getAttribute('data-file-name'),el.getAttribute('data-filename'),el.getAttribute('title'),el.getAttribute('aria-label'),el.innerText,el.textContent];
      if(fields.some(v=>normal(v)===n))return true;
      return [...el.querySelectorAll('[title],[aria-label],[data-file-name],[data-filename],span,p,div')].some(child=>
        visible(child)&&[child.getAttribute('title'),child.getAttribute('aria-label'),child.getAttribute('data-file-name'),child.getAttribute('data-filename'),child.innerText,child.textContent].some(v=>normal(v)===n));
    }
    const candidates=chips(scope);
    for(const n of names) if(candidates.some(el=>hasName(el,n)))found.add(n);
    // Unknown chips = unrelated draft or UI we can't safely confirm.
    // Allow only named candidates or wrappers containing at least one named child.
    const extra=candidates.some(el=>!names.some(n=>hasName(el,n)));
    return {found:[...found],extra,count:candidates.length};
  }
  if(request.kind==='posted') {
    if(!postedRow || !postedRow.classList.contains('self'))return fail('posted-row-unavailable');
    const e=evidence(postedRow);
    return e.found.length===names.length&&!e.extra?{ok:true,ready:true,reason:'posted-attachments-observed'}:fail('posted-attachments-unconfirmed');
  }
  const roots=[...document.querySelectorAll('main.thread-pane')].filter(visible);
  if(roots.length!==1)return fail('thread-not-unique');
  const root=roots[0];
  const editors=scope=>[...scope.querySelectorAll('textarea,[contenteditable=true]')].filter(el=>visible(el)&&enabled(el)&&!el.closest('article.message-row'));
  let ed=editors(root);
  if(!ed.length)ed=editors(document);
  if(ed.length!==1)return fail('composer-not-unique');
  const editor=ed[0];
  const draft=String(editor.tagName==='TEXTAREA'||editor.tagName==='INPUT'?editor.value:(editor.innerText??editor.textContent)).replace(/\u200b/g,'').trim();
  if(request.kind==='prepare'&&draft)return fail('existing-draft');
  const inputs=scope=>[...scope.querySelectorAll('input[type=file]')].filter(el=>enabled(el)&&
    !el.closest('aside,nav,[role=dialog],[role=alert],article.message-row')))DOTTYGEN"
LR"DOTTYGEN(;
  const scopes=[];
  const form=editor.closest('form'); if(form)scopes.push(form);
  let container=editor.parentElement;
  for(let i=0;container&&i<6&&container!==document.body;i++,container=container.parentElement)if(!scopes.includes(container))scopes.push(container);
  // A thread-wide search could accidentally affect a different upload widget or previous message.
  const allowed=scopes.filter(el=>!el.querySelector('article.message-row'));
  const scope=allowed.find(el=>inputs(el).length>0);
  if(!scope)return fail('file-input-not-found');
  const fileInputs=inputs(scope);
  if(fileInputs.length!==1)return fail('file-input-not-unique');
  const input=fileInputs[0];
  const sendLabels=new Set(['send','send message','send prompt','senden','nachricht senden','nachricht abschicken','abschicken','envoyer','envoyer un message','envoyer le message','send message to dot','nachricht an dot senden','send to dot','an dot senden']);
  const sends=allowed.slice(allowed.indexOf(scope)).map(s=>[...s.querySelectorAll('button,[role=button]')].filter(el=>visible(el)&&
    (sendLabels.has(label(el))||(!label(el)&&['send-button','composer-send-button','send-message','send-message-button','dot-send-button'].includes(el.getAttribute('data-testid')))))).find(b=>b.length)||[];
  const stopLabels=new Set(['stop generating','stop response','stop responding','stop generation','stoppen','antwort stoppen','antwort abbrechen','generierung stoppen','arrêter la génération','arrêter la réponse']);
  if([...root.querySelectorAll('button,[role=button]')].some(el=>visible(el)&&enabled(el)&&stopLabels.has(label(el))))return fail('response-in-progress');
  const selected=[...(input.files||[])].map(f=>normal(f.name));
  // Look for previews in the largest scoped composer, provided it still contains no history.
  const previewScope=allowed[allowed.length-1]||scope;
  const e=evidence(previewScope);
  if(request.kind==='prepare'){
    if(selected.length||e.count)return fail('existing-attachments');
    if(names.length>1&&!input.multiple)return fail('file-input-not-multiple');
    // Marker is private to this operation and contains only a random alphanumeric nonce.
    const old=[...document.querySelectorAll('[data-dotty-attachment-target],[data-dotty-attachment-scope]')];
    if(old.length)return fail('existing-attachment-operation');
    input.setAttribute('data-dotty-attachment-target',request.marker);
    scope.setAttribute('data-dotty-attachment-scope',request.marker);
    return {ok:true,ready:false,reason:'file-input-prepared',selector:'input[type="file"][data-dotty-attachment-target="'+request.marker+'"]'};
  }
  if(selected.some(n=>!names.includes(n))||e.extra)return fail('unexpected-attachments');
  const scopeMarkers=[...document.querySelectorAll('[data-dotty-attachment-scope]')];
  if(scopeMarkers.length!==1||scopeMarkers[0]!==scope||scope.getAttribute('data-dotty-attachment-scope')!==request.marker)return fail('attachment-scope-changed');
  const markerMatches=[...document.querySelectorAll('[data-dotty-attachment-target]')];
  if(markerMatches.some(el=>el!==input||el.getAttribute('data-dotty-attachment-target')!==request.marker))return fail('attachment-target-changed');
  const progress=[...previewScope.querySelectorAll('[role=progressbar],[aria-busy=true],[data-testid*="uploading"],[data-upload-state="uploading"]')].some(visible);
  const errors=[...previewScope.querySelectorAll('[role=alert],[data-upload-state="error"],[data-testid*="upload-error"]')].some(el=>
    el.getClientRects().length&&/upload|datei|attachment|fichier|error|fehler/i.test(label(el)));
  if(errors)return fail('attachment-upload-error');
  if(progress)return fail('attachment-upload-in-progress',{found:e.found});
  if(e.found.length!==names.length)return fail('attachment-previews-unconfirmed',{found:e.found});
  if(sends.length!==1||!enabled(sends[0]))return fail('attachment-send-not-ready',{found:e.found});
  return {ok:true,ready:true,reason:'attachments-observed-and-send-enabl)DOTTYGEN"
LR"DOTTYGEN(ed',found:e.found};
})(function personalDotId(value) {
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
},{"kind":"prepare","expectedId":"DOTTY_NATIVE_ID_0123456789","files":[{"name":"DOTTY_NATIVE_FILE_0123456789.txt","size":123}],"marker":"DOTTY_NATIVE_NONCE_0123456789"}))DOTTYGEN";
inline constexpr wchar_t js_attach_status[]=LR"DOTTYGEN((function attachmentUi(idFromUrl,request,postedRow=null) {
  const personalId=idFromUrl(location.href);
  const fail=(reason,extra={})=>({ok:false,ready:false,reason,...extra});
  if(!personalId||personalId!==request.expectedId)return fail('not-attachment-target');
  if(!request.files?.length)return fail('invalid-attachments');
  const normal=s=>String(s??'').trim().normalize('NFC');
  const names=request.files.map(f=>normal(f.name));
  const blocked='aside,nav,[role=dialog],[role=alert],[hidden],[aria-hidden=true]';
  const visible=el=>{
    if(!el||el.closest(blocked)||!el.getClientRects().length)return false;
    const css=getComputedStyle(el);
    return css.display!=='none'&&css.visibility!=='hidden'&&css.visibility!=='collapse';
  };
  const enabled=el=>!!el&&!el.disabled&&!el.readOnly&&el.getAttribute('aria-disabled')!=='true';
  const label=el=>normal(el.getAttribute('aria-label')||el.getAttribute('title')||el.textContent).toLowerCase();
  const chipSelector='[data-file-name],[data-filename],[data-testid*="attachment"],[data-testid*="file-preview"],[data-testid*="file-chip"],.attachment-chip,.file-chip,.attachment-preview,.file-preview,[class*="attachment-card"],[class*="file-card"]';
  function chips(scope) {
    const all=[...scope.querySelectorAll(chipSelector)].filter(visible);
    // Name can be inside text or a file-name label. Match a whole field, not a substring.
    return all.filter(el=>!['BUTTON','INPUT','LABEL'].includes(el.tagName)&&
      !el.closest('button,[role=button]')&&
      (el.hasAttribute('data-file-name')||el.hasAttribute('data-filename')||
       /(?:chip|preview|card|item)/i.test(String(el.getAttribute('data-testid')||'')+' '+String(el.className||''))||
       !!el.querySelector('button,[role=button]')));
  }
  function evidence(scope) {
    const found=new Set();
    function hasName(el,n) {
      const fields=[el.getAttribute('data-file-name'),el.getAttribute('data-filename'),el.getAttribute('title'),el.getAttribute('aria-label'),el.innerText,el.textContent];
      if(fields.some(v=>normal(v)===n))return true;
      return [...el.querySelectorAll('[title],[aria-label],[data-file-name],[data-filename],span,p,div')].some(child=>
        visible(child)&&[child.getAttribute('title'),child.getAttribute('aria-label'),child.getAttribute('data-file-name'),child.getAttribute('data-filename'),child.innerText,child.textContent].some(v=>normal(v)===n));
    }
    const candidates=chips(scope);
    for(const n of names) if(candidates.some(el=>hasName(el,n)))found.add(n);
    // Unknown chips = unrelated draft or UI we can't safely confirm.
    // Allow only named candidates or wrappers containing at least one named child.
    const extra=candidates.some(el=>!names.some(n=>hasName(el,n)));
    return {found:[...found],extra,count:candidates.length};
  }
  if(request.kind==='posted') {
    if(!postedRow || !postedRow.classList.contains('self'))return fail('posted-row-unavailable');
    const e=evidence(postedRow);
    return e.found.length===names.length&&!e.extra?{ok:true,ready:true,reason:'posted-attachments-observed'}:fail('posted-attachments-unconfirmed');
  }
  const roots=[...document.querySelectorAll('main.thread-pane')].filter(visible);
  if(roots.length!==1)return fail('thread-not-unique');
  const root=roots[0];
  const editors=scope=>[...scope.querySelectorAll('textarea,[contenteditable=true]')].filter(el=>visible(el)&&enabled(el)&&!el.closest('article.message-row'));
  let ed=editors(root);
  if(!ed.length)ed=editors(document);
  if(ed.length!==1)return fail('composer-not-unique');
  const editor=ed[0];
  const draft=String(editor.tagName==='TEXTAREA'||editor.tagName==='INPUT'?editor.value:(editor.innerText??editor.textContent)).replace(/\u200b/g,'').trim();
  if(request.kind==='prepare'&&draft)return fail('existing-draft');
  const inputs=scope=>[...scope.querySelectorAll('input[type=file]')].filter(el=>enabled(el)&&
    !el.closest('aside,nav,[role=dialog],[role=alert],article.message-row')))DOTTYGEN"
LR"DOTTYGEN(;
  const scopes=[];
  const form=editor.closest('form'); if(form)scopes.push(form);
  let container=editor.parentElement;
  for(let i=0;container&&i<6&&container!==document.body;i++,container=container.parentElement)if(!scopes.includes(container))scopes.push(container);
  // A thread-wide search could accidentally affect a different upload widget or previous message.
  const allowed=scopes.filter(el=>!el.querySelector('article.message-row'));
  const scope=allowed.find(el=>inputs(el).length>0);
  if(!scope)return fail('file-input-not-found');
  const fileInputs=inputs(scope);
  if(fileInputs.length!==1)return fail('file-input-not-unique');
  const input=fileInputs[0];
  const sendLabels=new Set(['send','send message','send prompt','senden','nachricht senden','nachricht abschicken','abschicken','envoyer','envoyer un message','envoyer le message','send message to dot','nachricht an dot senden','send to dot','an dot senden']);
  const sends=allowed.slice(allowed.indexOf(scope)).map(s=>[...s.querySelectorAll('button,[role=button]')].filter(el=>visible(el)&&
    (sendLabels.has(label(el))||(!label(el)&&['send-button','composer-send-button','send-message','send-message-button','dot-send-button'].includes(el.getAttribute('data-testid')))))).find(b=>b.length)||[];
  const stopLabels=new Set(['stop generating','stop response','stop responding','stop generation','stoppen','antwort stoppen','antwort abbrechen','generierung stoppen','arrêter la génération','arrêter la réponse']);
  if([...root.querySelectorAll('button,[role=button]')].some(el=>visible(el)&&enabled(el)&&stopLabels.has(label(el))))return fail('response-in-progress');
  const selected=[...(input.files||[])].map(f=>normal(f.name));
  // Look for previews in the largest scoped composer, provided it still contains no history.
  const previewScope=allowed[allowed.length-1]||scope;
  const e=evidence(previewScope);
  if(request.kind==='prepare'){
    if(selected.length||e.count)return fail('existing-attachments');
    if(names.length>1&&!input.multiple)return fail('file-input-not-multiple');
    // Marker is private to this operation and contains only a random alphanumeric nonce.
    const old=[...document.querySelectorAll('[data-dotty-attachment-target],[data-dotty-attachment-scope]')];
    if(old.length)return fail('existing-attachment-operation');
    input.setAttribute('data-dotty-attachment-target',request.marker);
    scope.setAttribute('data-dotty-attachment-scope',request.marker);
    return {ok:true,ready:false,reason:'file-input-prepared',selector:'input[type="file"][data-dotty-attachment-target="'+request.marker+'"]'};
  }
  if(selected.some(n=>!names.includes(n))||e.extra)return fail('unexpected-attachments');
  const scopeMarkers=[...document.querySelectorAll('[data-dotty-attachment-scope]')];
  if(scopeMarkers.length!==1||scopeMarkers[0]!==scope||scope.getAttribute('data-dotty-attachment-scope')!==request.marker)return fail('attachment-scope-changed');
  const markerMatches=[...document.querySelectorAll('[data-dotty-attachment-target]')];
  if(markerMatches.some(el=>el!==input||el.getAttribute('data-dotty-attachment-target')!==request.marker))return fail('attachment-target-changed');
  const progress=[...previewScope.querySelectorAll('[role=progressbar],[aria-busy=true],[data-testid*="uploading"],[data-upload-state="uploading"]')].some(visible);
  const errors=[...previewScope.querySelectorAll('[role=alert],[data-upload-state="error"],[data-testid*="upload-error"]')].some(el=>
    el.getClientRects().length&&/upload|datei|attachment|fichier|error|fehler/i.test(label(el)));
  if(errors)return fail('attachment-upload-error');
  if(progress)return fail('attachment-upload-in-progress',{found:e.found});
  if(e.found.length!==names.length)return fail('attachment-previews-unconfirmed',{found:e.found});
  if(sends.length!==1||!enabled(sends[0]))return fail('attachment-send-not-ready',{found:e.found});
  return {ok:true,ready:true,reason:'attachments-observed-and-send-enabl)DOTTYGEN"
LR"DOTTYGEN(ed',found:e.found};
})(function personalDotId(value) {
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
},{"kind":"status","expectedId":"DOTTY_NATIVE_ID_0123456789","files":[{"name":"DOTTY_NATIVE_FILE_0123456789.txt","size":123}],"marker":"DOTTY_NATIVE_NONCE_0123456789"}))DOTTYGEN";
inline constexpr wchar_t js_attach_clear[]=LR"DOTTYGEN((function(idFromUrl,id,nonce){
    if(idFromUrl(location.href)!==id)return false;
    for(const el of document.querySelectorAll('[data-dotty-attachment-target]')) if(el.getAttribute('data-dotty-attachment-target')===nonce)el.removeAttribute('data-dotty-attachment-target');
    for(const el of document.querySelectorAll('[data-dotty-attachment-scope]')) if(el.getAttribute('data-dotty-attachment-scope')===nonce)el.removeAttribute('data-dotty-attachment-scope');
    return true;
  })(function personalDotId(value) {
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
},"DOTTY_NATIVE_ID_0123456789","DOTTY_NATIVE_NONCE_0123456789"))DOTTYGEN";
inline constexpr wchar_t js_send_attached[]=LR"DOTTYGEN((async function uiBridge(idFromUrl, request, attachmentUi=null, imageCandidate=null) {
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
    for (let i=0; co)DOTTYGEN"
LR"DOTTYGEN(ntainer && i<6 && container !== document.body; i++, container=container.parentElement) {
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
    // The official call controls m)DOTTYGEN"
LR"DOTTYGEN(ay be in an overlay outside the message timeline.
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
      if(n.tagName!=='BUTTON'||!isVis)DOTTYGEN"
LR"DOTTYGEN(ible(n)||n.form||n.hasAttribute('formaction')||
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
  const attachmentsReady = () => !attachmentReques)DOTTYGEN"
LR"DOTTYGEN(t || (attachmentUi && attachmentUi(idFromUrl,attachmentRequest).ready);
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
      composerCleared: !!findEditor() && !)DOTTYGEN"
LR"DOTTYGEN(normal(editorValue(findEditor()))};
  } catch(er) {
    return {ok:false,submitted,confirmed:false,reason:submitted?'submitted-unconfirmed':'ui-send-failed',priorUserId};
  }
})(function personalDotId(value) {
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
},{"kind":"send","text":"DOTTY_NATIVE_TEXT_0123456789","expectedId":"DOTTY_NATIVE_ID_0123456789","attachments":{"kind":"status","expectedId":"DOTTY_NATIVE_ID_0123456789","files":[{"name":"DOTTY_NATIVE_FILE_0123456789.txt","size":123}],"marker":"DOTTY_NATIVE_NONCE_0123456789"}},function attachmentUi(idFromUrl,request,postedRow=null) {
  const personalId=idFromUrl(location.href);
  const fail=(reason,extra={})=>({ok:false,ready:false,reason,...extra});
  if(!personalId||personalId!==request.expectedId)return fail('not-attachment-target');
  if(!request.files?.length)return fail('invalid-attachments');
  const normal=s=>String(s??'').trim().normalize('NFC');
  const names=request.files.map(f=>normal(f.name));
  const blocked='aside,nav,[role=dialog],[role=alert],[hidden],[aria-hidden=true]';
  const visible=el=>{
    if(!el||el.closest(blocked)||!el.getClientRects().length)return false;
    const css=getComputedStyle(el);
    return css.display!=='none'&&css.visibility!=='hidden'&&css.visibility!=='collapse';
  };
  const enabled=el=>!!el&&!el.disabled&&!el.readOnly&&el.getAttribute('aria-disabled')!=='true';
  const label=el=>normal(el.getAttribute('aria-label')||el.getAttribute('title')||el.textContent).toLowerCase();
  const chipSelector='[data-file-name],[data-filename],[data-testid*="attachment"],[data-testid*="file-preview"],[data-testid*="file-chip"],.attachment-chip,.file-chip,.attachment-preview,.file-preview,[class*="attachment-card"],[class*="file-card"]';
  function chips(scope) {
    const all=[...scope.querySelectorAll(chipSelector)].filter(visible);
    // Name can be inside text or a file-name label. Match a whole field, not a substring.
    return all.filter(el=>!['BUTTON','INPUT','LABEL'].includes(el.tagName)&&
      !el.closest('button,[role=button]')&&
      (el.hasAttribute('data-file-name')||el.hasAttribute('data-filename')||
       /(?:chip|preview|card|item)/i.test(String(el.getAttribute('data-testid')||'')+' '+String(el.className||''))||
       !!el.querySelector('button,[role=button]')));
  }
  function evidence(scope) {
    const found=new Set();
    function hasName(el,n) {
      const fields=[el.getAttribute('data-file-name'),el.getAttribute('data-filename'),el.getAttribute('title'),el.getAttribute('aria-label'),el.innerText,el.textContent];
      if(fields.some(v=>normal(v)===n))return true;
      return [...el.querySelectorAll('[title],[aria-label],[data-file-name],[data-filename],span,p,div')].some(child=>
        visible(child)&&[child.getAttribute('title'),child.getAttribute('aria-label'),child.getAttribute('data-file-name'),child.getAttribute('data-filename'),child.innerText,child.textContent].some(v=>normal(v)===n));
    }
    const candidates=chips(scope);
    for(const n of names) if(candidates.some(el=>hasName(el,n)))found.add(n);
    // Unknown chips = unrelated draft or UI we can't safely confirm.
    // Allow only named candidates or wrappers containing at least one named child.
    const extra=candidates.some(el=>!names.some(n=>hasName(el,n)));
    return {found:[...found],extr)DOTTYGEN"
LR"DOTTYGEN(a,count:candidates.length};
  }
  if(request.kind==='posted') {
    if(!postedRow || !postedRow.classList.contains('self'))return fail('posted-row-unavailable');
    const e=evidence(postedRow);
    return e.found.length===names.length&&!e.extra?{ok:true,ready:true,reason:'posted-attachments-observed'}:fail('posted-attachments-unconfirmed');
  }
  const roots=[...document.querySelectorAll('main.thread-pane')].filter(visible);
  if(roots.length!==1)return fail('thread-not-unique');
  const root=roots[0];
  const editors=scope=>[...scope.querySelectorAll('textarea,[contenteditable=true]')].filter(el=>visible(el)&&enabled(el)&&!el.closest('article.message-row'));
  let ed=editors(root);
  if(!ed.length)ed=editors(document);
  if(ed.length!==1)return fail('composer-not-unique');
  const editor=ed[0];
  const draft=String(editor.tagName==='TEXTAREA'||editor.tagName==='INPUT'?editor.value:(editor.innerText??editor.textContent)).replace(/\u200b/g,'').trim();
  if(request.kind==='prepare'&&draft)return fail('existing-draft');
  const inputs=scope=>[...scope.querySelectorAll('input[type=file]')].filter(el=>enabled(el)&&
    !el.closest('aside,nav,[role=dialog],[role=alert],article.message-row'));
  const scopes=[];
  const form=editor.closest('form'); if(form)scopes.push(form);
  let container=editor.parentElement;
  for(let i=0;container&&i<6&&container!==document.body;i++,container=container.parentElement)if(!scopes.includes(container))scopes.push(container);
  // A thread-wide search could accidentally affect a different upload widget or previous message.
  const allowed=scopes.filter(el=>!el.querySelector('article.message-row'));
  const scope=allowed.find(el=>inputs(el).length>0);
  if(!scope)return fail('file-input-not-found');
  const fileInputs=inputs(scope);
  if(fileInputs.length!==1)return fail('file-input-not-unique');
  const input=fileInputs[0];
  const sendLabels=new Set(['send','send message','send prompt','senden','nachricht senden','nachricht abschicken','abschicken','envoyer','envoyer un message','envoyer le message','send message to dot','nachricht an dot senden','send to dot','an dot senden']);
  const sends=allowed.slice(allowed.indexOf(scope)).map(s=>[...s.querySelectorAll('button,[role=button]')].filter(el=>visible(el)&&
    (sendLabels.has(label(el))||(!label(el)&&['send-button','composer-send-button','send-message','send-message-button','dot-send-button'].includes(el.getAttribute('data-testid')))))).find(b=>b.length)||[];
  const stopLabels=new Set(['stop generating','stop response','stop responding','stop generation','stoppen','antwort stoppen','antwort abbrechen','generierung stoppen','arrêter la génération','arrêter la réponse']);
  if([...root.querySelectorAll('button,[role=button]')].some(el=>visible(el)&&enabled(el)&&stopLabels.has(label(el))))return fail('response-in-progress');
  const selected=[...(input.files||[])].map(f=>normal(f.name));
  // Look for previews in the largest scoped composer, provided it still contains no history.
  const previewScope=allowed[allowed.length-1]||scope;
  const e=evidence(previewScope);
  if(request.kind==='prepare'){
    if(selected.length||e.count)return fail('existing-attachments');
    if(names.length>1&&!input.multiple)return fail('file-input-not-multiple');
    // Marker is private to this operation and contains only a random alphanumeric nonce.
    const old=[...document.querySelectorAll('[data-dotty-attachment-target],[data-dotty-attachment-scope]')];
    if(old.length)return fail('existing-attachment-operation');
    input.setAttribute('data-dotty-attachment-target',request.marker);
    scope.setAttribute('data-dotty-attachment-scope',request.marker);
    return {ok:true,ready:false,reason:'file-input-prepared',selector:'input[type="file"][data-dotty-attachment-target="'+request.marker+'"]'};
  }
  if(selected.some(n=>!names.includes(n))||e.extra)return fail('unexpected-attachments');
  const scopeMarkers=[...document.querySelectorAll('[data-dotty-attachment-s)DOTTYGEN"
LR"DOTTYGEN(cope]')];
  if(scopeMarkers.length!==1||scopeMarkers[0]!==scope||scope.getAttribute('data-dotty-attachment-scope')!==request.marker)return fail('attachment-scope-changed');
  const markerMatches=[...document.querySelectorAll('[data-dotty-attachment-target]')];
  if(markerMatches.some(el=>el!==input||el.getAttribute('data-dotty-attachment-target')!==request.marker))return fail('attachment-target-changed');
  const progress=[...previewScope.querySelectorAll('[role=progressbar],[aria-busy=true],[data-testid*="uploading"],[data-upload-state="uploading"]')].some(visible);
  const errors=[...previewScope.querySelectorAll('[role=alert],[data-upload-state="error"],[data-testid*="upload-error"]')].some(el=>
    el.getClientRects().length&&/upload|datei|attachment|fichier|error|fehler/i.test(label(el)));
  if(errors)return fail('attachment-upload-error');
  if(progress)return fail('attachment-upload-in-progress',{found:e.found});
  if(e.found.length!==names.length)return fail('attachment-previews-unconfirmed',{found:e.found});
  if(sends.length!==1||!enabled(sends[0]))return fail('attachment-send-not-ready',{found:e.found});
  return {ok:true,ready:true,reason:'attachments-observed-and-send-enabled',found:e.found};
},function replyImageCandidate(row){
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
}))DOTTYGEN";
inline constexpr wchar_t js_observe[]=LR"DOTTYGEN((function observerUi(idFromUrl, expectedId, nonce, remove=false) {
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
      // changes inspect inserted/removed )DOTTYGEN"
LR"DOTTYGEN(nodes and message ancestors, not root text.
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
})(function personalDotId(value) {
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
},"DOTTY_NATIVE_ID_0123456789","DOTTY_NATIVE_NONCE_0123456789",false))DOTTYGEN";
inline constexpr wchar_t js_observe_clear[]=LR"DOTTYGEN((function observerUi(idFromUrl, expectedId, nonce, remove=false) {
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
      // changes inspect inserted/removed )DOTTYGEN"
LR"DOTTYGEN(nodes and message ancestors, not root text.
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
})(function personalDotId(value) {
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
},null,"DOTTY_NATIVE_NONCE_0123456789",true))DOTTYGEN";
inline constexpr wchar_t js_read[]=LR"DOTTYGEN((() => {const idFromUrl=function personalDotId(value) {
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
};const expected="DOTTY_NATIVE_ID_0123456789",id="DOTTY_NATIVE_ROW_0123456789";if(!expected||idFromUrl(location.href)!==expected||typeof id!=='string')return false;
 const visible=el=>!!el&&el.getClientRects().length&&!el.closest('aside,nav,[hidden],[aria-hidden=true]')&&(!globalThis.getComputedStyle||!['hidden','collapse'].includes(getComputedStyle(el).visibility)&&getComputedStyle(el).display!=='none');
 const roots=[...document.querySelectorAll('main.thread-pane')].filter(visible);if(roots.length!==1)return false;
 const rows=[...roots[0].querySelectorAll('article.message-row[data-message-id]')].filter(x=>x.getAttribute('data-message-id')===id&&!x.classList.contains('self')&&visible(x));if(rows.length!==1)return false;
 const labels=new Set(['read aloud','vorlesen','lire à voix haute']);
 const matches=[...rows[0].querySelectorAll('button,[role=button],[role=menuitem]')].filter(el=>visible(el)&&!el.disabled&&el.getAttribute('aria-disabled')!=='true'&&labels.has((el.getAttribute('aria-label')||el.getAttribute('title')||el.textContent||'').trim().toLowerCase()));
 if(matches.length!==1)return false;matches[0].click();return true;})())DOTTYGEN";
inline constexpr wchar_t js_image_rect[]=LR"DOTTYGEN((function pixels(idFromUrl,candidate,expected,id,rectOnly=false){
  if(!expected||idFromUrl(location.href)!==expected||!id)return null;
  const visible=el=>!!el.getClientRects().length&&!el.closest('aside,nav,[hidden],[aria-hidden=true],[role=dialog]')&&
    getComputedStyle(el).visibility==='visible'&&Number(getComputedStyle(el).opacity)>0;
  const roots=[...document.querySelectorAll('main.thread-pane')].filter(visible);
  if(roots.length!==1)return null;
  const rows=[...roots[0].querySelectorAll('article.message-row[data-message-id]')].filter(visible);
  const row=rows.at(-1);
  if(!row||row.classList.contains('self')||row.getAttribute('data-message-id')!==id)return null;
  const img=candidate(row);
  if(!img)return null;
  const w=img.naturalWidth,h=img.naturalHeight;
  if(rectOnly){
    const r=img.getBoundingClientRect();
    const x=Math.ceil(r.x),y=Math.ceil(r.y),width=Math.floor(r.right)-x,height=Math.floor(r.bottom)-y;
    if(x<0||y<0||width<32||height<32||x+width>innerWidth||y+height>innerHeight||width*height>2000000)return null;
    // Confirm the exact visible image, not other content or an overlay.
    for(const [px,py] of [[x+2,y+2],[x+width-2,y+2],[x+width-2,y+height-2],[x+2,y+height-2],[x+width/2,y+height/2]]){
      if(document.elementFromPoint(px,py)!==img)return null;
    }
    return {x,y,width,height};
  }
  const canvas=document.createElement('canvas'),scale=Math.min(1,1280/Math.max(w,h));
  canvas.width=Math.round(w*scale);canvas.height=Math.round(h*scale);
  try{
    canvas.getContext('2d').drawImage(img,0,0,canvas.width,canvas.height);
    const url=canvas.toDataURL('image/png');
    return url.length<=8000000?url:null;
  }catch{return null;} // Respect cross-origin canvas restrictions.
})(function personalDotId(value) {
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
},function replyImageCandidate(row){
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
},"DOTTY_NATIVE_ID_0123456789","DOTTY_NATIVE_ROW_0123456789",true))DOTTYGEN";
inline constexpr wchar_t js_image_data[]=LR"DOTTYGEN((function pixels(idFromUrl,candidate,expected,id,rectOnly=false){
  if(!expected||idFromUrl(location.href)!==expected||!id)return null;
  const visible=el=>!!el.getClientRects().length&&!el.closest('aside,nav,[hidden],[aria-hidden=true],[role=dialog]')&&
    getComputedStyle(el).visibility==='visible'&&Number(getComputedStyle(el).opacity)>0;
  const roots=[...document.querySelectorAll('main.thread-pane')].filter(visible);
  if(roots.length!==1)return null;
  const rows=[...roots[0].querySelectorAll('article.message-row[data-message-id]')].filter(visible);
  const row=rows.at(-1);
  if(!row||row.classList.contains('self')||row.getAttribute('data-message-id')!==id)return null;
  const img=candidate(row);
  if(!img)return null;
  const w=img.naturalWidth,h=img.naturalHeight;
  if(rectOnly){
    const r=img.getBoundingClientRect();
    const x=Math.ceil(r.x),y=Math.ceil(r.y),width=Math.floor(r.right)-x,height=Math.floor(r.bottom)-y;
    if(x<0||y<0||width<32||height<32||x+width>innerWidth||y+height>innerHeight||width*height>2000000)return null;
    // Confirm the exact visible image, not other content or an overlay.
    for(const [px,py] of [[x+2,y+2],[x+width-2,y+2],[x+width-2,y+height-2],[x+2,y+height-2],[x+width/2,y+height/2]]){
      if(document.elementFromPoint(px,py)!==img)return null;
    }
    return {x,y,width,height};
  }
  const canvas=document.createElement('canvas'),scale=Math.min(1,1280/Math.max(w,h));
  canvas.width=Math.round(w*scale);canvas.height=Math.round(h*scale);
  try{
    canvas.getContext('2d').drawImage(img,0,0,canvas.width,canvas.height);
    const url=canvas.toDataURL('image/png');
    return url.length<=8000000?url:null;
  }catch{return null;} // Respect cross-origin canvas restrictions.
})(function personalDotId(value) {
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
},function replyImageCandidate(row){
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
},"DOTTY_NATIVE_ID_0123456789","DOTTY_NATIVE_ROW_0123456789",false))DOTTYGEN";
}
