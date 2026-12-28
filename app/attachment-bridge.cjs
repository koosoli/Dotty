'use strict';
// Attach only through the official browser file input. No file contents, credentials,
// network endpoints, input event fabrication or upload retries are handled by this module.
const {personalDotId}=require('./dot-bridge.cjs');
const MIB=1024*1024;
function validateAttachmentMetadata(files) {
  if(!Array.isArray(files)||files.length<1||files.length>20) return null;
  const seen=new Set(), out=[];
  for(const f of files) {
    if(!f || typeof f.name!=='string'||!f.name.trim()||f.name.length>255||
      /[\\/\u0000-\u001f\u007f]/u.test(f.name)||f.name==='.'||f.name==='..'||
      !Number.isSafeInteger(f.size)||f.size<0) return null;
    const name=f.name.normalize('NFC');
    if(seen.has(name.toLocaleLowerCase()))return null;
    seen.add(name.toLocaleLowerCase());
    const image=/^image\//i.test(String(f.type??''))||/\.(?:png|jpe?g|gif|webp|bmp|tiff?|heic|heif|avif|svg|ico)$/i.test(name);
    if(f.size>(image?20:512)*MIB)return null;
    out.push({name,size:f.size});
  }
  return out;
}
function validMarker(marker){return typeof marker==='string'&&/^[a-zA-Z0-9_-]{16,96}$/.test(marker);}

// Serialised as a function. All helpers below depend only on DOM and request.
// Inspectors never read document history except the caller-provided posted row.
function attachmentUi(idFromUrl,request,postedRow=null) {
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
  return {ok:true,ready:true,reason:'attachments-observed-and-send-enabled',found:e.found};
}
function requestFor(kind,url,files,marker) {
  return {kind,expectedId:personalDotId(url)||'!invalid-target',files:validateAttachmentMetadata(files),marker:validMarker(marker)?marker:null};
}
function scriptFor(kind,url,files,marker){
  const req=requestFor(kind,url,files,marker);
  if(!req.files||!req.marker)return '({ok:false,ready:false,reason:"invalid-attachments"})';
  return '('+attachmentUi.toString()+')('+personalDotId.toString()+','+JSON.stringify(req).replace(/\u2028/g,'\\u2028').replace(/\u2029/g,'\\u2029')+')';
}
function prepareAttachmentScript(url,files,marker){return scriptFor('prepare',url,files,marker);}
function attachmentStatusScript(url,files,marker){return scriptFor('status',url,files,marker);}
function clearAttachmentMarkerScript(url,marker){
  if(!validMarker(marker))return 'false';
  const expected=personalDotId(url);if(!expected)return 'false';
  return '('+function(idFromUrl,id,nonce){
    if(idFromUrl(location.href)!==id)return false;
    for(const el of document.querySelectorAll('[data-dotty-attachment-target]')) if(el.getAttribute('data-dotty-attachment-target')===nonce)el.removeAttribute('data-dotty-attachment-target');
    for(const el of document.querySelectorAll('[data-dotty-attachment-scope]')) if(el.getAttribute('data-dotty-attachment-scope')===nonce)el.removeAttribute('data-dotty-attachment-scope');
    return true;
  }.toString()+')('+personalDotId.toString()+','+JSON.stringify(expected)+','+JSON.stringify(marker)+')';
}
module.exports={validateAttachmentMetadata,validMarker,prepareAttachmentScript,attachmentStatusScript,clearAttachmentMarkerScript,attachmentUi,requestFor};
