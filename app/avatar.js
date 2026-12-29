'use strict';
const $=id=>document.getElementById(id);
const api=window.dotty;
const words={
en:{
collapse:'Collapse',mascotTitle:'Click to chat · drag to move',closeApp:'Close Dotty',write:'Write',voice:'Talk',vision:'Vision',brain:'Brain',coding:'Coding',settings:'Settings',dotReply:"DOT'S REPLY",listen:'Listen',chatEmpty:'Ask me anything.',askPlaceholder:'What are we doing today?',openChat:'Open full chat ↗',send:'Send ↗',brainIntro:'Inside my little mind',brainDesc:'Shape how I work with you.',presets:'Personality presets',custom:'Custom instructions',instructions:'Your instructions',brainPlaceholder:'Tell me how to think and work…',brainNote:"These are your editable instructions, not OpenAI's internal system prompt.",saveDraft:'Save draft',applyDot:'Give to Dot ↗',codingIntro:'A little coding partner',codingDesc:'Choose a project and give your Dot a task.',projectFolder:'Project folder',chooseFolder:'Choose a folder…',codePlaceholder:'Describe the change or bug to fix.',undoPatch:'Undo',localCheck:'Local check',startWork:'Send to Dot',quota:'Coding tasks may use your ChatGPT Work or Codex allowance.',progress:'DOT UPDATES',noUpdates:'Progress will appear here when the Dot replies.',appearance:'Appearance',name:'Name',language:'Language',colour:'Colour',lilac:'Lilac',ocean:'Ocean',mint:'Mint',rose:'Rose',amber:'Amber',slate:'Slate',size:'Size',animations:'Animations',greeting:'Hover greeting',avatarTop:'Always above other windows',interaction:'Chat & voice',showWrite:'Show chat button',showVoice:'Show mic button',showBrain:'Show brain button',showCoding:'Show coding button',readAloudButton:'Read aloud button',changeVoice:'Change OpenAI voice ↗',chatSize:'Full-chat window size',small:'Small',medium:'Medium',large:'Large',chatTop:'Full chat always on top',alwaysExternal:'Open full chat in browser',replies:'Replies & notifications',replyBubbles:'Show reply bubbles',autoPopup:'Open bubble for unsolicited replies',showWhileOpen:'Show with full chat open',showText:'Show reply text',badge:'Unread count',sound:'New reply sound',timeout:'Auto-hide (seconds; 0 = never)',pollSeconds:'Refresh interval (seconds)',enableVision:'Show eye button',captureMax:'Maximum image edge',attachScreenshot:'Try to attach screenshot',privacy:'Only a still image you choose. Dotty never watches continuously.',windows:'Windows',ecoMode:'Eco mode',ecoNote:'After eight idle minutes, pause background updates until you return.',sleeping:'Taking a nap…',startup:'Start with Windows',save:'Save changes',chatTitle:'Chat',chatSub:'Your personal ChatGPT Dot',brainTitle:'My brain',brainSub:'Instructions & presets',settingsTitle:'Preferences',settingsSub:'Make Dotty your own',codingTitle:'Coding studio',codingSub:'Project, task and updates',connected:'Connected to your Dot',connecting:'Connecting to your Dot…',notConnected:'Open the official chat to connect your Dot.',busy:'Dot is working…',hello:'Hello!',newReply:'New reply',seeing:'Image sharing active',loading:'Loading…',saved:'Saved.',failed:'Could not complete the action.',voiceDot:'Select your Dot in the official chat first.',sent:'Sent to your Dot.',chooseProject:'Choose a project folder first.',draftSaved:'Draft saved.',working:'Working…',pending:'Sending…',hintLabel:'DOTTY NOTE',demoLabel:'PREVIEW',codingIdle:'Ready'
},
de:{
collapse:'Einklappen',mascotTitle:'Klicken zum Chatten · Ziehen zum Verschieben',closeApp:'Dotty beenden',write:'Schreiben',voice:'Reden',vision:'Sehen',brain:'Gehirn',coding:'Coding',settings:'Einstellungen',dotReply:'ANTWORT DEINES DOTS',listen:'Vorlesen',chatEmpty:'Frag mich einfach.',askPlaceholder:'Was machen wir heute?',openChat:'Vollständigen Chat öffnen ↗',send:'Senden ↗',brainIntro:'In meinem kleinen Gehirn',brainDesc:'Bestimme, wie ich mit dir arbeite.',presets:'Persönlichkeitsvorlagen',custom:'Eigene Anweisungen',instructions:'Deine Arbeitsanweisung',brainPlaceholder:'Sag mir, wie ich denken und arbeiten soll…',brainNote:'Dies sind deine bearbeitbaren Anweisungen, nicht der interne Systemprompt von OpenAI.',saveDraft:'Entwurf speichern',applyDot:'An Dot geben ↗',codingIntro:'Dein kleiner Coding-Partner',codingDesc:'Wähle ein Projekt und gib deinem Dot eine Aufgabe.',projectFolder:'Projektordner',chooseFolder:'Ordner auswählen…',codePlaceholder:'Beschreibe die Änderung oder den Fehler.',undoPatch:'Zurück',localCheck:'Lokal prüfen',startWork:'An Dot senden',quota:'Coding-Aufträge können dein ChatGPT-Work- oder Codex-Kontingent nutzen.',progress:'DOT-FORTSCHRITT',noUpdates:'Fortschritt erscheint hier, wenn dein Dot antwortet.',appearance:'Aussehen',name:'Name',language:'Sprache',colour:'Farbe',lilac:'Lavendel',ocean:'Ozean',mint:'Mint',rose:'Rosé',amber:'Bernstein',slate:'Schiefer',size:'Größe',animations:'Animationen',greeting:'Begrüßung beim Überfahren',avatarTop:'Immer über anderen Fenstern',interaction:'Chat & Stimme',showWrite:'Chat-Knopf anzeigen',showVoice:'Mikrofonknopf anzeigen',showBrain:'Gehirn-Knopf anzeigen',showCoding:'Coding-Knopf anzeigen',readAloudButton:'Vorlesen-Knopf',changeVoice:'OpenAI-Stimme ändern ↗',chatSize:'Größe des vollständigen Chats',small:'Klein',medium:'Mittel',large:'Groß',chatTop:'Vollständiger Chat im Vordergrund',alwaysExternal:'Vollständigen Chat im Browser öffnen',replies:'Antworten & Benachrichtigungen',replyBubbles:'Antwort-Sprechblasen anzeigen',autoPopup:'Blase bei unaufgeforderten Antworten öffnen',showWhileOpen:'Bei geöffnetem Chat anzeigen',showText:'Antworttext anzeigen',badge:'Ungelesene Antworten',sound:'Ton bei neuer Antwort',timeout:'Ausblenden (Sek., 0 = nie)',pollSeconds:'Prüfintervall (Sek.)',enableVision:'Seh-Knopf anzeigen',captureMax:'Maximale Bildkante',attachScreenshot:'Bild an Chat anhängen versuchen',privacy:'Nur ein ausgewähltes Einzelbild. Dotty schaut niemals dauerhaft zu.',windows:'Windows',ecoMode:'Energiesparmodus',ecoNote:'Nach acht Minuten Inaktivität pausieren Hintergrundmeldungen bis zu deiner Rückkehr.',sleeping:'Mache ein Nickerchen…',startup:'Mit Windows starten',save:'Änderungen speichern',chatTitle:'Chat',chatSub:'Dein persönlicher ChatGPT-Dot',brainTitle:'Mein Gehirn',brainSub:'Anweisungen & Vorlagen',settingsTitle:'Einstellungen',settingsSub:'Mach Dotty zu deinem eigenen Begleiter',codingTitle:'Coding-Studio',codingSub:'Projekt, Aufgabe und Fortschritt',connected:'Mit deinem Dot verbunden',connecting:'Verbinde mit deinem Dot…',notConnected:'Öffne den offiziellen Chat, um deinen Dot zu verbinden.',busy:'Dein Dot arbeitet…',hello:'Hallo!',newReply:'Neue Antwort',seeing:'Bildansicht aktiv',loading:'Lade…',saved:'Gespeichert.',failed:'Aktion konnte nicht abgeschlossen werden.',voiceDot:'Wähle zuerst im offiziellen Chat deinen Dot aus.',sent:'An deinen Dot gesendet.',chooseProject:'Wähle zunächst einen Projektordner.',draftSaved:'Entwurf gespeichert.',working:'In Arbeit…',pending:'Sende…',hintLabel:'DOTTY-HINWEIS',demoLabel:'VORSCHAU',codingIdle:'Bereit'
}};
let s=null,lang='en',panel='none',focusReply=false,attachments=[],attachmentSignature='',presets={},brainLoaded=false,logSignature='',pending=false,folderPath=null,lastReplySequence=null,soundContext=null;
Object.assign(words.en,{historyTitle:'Conversation history',historySub:'',backChat:'Back to mini chat',historyEmpty:'No messages to display.',historyYou:'You',historyDot:'Dot',adaptiveBubbles:'Fit bubbles to message',adaptiveBubblesNote:'Automatically size new reply bubbles to their text.',dictate:'Dictate locally',hal:'H.A.L. 9000',avatarGallery:'Choose a character',autoReadAloud:'Read every reply aloud',speechTest:'Voice sample',stopTest:'Stop sample',rememberMic:'Remember microphone after approval',speechEngine:'Speech',localVoice:'Windows voice',autoReadNote:'Windows reads locally. OpenAI requires the official Read Aloud action.',resizeAvatar:'Scale Dotty · drag corner or use arrow keys',clippySound:'Clippy reply sound',replyVolume:'Reply sound volume',clippy:'Clippy',avatarPreview:'Preview your new character on Dotty below.',resizePanel:'Resize panel · drag corner or use arrow keys',latestReply:'Read last reply ↗',sleepNow:'Take a nap now',peekTitle:'A little message',peekSub:'From your Dot',replyAction:'Reply ↗',dismissReply:'Dismiss',replyTitle:'Reply',replySub:'From your personal Dot',replyPlaceholder:'Write back…',chatWelcome:'A little space for your next big idea.',attach:'Attach files',remove:'Remove attachment',avatarStyle:'Character',bunny:'Bunny',blob:'Blob',robot:'Robot',cat:'Cat',ghost:'Ghost',uiStyle:'Visual style',pixel:'Pixel manga',soft:'Soft plush',ink:'Manga ink',mono:'Retro pocket'});Object.assign(words.de,{historyTitle:'Chatverlauf',historySub:'',backChat:'Zurück zum Mini-Chat',historyEmpty:'Keine Nachrichten vorhanden.',historyYou:'Du',historyDot:'Dot',adaptiveBubbles:'Blasen an Text anpassen',adaptiveBubblesNote:'Neue Antwortblasen automatisch an die Textlänge anpassen.',dictate:'Lokal diktieren',hal:'H.A.L. 9000',avatarGallery:'Figur auswählen',autoReadAloud:'Jede Antwort vorlesen',speechTest:'Stimmprobe',stopTest:'Stopp',rememberMic:'Mikrofon nach Freigabe merken',speechEngine:'Sprachausgabe',localVoice:'Windows-Stimme',autoReadNote:'Windows liest lokal vor. OpenAI erfordert die offizielle Vorlesefunktion.',resizeAvatar:'Dotty skalieren · Ecke ziehen oder Pfeiltasten nutzen',clippySound:'Clippys Antwortton',replyVolume:'Lautstärke des Antworttons',clippy:'Clippy',avatarPreview:'Deine neue Figur erscheint als Vorschau unten.',resizePanel:'Fenstergröße · Ecke ziehen oder Pfeiltasten nutzen',latestReply:'Letzte Antwort lesen ↗',sleepNow:'Jetzt schlafen legen',peekTitle:'Eine kleine Nachricht',peekSub:'Von deinem Dot',replyAction:'Antworten ↗',dismissReply:'Schließen',replyTitle:'Antwort',replySub:'Von deinem persönlichen Dot',replyPlaceholder:'Antworte hier…',chatWelcome:'Ein kleiner Ort für deine nächste große Idee.',attach:'Dateien anhängen',remove:'Anhang entfernen',avatarStyle:'Figur',bunny:'Häschen',blob:'Blob',robot:'Roboter',cat:'Katze',ghost:'Geist',uiStyle:'Grafikstil',pixel:'Pixel-Manga',soft:'Kuschelig',ink:'Manga-Tinte',mono:'Retro-Handheld'});
const t=k=>words[lang]?.[k]||words.en[k]||k;
function translate(){document.documentElement.lang=lang;document.querySelectorAll('[data-i18n]').forEach(n=>{n.textContent=t(n.dataset.i18n);});document.querySelectorAll('[data-title]').forEach(n=>{n.title=t(n.dataset.title);n.setAttribute('aria-label',n.title);});document.querySelectorAll('[data-placeholder]').forEach(n=>{n.placeholder=t(n.dataset.placeholder);});}
function header(){const spec={chat:['chatTitle','chatSub','✦'],reply:['replyTitle','replySub','✦'],peek:['peekTitle','peekSub','✦'],history:['historyTitle','historySub','↶'],brain:['brainTitle','brainSub','◈'],settings:['settingsTitle','settingsSub','⚙'],coding:['codingTitle','codingSub','⌘']}[panel];if(!spec)return;$('panel-title').textContent=t(spec[0]);$('panel-subtitle').textContent=t(spec[1]);$('panel-subtitle').hidden=true;$('head-icon').textContent=spec[2];}
function currentLanguage(){return s?.preferences?.language==='de'?'de':'en';}
function messageFor(result,okDefault){if(result&&typeof result.message==='string'&&result.message)return result.message;return result?.ok===false?t('failed'):t(okDefault);}
function status(node,text){node.textContent=text||'';}
let historyReturn='chat';function openHistory(){historyReturn=panel==='reply'?'reply':'chat';switchPanel('history');}function openFromMascot(){const target=window.DottyNavigation.targetForClick(panel,!!(s?.newReplyPending||s?.unread),!!s?.reply);switchPanel(target);}function switchPanel(name){if(!['none','chat','reply','peek','history','brain','settings','coding'].includes(name))return;api.panel(name);}
function loadBrain(){brainLoaded=true;const target=lang;api.brainState().then(b=>{if(panel!=='brain'||lang!==target)return;presets=b?.presets||{};$('brain-preset').replaceChildren();const custom=document.createElement('option');custom.value='';custom.textContent=t('custom');$('brain-preset').append(custom);for(const[id,p]of Object.entries(presets)){const option=document.createElement('option');option.value=id;option.textContent=p.name;$('brain-preset').append(option);}$('brain-text').value=b?.text||'';status($('brain-feedback'),'');}).catch(()=>status($('brain-feedback'),t('failed')));}
Object.assign(words.en,{selectionHelp:'Explain selected reply text',shortcutTitle:'Keyboard shortcuts',shortcutChat:'Open chat',shortcutVoice:'Start/end call',shortcutNote:'Use two or more modifiers plus a key; on Windows, Ctrl+Alt+Shift alone opens chat on release. Clear to disable.',shortcutConflict:'Unavailable shortcut: ',shortcutOK:'Shortcuts ready.'});Object.assign(words.de,{selectionHelp:'Markierten Antworttext erklären',shortcutTitle:'Tastenkürzel',shortcutChat:'Chat öffnen',shortcutVoice:'Anruf starten/beenden',shortcutNote:'Mindestens zwei Modifikatortasten plus Taste. Unter Windows öffnet Strg+Alt+Shift allein den Chat beim Loslassen. Leer = aus.',shortcutConflict:'Kürzel nicht verfügbar: ',shortcutOK:'Tastenkürzel aktiv.'});

Object.assign(words.en,{nativeSettingsNotice:'Grey controls are unavailable; saved values retained. * Limited function.',nativeUnavailableLegend:'grey = unavailable',nativeSettingUnavailable:'Not available yet',nativeChatTopPartial:'Compact chat only',nativeVoiceButtonPartial:'Button display only; calling not available yet',nativeCodingButtonPartial:'Button display only; local coding not available yet',nativeShortcutUnavailable:'Native keyboard shortcuts are not available yet.',nativeVoiceUnavailable:'Native speech is not available yet.'});
Object.assign(words.de,{nativeSettingsNotice:'Graue Felder nicht verf\u00fcgbar; Werte bleiben erhalten. * Eingeschr\u00e4nkte Funktion.',nativeUnavailableLegend:'grau = nicht verf\u00fcgbar',nativeSettingUnavailable:'Noch nicht verf\u00fcgbar',nativeChatTopPartial:'Nur Mini-Chat',nativeVoiceButtonPartial:'Nur Knopf-Anzeige; Anrufe noch nicht verf\u00fcgbar',nativeCodingButtonPartial:'Nur Knopf-Anzeige; lokales Coding noch nicht verf\u00fcgbar',nativeShortcutUnavailable:'Native Tastenk\u00fcrzel sind noch nicht verf\u00fcgbar.',nativeVoiceUnavailable:'Native Sprachausgabe ist noch nicht verf\u00fcgbar.'});
function nativeSettings(){
 const c=s?.nativeSettingsCapabilities;
 if(!c||c.version!==1||!Array.isArray(c.writable)||!Array.isArray(c.partial)||!Array.isArray(c.unavailableActions))return null;
 return c;
}
function nativeSettingUnavailable(name){const c=nativeSettings();return !!c&&!c.writable.includes(name);}
// Only capability shape controls enabled/disabled UI. A repeated state or
// reordered equivalent list must not repopulate the owner's current draft.
function nativeSettingsProjection(){
 const c=nativeSettings();if(!c)return null;
 const lists=[c.writable,c.partial,c.unavailableActions];if(!lists.every(list=>list.every(value=>typeof value==='string')))return null;
 return JSON.stringify([c.version,...lists.map(list=>[...new Set(list)].sort())]);
}
function refreshNativeSettingsProjection(previous){
 const next=nativeSettingsProjection();if(next===previous)return;
 if(next!==null){applyNativeSettings();return;}
 // A previously native owner lost validated capability state: keep fields
 // closed until the next exact projection. Initial legacy/no-cap unchanged.
 if(previous!==null)applyNativeSettings({writable:[],partial:[],unavailableActions:['speech-test','change-voice','sleep-now']});
}
function applyNativeSettings(c=nativeSettings()){
 if(!c)return;
 const legend=$('settings-form').querySelector('fieldset:first-child legend');
 if(legend){legend.textContent=t('appearance')+' · '+t('nativeUnavailableLegend');legend.title=t('nativeSettingsNotice');}
 const feedback=$('settings-feedback');if(feedback&&!feedback.textContent)status(feedback,t('nativeSettingsNotice'));
 const partialText={chatTop:'nativeChatTopPartial',showVoice:'nativeVoiceButtonPartial',showCoding:'nativeCodingButtonPartial',shortcutChat:'nativeShortcutNote'};
 for(const el of $('settings-form').elements){
  if(!el.name)continue;
  const unavailable=!c.writable.includes(el.name),partial=c.partial.includes(el.name),label=el.closest('label');
  if(unavailable){el.disabled=true;el.dataset.nativeSettingsUnavailable='true';}
  else if(el.dataset.nativeSettingsUnavailable==='true'){delete el.dataset.nativeSettingsUnavailable;el.disabled=false;}
  if(!label)continue;
  if(unavailable||partial){
   const text=t(unavailable?'nativeSettingUnavailable':partialText[el.name]||'nativeSettingUnavailable');
   el.title=text;label.title=text;
   if(unavailable)label.dataset.nativeSettingsUnavailable='true';else delete label.dataset.nativeSettingsUnavailable;
   if(partial)label.dataset.nativeSettingsPartial='true';else delete label.dataset.nativeSettingsPartial;
  }else{
   if(label.dataset.nativeSettingsUnavailable||label.dataset.nativeSettingsPartial){el.removeAttribute('title');label.removeAttribute('title');}
   delete label.dataset.nativeSettingsUnavailable;delete label.dataset.nativeSettingsPartial;
  }

 }
 for(const id of ['speech-test','change-voice','sleep-now']){const el=$(id);if(!el)continue;const denied=c.unavailableActions.includes(id);
  if(denied){el.disabled=true;el.dataset.nativeSettingsUnavailable='true';el.title=t('nativeSettingUnavailable');}
  else if(el.dataset.nativeSettingsUnavailable==='true'){delete el.dataset.nativeSettingsUnavailable;el.disabled=false;el.removeAttribute('title');}}
}

Object.assign(words.en,{nativeShortcutNote:'Only Ctrl+Alt+Shift on release. Blank disables; save to apply.',nativeShortcutRegistered:'Saved chat shortcut active.',nativeShortcutDisabled:'Chat shortcut disabled.',nativeShortcutConflict:'Chat shortcut unavailable.',nativeShortcutUnknown:'Chat shortcut registration not confirmed.'});
Object.assign(words.de,{nativeShortcutNote:'Nur Strg+Alt+Shift beim Loslassen. Leer = aus; speichern.',nativeShortcutRegistered:'Gespeichertes Chat-K\u00fcrzel aktiv.',nativeShortcutDisabled:'Chat-K\u00fcrzel deaktiviert.',nativeShortcutConflict:'Chat-K\u00fcrzel nicht verf\u00fcgbar.',nativeShortcutUnknown:'Chat-K\u00fcrzel noch nicht best\u00e4tigt.'});
// Preserve the original responsive shortcut hint line box. The legacy
// text is layout-only and aria-hidden; only the actual native hint is visible.
function showNativeShortcutHint(note){
 if(!note)return;
 let reserve=note.querySelector('[data-native-shortcut-reserve]'),visible=note.querySelector('[data-native-shortcut-visible]');
 if(!reserve||!visible){
  reserve=document.createElement('span');reserve.dataset.nativeShortcutReserve='true';reserve.setAttribute('aria-hidden','true');reserve.style.visibility='hidden';
  visible=document.createElement('span');visible.dataset.nativeShortcutVisible='true';visible.style.position='absolute';visible.style.inset='0';visible.style.display='block';
  note.style.position='relative';note.replaceChildren(reserve,visible);
 }
 const previous=t('shortcutNote'),current=t('nativeShortcutNote');
 if(reserve.textContent!==previous)reserve.textContent=previous;
 if(visible.textContent!==current)visible.textContent=current;
}
function showShortcutStatus(){
 const c=nativeSettings(),field=$('settings-form').elements.shortcutChat,note=document.querySelector('[data-i18n="shortcutNote"]'),target=$('shortcut-status');
 if(c&&!nativeSettingUnavailable('shortcutChat')){
  field.placeholder='Control+Alt+Shift';field.dataset.nativeChordHint='true';showNativeShortcutHint(note);
  const saved=s?.preferences?.shortcutChat,registered=s?.shortcutStatus?.shortcutChat;
  const blank=typeof saved==='string'&&!saved.trim(),valid=typeof saved==='string'&&saved.trim()==='Control+Alt+Shift';
  const key=blank?(registered==='registered'||registered==='conflict'?'nativeShortcutUnknown':'nativeShortcutDisabled'):registered==='disabled'?'nativeShortcutDisabled':valid&&registered==='registered'?'nativeShortcutRegistered':valid&&registered==='conflict'?'nativeShortcutConflict':'nativeShortcutUnknown';
  const value=t(key);if(target.textContent!==value)target.textContent=value;return;
 }
 if(field.dataset.nativeChordHint==='true'){delete field.dataset.nativeChordHint;field.placeholder='Control+Alt+Shift+D';if(note){note.style.removeProperty('position');note.textContent=t('shortcutNote');}}
 if(nativeSettingUnavailable("shortcutChat")&&nativeSettingUnavailable("shortcutVoice")){target.textContent=t("nativeShortcutUnavailable");return;}
 const list=Object.entries(s?.shortcutStatus||{}).filter(([,v])=>v==='conflict').map(([k])=>t(k));target.textContent=list.length?t('shortcutConflict')+list.join(', '):t('shortcutOK');
}
function updateAvatarGallery(){const choice=$('settings-form').elements.avatarStyle.value;document.querySelectorAll('[data-avatar-choice]').forEach(card=>{card.setAttribute('aria-pressed',String(card.dataset.avatarChoice===choice));});}
const voiceFields=$('settings-form').elements;
function sampleState(){
 $('voice-used').textContent=nativeSettingUnavailable('speechEngine')?t('nativeVoiceUnavailable'):s?.lastVoice||'';
 voiceFields.localVoice.disabled=nativeSettingUnavailable('localVoice')||['nano','official'].includes(voiceFields.speechEngine.value);
 $('speech-test').disabled=!!nativeSettings()?.unavailableActions.includes('speech-test')||voiceFields.speechEngine.value==='official'||!!s?.calling;
 $('speech-test').textContent=t(s?.localSpeaking?'stopTest':'speechTest');
}
voiceFields.speechEngine.addEventListener('change',sampleState);
$('speech-test').onclick=()=>api.sampleSpeech(voiceFields.speechEngine.value,voiceFields.localVoice.value,voiceFields.language.value);
let voicesLoaded=false;
function loadVoices(){
 if(voicesLoaded||nativeSettingUnavailable("localVoice"))return;
 voicesLoaded=true;
 const field=$('settings-form').elements.localVoice;
 api.voices().then(voices=>{
   if(!voices.length){voicesLoaded=false;return;}
   for(const v of voices)field.add(new Option(v.name+' ('+v.lang+')',v.name));
   const saved=s?.preferences?.localVoice;
   if(!field.value&&saved&&voices.some(v=>v.name===saved))field.value=saved;
 }).catch(()=>{voicesLoaded=false;});
}
function populateSettings(){if(panel==='settings')loadVoices();let pref=s?.preferences||{};for(const e of $('settings-form').elements){if(!e.name)continue;const value=e.name==='startup'?s?.startup:pref[e.name];if(e.type==='checkbox')e.checked=value===true||(['showCoding','clippySound','adaptiveBubbles','hideToolsOnIdle'].includes(e.name)&&value!==false);else if(value!==undefined&&value!==null)e.value=value;}$('settings-form').elements.startup.disabled=!s?.canStartup;$('size-value').textContent=$('settings-form').elements.size.value+' %';$('volume-value').textContent=$('settings-form').elements.replyVolume.value+' %';status($('settings-feedback'),'');showShortcutStatus();updateAvatarGallery();applyNativeSettings();}
let activeSound=null,suspendSound=null;
async function playReplySound(volume,style='pop'){if(!volume)return;try{const AC=window.AudioContext||window.webkitAudioContext;if(!AC||!window.DottySoundPresets)return;if(!soundContext)soundContext=new AC();clearTimeout(suspendSound);if(soundContext.state!=='running')await soundContext.resume();if(soundContext.state!=='running')return;if(activeSound){try{activeSound.stop();}catch{}activeSound=null;}const samples=window.DottySoundPresets.samples(style,soundContext.sampleRate),buffer=soundContext.createBuffer(1,samples.length,soundContext.sampleRate);const data=buffer.getChannelData(0),scale=Math.max(0,Math.min(100,Number(volume)||0))/100;for(let i=0;i<samples.length;i++)data[i]=samples[i]*scale;const source=soundContext.createBufferSource();source.buffer=buffer;source.connect(soundContext.destination);activeSound=source;source.onended=()=>{source.disconnect();if(activeSound===source){activeSound=null;suspendSound=setTimeout(()=>{if(!activeSound&&soundContext?.state==='running')soundContext.suspend().catch(()=>{});},400);}};source.start();}catch{}}
function replyAudio(data){const seq=Number(data.replySequence);if(!Number.isFinite(seq))return;const isNew=lastReplySequence!==null&&seq>lastReplySequence;lastReplySequence=seq;if(!isNew||data.replyDemo||data.replyHint||data.sleeping)return;const p=data.preferences||{},clippy=p.avatarStyle==='clippy';if(clippy?p.clippySound!==false:p.sound===true)playReplySound(Number.isFinite(p.replyVolume)?p.replyVolume:30,p.soundStyle||'pop');}
Object.assign(words.en,{askPlaceholder:'Message…',timeout:"Reply bubble (seconds)",peekTimeout:"Small preview (seconds)",chatTimeout:"Empty mini chat (seconds)",timeoutNote:"Drafts and active interactions stay open. 0 disables auto-hide."});Object.assign(words.de,{askPlaceholder:'Nachricht…',timeout:"Antwortblase (Sekunden)",peekTimeout:"Kleine Vorschau (Sekunden)",chatTimeout:"Leerer Mini-Chat (Sekunden)",timeoutNote:"Entwürfe und aktive Eingaben bleiben offen. 0 = nie ausblenden."});
Object.assign(words.en,{connected:'Connected',connecting:'Connecting…',notConnected:'Not connected',busy:'I’m working…',seeing:'I can see the selected image',sleeping:'Sleeping…',codingTitle:'Coding',progress:'UPDATES',noUpdates:'No updates yet.',brainTitle:'My brain',instructions:'Instructions for me',brainPlaceholder:'How should I work?',applyDot:'Send to me ↗',save:'Save',settingsSub:'',codingSub:'',brainSub:'',chatSub:''});Object.assign(words.de,{connected:'Verbunden',connecting:'Verbinde…',notConnected:'Nicht verbunden',busy:'Ich arbeite…',seeing:'Ich sehe das ausgewählte Bild',sleeping:'Ich schlafe…',codingTitle:'Coding',progress:'FORTSCHRITT',noUpdates:'Noch keine Updates.',brainTitle:'Mein Gehirn',instructions:'Anweisungen für mich',brainPlaceholder:'Wie soll ich arbeiten?',applyDot:'An mich senden ↗',save:'Speichern',settingsSub:'',codingSub:'',brainSub:'',chatSub:''});
Object.assign(words.en,{bubbleTone:"Bubble colour",bubbleSystem:"Windows theme",bubbleDark:"Dark",bubbleLight:"Muted light"});Object.assign(words.de,{bubbleTone:"Blasenfarbe",bubbleSystem:"Windows-Design",bubbleDark:"Dunkel",bubbleLight:"Gedämpft hell"});
Object.assign(words.en,{soundStyle:'Notification sound',soundPop:'Soft pop',soundBubble:'Bubble',soundTap:'Soft tap',previewSound:'Preview sound'});Object.assign(words.de,{soundStyle:'Benachrichtigungston',soundPop:'Sanftes Plopp',soundBubble:'Bläschen',soundTap:'Leises Tippen',previewSound:'Ton testen'});
Object.assign(words.en,{calling:"I’m on the phone",hangUp:"Hang up"});Object.assign(words.de,{calling:"Ich telefoniere",hangUp:"Auflegen"});
let fitTimer=null;
function queueBubbleFit(){if(!api.fitBubble||!['reply','peek'].includes(panel)||s?.preferences?.adaptiveBubbles===false)return;clearTimeout(fitTimer);fitTimer=setTimeout(()=>{if(!['reply','peek'].includes(panel)||document.body.dataset.fading==='true')return;const el=$(panel==='reply'?'reply':'peek-text');if(!el||el.clientHeight<12)return;let h=el.scrollHeight;try{const range=document.createRange();range.selectNodeContents(el);const b=range.getBoundingClientRect(),cs=getComputedStyle(el);h=Math.ceil(b.height+parseFloat(cs.paddingTop||0)+parseFloat(cs.paddingBottom||0));if(el.scrollHeight>el.clientHeight+1)h=Math.max(h,el.scrollHeight);}catch{}api.fitBubble({panel,replySequence:Number(s?.replySequence)||0,viewport:el.clientHeight,content:h});},90);}
let historySignature=null;
function updateHistory(data,oldPanel,oldLang){
 const list=$('history-messages');
 if(panel!=='history'){if(oldPanel==='history'){list.replaceChildren();historySignature=null;$('history-status').textContent='';}return;}
 const items=Array.isArray(data.history)?data.history.filter(m=>m&&(m.role==='user'||m.role==='assistant')&&typeof m.text==='string'):[];
 const signature=JSON.stringify(items);
 if(signature!==historySignature||oldPanel!=='history'||oldLang!==lang){
  const atBottom=oldPanel!=='history'||list.scrollTop+list.clientHeight>=list.scrollHeight-20;
  const scroll=list.scrollTop;list.replaceChildren();
  for(const item of items){const message=document.createElement('article');message.className='history-message '+(item.role==='user'?'from-user':'from-dot');const label=document.createElement('span');label.className='history-author';label.textContent=t(item.role==='user'?'historyYou':'historyDot');const body=document.createElement('p');body.textContent=item.text;message.append(label,body);list.append(message);}
  historySignature=signature;if(atBottom)list.scrollTop=list.scrollHeight;else list.scrollTop=scroll;
 }
 const statusText=typeof data.historyStatus==='string'?data.historyStatus:'';
 $('history-status').textContent=statusText;$('history-empty').hidden=items.length>0||!!statusText;
}
Object.assign(words.en,{codingWorkMode:'Request Work / Codex (optional)',quota:'Default: normal chat patch proposal. Review changes locally with Diff. Work/Codex uses its usual allowance.'});Object.assign(words.de,{codingWorkMode:'Work / Codex anfragen (optional)',quota:'Standard: Patch-Vorschlag im normalen Chat. Lokal mit Diff prüfen. Work/Codex nutzt das geltende Kontingent.'});
Object.assign(words.en,{hideToolsOnIdle:"Show controls on hover only"});Object.assign(words.de,{hideToolsOnIdle:"Bedienelemente nur beim Überfahren anzeigen"});
for(const kind of ['peek','reply']){
 $(kind+'-auto').onclick=()=>api.toggleAuto();
 $(kind+'-stop').onclick=()=>api.stopSpeech();
}
function renderLanguages(kind,card){
 const bar=$(kind+'-languages');
 const key=JSON.stringify(card);
 if(bar.dataset.key===key)return;
 bar.dataset.key=key;
 bar.replaceChildren();bar.hidden=!card;
 if(!card)return;
 for(const label of card.labels){
   const button=document.createElement('button');
   button.type='button';button.textContent=label;button.disabled=!!card.selected;
   button.setAttribute('aria-pressed',String(card.selected===label));
   button.onclick=async()=>{
     if(card.kind==='setup'){api.openFullChat();return;}
     for(const b of bar.children)b.disabled=true;
     const ok=await api.language(card.id,label).catch(()=>false);
     if(!ok&&bar.dataset.key===key){const fallback=document.createElement('button');fallback.type='button';fallback.textContent=t('openChat');fallback.onclick=()=>api.openFullChat();bar.replaceChildren(fallback);}
   };
   bar.append(button);
 }
}
let replyMediaSequence=null,replyMediaEpoch=0,replyMediaUrl=null,replyMediaFallback=false,replyMediaLoading=false,replyMediaAutoTried=false;
function renderReplyMedia(data){
 const rev=Number(data.replyRevision),seq=Number(data.replySequence)||0;
 const key=data.replyImageAvailable?(Number.isSafeInteger(rev)&&rev>0?seq+':'+rev:seq):null;
 if(replyMediaSequence!==key){
   if(replyMediaUrl&&pngView.open&&pngImage.getAttribute('src')===replyMediaUrl)pngView.close();
   replyMediaEpoch++;replyMediaSequence=key;replyMediaUrl=null;replyMediaFallback=false;replyMediaLoading=false;replyMediaAutoTried=false;
 }
 const epoch=replyMediaEpoch;
 for(const mode of ['peek','reply']){
   const host=$(mode+'-media'),button=host.querySelector('button'),img=button.querySelector('img'),label=button.querySelector('span');
   host.hidden=key===null;button.disabled=replyMediaLoading;
   img.hidden=!replyMediaUrl;label.hidden=!!replyMediaUrl;
   if(replyMediaUrl&&img.getAttribute('src')!==replyMediaUrl){img.src=replyMediaUrl;img.alt=lang==='de'?'Antwortbild':'Reply image';}
   if(!replyMediaUrl)img.removeAttribute('src');
   label.textContent=replyMediaFallback?t('openChat'):(lang==='de'?'Bild anzeigen':'Show image');
   button.onclick=async()=>{
      if(replyMediaUrl){pngImage.src=replyMediaUrl;pngImage.alt=img.alt;pngView.showModal();return;}
      if(replyMediaFallback){api.openFullChat();return;}
      if(replyMediaLoading)return;
      replyMediaLoading=true;renderReplyMedia(s);
      const url=await api.replyImage(true).catch(()=>null);
      if(replyMediaSequence!==key||replyMediaEpoch!==epoch)return;
      replyMediaLoading=false;replyMediaUrl=url;replyMediaFallback=!url;renderReplyMedia(s);queueBubbleFit();
   };
 }
 if(key!==null&&!replyMediaUrl&&!replyMediaFallback&&!replyMediaLoading&&!replyMediaAutoTried){
   replyMediaAutoTried=true;replyMediaLoading=true;
   api.replyImage(false).then(url=>{if(replyMediaSequence!==key||replyMediaEpoch!==epoch)return;replyMediaLoading=false;if(url){replyMediaUrl=url;queueBubbleFit();}renderReplyMedia(s);}).catch(()=>{if(replyMediaSequence!==key||replyMediaEpoch!==epoch)return;replyMediaLoading=false;replyMediaAutoTried=false;});
 }
}
let previousCardKey='';
let unreadLabelSequence=null,unreadLabelTimer=null;
function updateUnreadLabel(data){
 const seq=Number(data.replySequence)||0,unread=!!(data.newReplyPending||data.unread);
 if(!unread){clearTimeout(unreadLabelTimer);unreadLabelTimer=null;document.body.dataset.unreadLabel='off';unreadLabelSequence=seq;return;}
 if(seq!==unreadLabelSequence){unreadLabelSequence=seq;clearTimeout(unreadLabelTimer);unreadLabelTimer=null;document.body.dataset.unreadLabel='on';}
 if(document.body.dataset.unreadLabel==='on'&&!unreadLabelTimer&&panel==='none'&&!data.calling&&!data.seeing&&!data.busy){
   unreadLabelTimer=setTimeout(()=>{document.body.dataset.unreadLabel='off';$('greeting').dataset.clickable='false';$('greeting').tabIndex=-1;unreadLabelTimer=null;},4500);
 }
}
let lastChatFocus=0,lastHop=0,activeHop=null;
function animateHop(hop,p){
 if(p.animations===false||matchMedia('(prefers-reduced-motion: reduce)').matches||(panel==='none'&&hop?.kind!=='joy')){activeHop?.cancel();activeHop=null;document.querySelector('.mascot-wrap').style.zIndex='';if(hop)lastHop=hop.epoch;return;}
 if(!hop||hop.epoch===lastHop)return;lastHop=hop.epoch;
 activeHop?.cancel();activeHop=null;document.querySelector('.mascot-wrap').style.zIndex='';
 const scale=Math.max(.5,Math.min(1.5,(Number(p.size)||75)/100)),x=hop.x/scale,y=hop.y/scale;
 const mascot=document.querySelector('.mascot-wrap');
 mascot.style.zIndex='12'; // Keep Dotty visible while hopping across the bubble.
 const distance=Math.hypot(x,y),duration=Math.min(420,Math.round(220+distance*.28));
 const animation=mascot.animate([{transform:`translate(${x}px,${y}px)`},{transform:`translate(${x*.8}px,${y*.8-9}px)`,offset:.22},{transform:`translate(${x*.35}px,${y*.35-22}px)`,offset:.55},{transform:`translate(${x*.07}px,${y*.07-5}px)`,offset:.85},{transform:'translate(0,0)'}],{duration,easing:'linear'});
 activeHop=animation;
 const finish=()=>{if(activeHop===animation){mascot.style.zIndex='';activeHop=null;}};animation.onfinish=finish;animation.oncancel=finish;
}
function updateUI(data){
 if(!data)return;
 replyAudio(data);
 const oldPanel=panel,oldLang=lang;
 const oldNativeProjection=oldPanel==='settings'?nativeSettingsProjection():null;
 if(pngView.open&&(oldPanel!==data.panel||s?.replySequence!==data.replySequence))pngView.close();
 s=data;$('app-version').textContent=typeof data.appVersion==='string'&&data.appVersion?'v'+data.appVersion.replace(/^v/i,''):'';lang=currentLanguage();panel=['none','chat','reply','peek','history','brain','settings','coding'].includes(data.panel)?data.panel:'none';
 const p=s.preferences||{};document.body.dataset.bubbleTone=p.bubbleTone==='light'||p.bubbleTone==='dark'?p.bubbleTone:(data.systemDark===false?'light':'dark');document.body.style.setProperty('--mascot-scale',String(Math.max(.5,Math.min(1.5,(Number(p.size)||75)/100))));
 if(oldLang!==lang||!document.body.dataset.translated){translate();document.body.dataset.translated='true';}
 document.body.dataset.hoverTools=p.hideToolsOnIdle===false?'off':'on';document.body.dataset.calling=String(!!data.calling);document.body.dataset.fading=String(!!data.fading);document.body.dataset.panel=panel;document.body.dataset.pose=String(data.pose||0);document.body.dataset.theme=p.theme||'lilac';document.body.dataset.avatar=p.avatarStyle||'bunny';document.body.dataset.skin=p.uiStyle||'pixel';document.body.dataset.ui=p.uiStyle==='soft'?'soft':'pixel';document.body.dataset.animation=p.animations===false?'off':'on';document.body.dataset.greeting=p.greeting===false?'off':'on';document.body.dataset.busy=String(!!data.busy||data.activityMode==='working');document.body.dataset.activity=data.activityMode||'idle';document.body.dataset.unread=String(!!data.unread||!!data.newReplyPending);document.body.dataset.seeing=String(!!data.seeing);document.body.dataset.sleeping=String(!!data.sleeping);
 if(panel==='settings'&&oldPanel==='settings'&&oldLang===lang){const draft=$('settings-form').elements;document.body.dataset.avatar=draft.avatarStyle.value||p.avatarStyle||'bunny';document.body.dataset.skin=draft.uiStyle.value||p.uiStyle||'pixel';document.body.dataset.ui=document.body.dataset.skin==='soft'?'soft':'pixel';}
 $('mascot-name').textContent=p.name||'Dotty';$('badge').hidden=!data.unread||p.badge===false;$('badge').textContent=data.unread>98?'99+':String(data.unread||0);$('vision-status').hidden=!data.seeing;
 updateUnreadLabel(data);const labelClickable=!!(data.newReplyPending||data.unread)&&!data.calling&&document.body.dataset.unreadLabel==='on';$('greeting').dataset.clickable=String(labelClickable);$('greeting').tabIndex=labelClickable?0:-1;$('greeting').textContent=data.calling?t('calling'):data.seeing?t('seeing'):(data.busy||data.activityMode==='working')?t('busy'):(data.newReplyPending||data.unread)?t('newReply'):data.sleeping?t('sleeping'):t('hello');
 $('write-btn').hidden=p.showWrite===false;$('voice-btn').hidden=p.showVoice===false;$('voice-btn').classList.toggle('active',!!data.calling);$('voice-btn').setAttribute('aria-pressed',String(!!data.calling));$('voice-btn').title=data.calling?t('hangUp'):t('voice');$('voice-btn').setAttribute('aria-label',$('voice-btn').title);$('vision-btn').hidden=p.enableVision===false;$('brain-btn').hidden=p.showBrain===false;$('code-btn').hidden=p.showCoding===false;
 for(const n of ['chat','reply','peek','history','brain','settings','coding']){$(['reply','peek','history'].includes(n)?n+'-panel':n).hidden=panel!==n;}for(const n of ['chat','brain','settings','coding']){$(n==='chat'?'write-btn':n==='coding'?'code-btn':n+'-btn').classList.toggle('active',panel===n||(n==='chat'&&['reply','peek','history'].includes(panel)));}
 header();updateHistory(data,oldPanel,oldLang);
 if(panel!==oldPanel||lang!==oldLang){
  if(panel==='settings'){populateSettings();sampleState();applyNativeSettings();}
  if(panel==='brain')loadBrain();
  if(panel==='reply'&&focusReply){focusReply=false;setTimeout(()=>{if(panel==='reply')$('reply-input').focus({preventScroll:true});},40);}
 }
 if(panel==='settings'&&oldPanel==='settings'&&oldLang===lang)refreshNativeSettingsProjection(oldNativeProjection);
 if(panel==='settings'&&nativeSettings())showShortcutStatus();
 const focusEpoch=Number(data.chatFocusEpoch)||0;
 if(panel==='chat'&&(oldPanel!=='chat'||focusEpoch!==lastChatFocus)){$('chat-input').focus({preventScroll:true});}
 lastChatFocus=focusEpoch;animateHop(data.hop,p);
 if(panel!=='brain')brainLoaded=false;
 $('connected-light').className='status-dot'+(data.busy?' busy':data.connected?' online':'');
 const link=$('connect-dot'),de=lang==='de';
 link.hidden=!!(data.connected&&data.ready&&!data.draftPresent||data.busy||data.calling);
 $('connection-text').textContent=link.hidden?(data.busy?t('busy'):data.connected?t('connected'):t('connecting')):'';
 link.textContent=data.loginPage?(de?'Bei ChatGPT anmelden':'Sign in to ChatGPT'):
   data.isolated?(de?'Testprofil · Mit ChatGPT verbinden':'Test profile · Connect to ChatGPT'):
   data.draftPresent&&data.connected?(de?'Entwurf öffnen und prüfen':'Review full-chat draft'):
   data.exactRoute?(de?'Eingabe fehlt · Erneut prüfen':'Editor unavailable · Retry'):
   (de?'Mit ChatGPT verbinden':'Connect to ChatGPT');
 link.title=de?'Im offiziellen Chat bei Bedarf anmelden und deinen bestehenden persönlichen Dot auswählen.':'Sign in if prompted in the official chat and select your existing personal Dot.';
 link.onclick=()=>api.connectDot();
 for(const kind of ['chat','reply','peek'])renderLanguages(kind,data.languageCard);
 renderReplyMedia(data);
 const reply=(typeof data.reply==='string'?data.reply:'').trim();
 const key=JSON.stringify([data.replySequence,lang,reply]);
 if(previousCardKey!==key){
   previousCardKey=key;
   const host=$(panel==='peek'?'peek-text':'reply');
   const other=$(panel==='peek'?'reply':'peek-text');
   const follow=host.scrollHeight-host.scrollTop-host.clientHeight<16;
   const scroll=host.scrollTop;
   other.textContent=reply;
   dottyProtocol.render(host,reply,lang==='de');
   host.scrollTop=panel==='reply'&&oldPanel==='reply'?(follow?host.scrollHeight:scroll):0;
 }else if(panel==='peek'||panel==='reply'){
   const host=$(panel==='peek'?'peek-text':'reply'),other=$(panel==='peek'?'reply':'peek-text');
   if(other.querySelector('figure')){
     host.replaceChildren(...other.childNodes);
     other.textContent=reply;
   }
 }
 $('reply-wrap').hidden=false;$('latest-reply').hidden=!reply;
 const replyLabel=$('reply-wrap').querySelector('.reply-label');replyLabel.hidden=!(data.replyDemo||data.replyHint);replyLabel.textContent=data.replyDemo?t('demoLabel'):data.replyHint?t('hintLabel'):'';
 if(panel==='settings')sampleState();
 for(const kind of ['peek','reply']){
   const auto=$(kind+'-auto'),stop=$(kind+'-stop');
   auto.hidden=p.readAloudButton===false||data.replyDemo||data.replyHint;
   auto.setAttribute('aria-pressed',String(!!p.autoReadAloud));
   auto.title=t('autoReadAloud');
   auto.setAttribute('aria-label',auto.title);
   stop.hidden=!data.localSpeaking;
   stop.title=lang==='de'?'Vorlesen stoppen':'Stop reading';
   stop.setAttribute('aria-label',stop.title);
 }
 $('read-aloud').hidden=p.readAloudButton===false||data.replyDemo||data.replyHint;$('peek-listen').hidden=$('read-aloud').hidden;const speechStatus=typeof data.readAloudStatus==='string'?data.readAloudStatus:'';$('peek-audio-status').textContent=speechStatus;$('reply-audio-status').textContent=speechStatus;
 if(Array.isArray(data.attachments))attachments=data.attachments;renderAttachments(oldLang!==lang);refreshSend();
 folderPath=typeof data.folder==='string'&&data.folder?data.folder:folderPath;
 $('folder-label').textContent=folderPath||t('chooseFolder');$('folder-label').title=folderPath||'';
 $('send-code').disabled=pending||!folderPath||!$('code-input').value.trim();
 $('coding-status').textContent=data.codingStatus||t('codingIdle');
 const log=Array.isArray(data.codingLog)?data.codingLog:[];const sig=JSON.stringify(log);
 if(sig!==logSignature){logSignature=sig;$('coding-log').replaceChildren();for(const line of log){const li=document.createElement('li');if(line.time){const time=document.createElement('time');time.textContent=String(line.time);li.append(time);}const content=document.createElement('span');content.textContent=String(line.text||'');li.append(content);$('coding-log').append(li);}$('coding-log').parentElement.scrollTop=$('coding-log').parentElement.scrollHeight;}
 $('coding-empty').hidden=log.length>0;
 // Stamp only AFTER this trusted local source has applied the complete state.
 // Native fixed layout probes reject an asynchronous stale DOM revision.
 const appliedSequence=Number(data.replySequence),appliedRevision=Number(data.replyRevision);
 document.body.dataset.replySequence=Number.isSafeInteger(appliedSequence)&&appliedSequence>0?String(appliedSequence):'0';
 document.body.dataset.replyRevision=Number.isSafeInteger(appliedRevision)&&appliedRevision>0?String(appliedRevision):'0';
 queueBubbleFit();
}
function formatSize(bytes){const n=Number(bytes);if(!Number.isFinite(n))return '';return n<1024?n+' B':n<1048576?(n/1024).toFixed(0)+' KB':(n/1048576).toFixed(1)+' MB';}
const pngView=$('png-view'),pngImage=$('png-image');
$('png-close').onclick=()=>pngView.close();
pngView.onclose=()=>{pngImage.removeAttribute('src');pngImage.classList.remove('zoom');};
api.onReplyPreview(url=>{
 if(pngView.open||!['reply','peek'].includes(panel))return;
 pngImage.src=url;pngImage.alt=lang==='de'?'Antwortbild':'Reply image';pngView.showModal();
});
pngImage.onclick=()=>pngImage.classList.toggle('zoom');
function addPreview(chip,file){
 if(!/\.png$/i.test(file.name)||file.size>12000000)return;
 const button=document.createElement('button');button.type='button';button.textContent='PNG';
 button.title=lang==='de'?'Vorschau':'Preview';
 button.onclick=async()=>{
   button.disabled=true;
   try{
     const url=await api.pngPreview(file.id);
     if(!chip.isConnected||!chip.offsetWidth)return;
     if(!url){button.textContent='!';return;}
     pngImage.src=url;pngImage.alt=file.name;pngView.showModal();
   }finally{button.disabled=false;}
 };
 chip.append(button);
}
function renderAttachments(force=false){const sig=JSON.stringify(attachments);if(!force&&sig===attachmentSignature)return;attachmentSignature=sig;for(const id of ['chat-attachments','reply-attachments']){const el=$(id);el.replaceChildren();el.hidden=attachments.length===0;for(const file of attachments){const chip=document.createElement('div');chip.className='file-chip';const name=document.createElement('strong');name.textContent=file.name;name.title=file.name;const size=document.createElement('small');size.textContent=formatSize(file.size);const remove=document.createElement('button');remove.type='button';remove.textContent='×';remove.title=t('remove');remove.setAttribute('aria-label',t('remove')+': '+file.name);remove.onclick=async()=>{try{const next=await api.removeAttachment(file.id);if(Array.isArray(next))attachments=next;renderAttachments();refreshSend();}catch(e){status($(panel==='reply'?'reply-feedback':'chat-feedback'),e?.message||t('failed'));}};chip.append(name,size);addPreview(chip,file);chip.append(remove);el.append(chip);}}}
function refreshSend(){for(const mode of ['chat','reply'])$('send-'+mode).disabled=pending||(!$(mode+'-input').value.trim()&&!attachments.length);$('send-code').disabled=pending||!folderPath||!$('code-input').value.trim();}
async function attach(){try{const list=await api.chooseAttachments();if(Array.isArray(list))attachments=list;renderAttachments();refreshSend();}catch(e){status($(panel==='reply'?'reply-feedback':'chat-feedback'),e?.message||t('failed'));}}
let recordingField=null;
async function send(mode){if(recordingField)return;const id=mode==='coding'?'code':mode;const input=$(id+'-input'),feedback=$(mode==='coding'?'coding-feedback':id+'-feedback');const value=input.value.trim();if((!value&&(mode==='coding'||!attachments.length))||pending)return;if(mode==='coding'&&!folderPath){status(feedback,t('chooseProject'));return;}pending=true;status(feedback,t('pending'));refreshSend();try{const result=await api.sendText(value,mode==='coding'?$('coding-work-mode').checked?'coding-work':'coding':'chat');if(result?.ok){if(input.value.trim()===value)input.value='';if(mode!=='coding'){attachments=[];renderAttachments();}status(feedback,messageFor(result,'sent'));}else if(result?.submitted){if(input.value.trim()===value)input.value='';status(feedback,messageFor(result,'failed'));}else status(feedback,messageFor(result,'failed'));}catch(e){status(feedback,e?.message||t('failed'));}finally{pending=false;refreshSend();}}
function explainSelection(key){
 if(!key||key!==s?.preferences?.selectionHelp||!['reply','peek'].includes(panel)||pending||s?.calling||attachments.length)return false;
 const selection=window.getSelection(),source=$(panel==='reply'?'reply':'peek-text');
 if(!selection||selection.rangeCount!==1||!source.contains(selection.anchorNode)||!source.contains(selection.focusNode))return false;
 const text=selection.toString().trim();
 const field=$('reply-input');
 if(!text||text.length>1600||field.value||$('chat-input').value)return false;
 field.value=(lang==='de'?'Bitte erkläre diesen Ausschnitt:\n':'Please explain this excerpt:\n')+text;
 field.dispatchEvent(new Event('input',{bubbles:true}));
 if(panel==='peek')switchPanel('reply');
 else field.focus({preventScroll:true});
 return true;
}
document.addEventListener('keydown',event=>{
 if(event.isTrusted&&!event.repeat&&!event.isComposing&&event.ctrlKey&&event.shiftKey&&!event.altKey&&!event.metaKey&&
    explainSelection(event.key.toUpperCase()))event.preventDefault();
});
function connectForm(form,mode){form.onsubmit=e=>{e.preventDefault();send(mode);};const input=$(mode==='coding'?'code-input':mode+'-input');input.oninput=refreshSend;input.onkeydown=e=>{if(e.key==='Enter'&&!e.shiftKey&&!e.isComposing){e.preventDefault();send(mode);}};}
connectForm($('chat-form'),'chat');connectForm($('reply-form'),'reply');connectForm($('code-form'),'coding');
$('chat-history').onclick=openHistory;$('reply-history').onclick=openHistory;$('history-back').onclick=()=>switchPanel(historyReturn);$('history-full').onclick=()=>api.openFullChat();$('sleep-now').onclick=()=>api.sleepNow?.();$('latest-reply').onclick=()=>{focusReply=true;switchPanel('reply');};function expandPeek(){focusReply=true;switchPanel('reply');}
$('peek-expand').onclick=expandPeek;$('peek-text').addEventListener('click',e=>{if(e.target.closest('button,a,input,select,textarea,figure,[role=button]')||window.getSelection()?.toString())return;expandPeek();});$('peek-text').addEventListener('keydown',e=>{if(e.target===$('peek-text')&&(e.key==='Enter'||e.key===' ')){e.preventDefault();expandPeek();}});$('peek-dismiss').onclick=()=>switchPanel('none');$('peek-listen').onclick=()=>api.readAloud();for(const mode of ['chat','reply']){
 const mic=$(mode+'-dictate'),field=$(mode+'-input'),feedback=$(mode+'-feedback');
 const de=()=>lang==='de';
 const errors={
   engine:['Offline-Spracherkennung fehlt.','Offline recognizer unavailable.'],
   device:['Mikrofon und Zugriff prüfen.','Check microphone access.'],
   silence:['Nichts erkannt.','No speech recognized.'],
   timeout:['Zeit abgelaufen.','Timed out.'],
   cancel:['Abgebrochen.','Cancelled.'],
   changed:['Entwurf geändert.','Draft changed.']
 };
 api.onListening(()=>{if(recordingField===field)status(feedback,de()?'Sprich jetzt · Klick bricht ab':'Speak now · Click to cancel');});
 mic.onmousedown=e=>e.preventDefault();
 field.addEventListener('blur',()=>{if(recordingField===field)api.stopRecording();});
 mic.onclick=async()=>{
   if(recordingField){api.stopRecording();return;}
   if(pending||s?.calling)return;
   recordingField=field;
   const original=field.value,at=field.selectionEnd;
   field.focus({preventScroll:true});
   mic.setAttribute('aria-busy','true');
   status(feedback,de()?'Startet …':'Starting …');
   try{
     const answer=await api.dictate();
     if(!answer?.ok)throw Error(answer?.reason);
     if(field.value!==original||document.activeElement!==field||!field.offsetWidth)throw Error('changed');
     const left=at&&!/\s/.test(original[at-1])?' ':'';
     const right=at<original.length&&!/\s/.test(original[at])?' ':'';
     const insert=left+answer.text+right;
     if(original.length+insert.length>8000)throw Error('changed');
     field.setRangeText(insert,at,at,'end');
     field.dispatchEvent(new Event('input',{bubbles:true}));
     status(feedback,'');
   }catch(e){status(feedback,(errors[e.message]||errors.engine)[de()?0:1]);}
   finally{recordingField=null;mic.removeAttribute('aria-busy');}
 };
}
$('chat-attach').onclick=attach;$('reply-attach').onclick=attach;$('reply-full-chat').onclick=()=>api.openFullChat();
$('write-btn').onclick=openFromMascot;$('voice-btn').onclick=()=>api.voice();$('vision-btn').onclick=()=>api.vision();$('brain-btn').onclick=()=>switchPanel(panel==='brain'?'none':'brain');$('code-btn').onclick=()=>switchPanel(panel==='coding'?'none':'coding');$('settings-btn').onclick=()=>switchPanel(panel==='settings'?'none':'settings');$('collapse').onclick=()=>switchPanel('none');$('close-app').onclick=()=>api.closeApp();$('full-chat').onclick=()=>api.openFullChat();$('read-aloud').onclick=()=>api.readAloud();$('change-voice').onclick=()=>api.voiceSettings();
$('brain-preset').onchange=()=>{const p=presets[$('brain-preset').value];if(p)$('brain-text').value=p.text;};$('brain-text').oninput=()=>{$('brain-preset').value='';};
$('brain-save').onclick=async()=>{try{await api.saveBrain($('brain-text').value);status($('brain-feedback'),t('draftSaved'));}catch(e){status($('brain-feedback'),e?.message||t('failed'));}};
$('brain-share').onclick=async()=>{try{const r=await api.shareBrain($('brain-text').value);status($('brain-feedback'),messageFor(r,'sent'));}catch(e){status($('brain-feedback'),e?.message||t('failed'));}};
const projectButtons=['check','patch','undo'];
$('cancel-local').onclick=()=>api.cancelLocal();
for(const action of projectButtons)$('local-'+action).onclick=async()=>{
 const feedback=$('coding-feedback');
 if(!folderPath){status(feedback,t('chooseProject'));return;}
 for(const k of projectButtons)$('local-'+k).disabled=true;
 $('cancel-local').hidden=false;
 status(feedback,'…');
 try{const result=await api.localCheck(action);status(feedback,result?.message||'');}
 catch{status(feedback,t('failed'));}
 finally{
   $('cancel-local').hidden=true;
   for(const k of projectButtons)$('local-'+k).disabled=false;
 }
};
$('choose-folder').onclick=async()=>{try{const r=await api.chooseFolder();if(typeof r==='string'&&r){folderPath=r;$('folder-label').textContent=r;$('folder-label').title=r;$('send-code').disabled=pending||!$('code-input').value.trim();}}catch(e){status($('coding-feedback'),e?.message||t('failed'));}};
const settings=$('settings-form');$('sound-preview').onclick=()=>playReplySound(Number(settings.elements.replyVolume.value),settings.elements.soundStyle.value);settings.elements.avatarStyle.onchange=()=>{document.body.dataset.avatar=settings.elements.avatarStyle.value;updateAvatarGallery();};document.querySelectorAll('[data-avatar-choice]').forEach(card=>{card.onclick=()=>{settings.elements.avatarStyle.value=card.dataset.avatarChoice;settings.elements.avatarStyle.onchange();};});settings.elements.uiStyle.onchange=()=>{document.body.dataset.skin=settings.elements.uiStyle.value;document.body.dataset.ui=settings.elements.uiStyle.value==='soft'?'soft':'pixel';};settings.elements.replyVolume.oninput=()=>{$('volume-value').textContent=settings.elements.replyVolume.value+' %';};settings.elements.size.oninput=()=>{$('size-value').textContent=settings.elements.size.value+' %';};
settings.onsubmit=async e=>{e.preventDefault();const p={};for(const el of settings.elements){if(!el.name||el.dataset.nativeSettingsUnavailable==='true')continue;p[el.name]=el.type==='checkbox'?el.checked:['range','number'].includes(el.type)||el.name==='captureMax'?Number(el.value):el.value;}try{const result=await api.save(p);if(result?.ok===false||!result?.preferences){status($('settings-feedback'),result?.message||t('failed'));return;}updateUI(result);populateSettings();const conflicts=Object.entries(result.shortcutStatus||{}).filter(([,v])=>v==='conflict').map(([k])=>t(k));if(conflicts.length){status($('settings-feedback'),t('shortcutConflict')+conflicts.join(', '));return;}status($('settings-feedback'),t('saved'));switchPanel('none');}catch(err){status($('settings-feedback'),err?.message||t('failed'));}};
function dragHandler(node,click){let last=null,moved=false,origin=null;
 node.addEventListener('pointerdown',e=>{if(e.button!==0)return;last={x:e.screenX,y:e.screenY};origin={...last};moved=false;node.setPointerCapture(e.pointerId);e.preventDefault();});
 node.addEventListener('pointermove',e=>{if(!last)return;const x=e.screenX,y=e.screenY;if(!moved&&Math.hypot(x-origin.x,y-origin.y)<4)return;moved=true;const dx=Math.round(x-last.x),dy=Math.round(y-last.y);last={x,y};if(dx||dy)api.drag({x:dx,y:dy});});
 const end=e=>{if(!last)return;const clicked=!moved;last=null;if(node.hasPointerCapture(e.pointerId))node.releasePointerCapture(e.pointerId);if(clicked&&click)click(e);};node.addEventListener('pointerup',end);node.addEventListener('pointercancel',()=>{last=null;});}
function resizeHandler(node,action='resizePanel'){let last=null;
 node.addEventListener('pointerdown',e=>{if(e.button!==0||!api[action])return;last={x:e.screenX,y:e.screenY};node.setPointerCapture(e.pointerId);document.body.dataset.resizing='true';e.preventDefault();e.stopPropagation();});
 node.addEventListener('pointermove',e=>{if(!last)return;const x=e.screenX,y=e.screenY;const dx=Math.round(x-last.x),dy=Math.round(y-last.y);last={x,y};if(dx||dy)api[action]({x:dx,y:dy});e.preventDefault();});
 const end=e=>{if(!last)return;last=null;document.body.dataset.resizing='false';if(node.hasPointerCapture(e.pointerId))node.releasePointerCapture(e.pointerId);};node.addEventListener('pointerup',end);node.addEventListener('pointercancel',end);node.addEventListener('lostpointercapture',end);
 node.onkeydown=e=>{const step=e.shiftKey?30:10;const d={ArrowLeft:{x:-step,y:0},ArrowRight:{x:step,y:0},ArrowUp:{x:0,y:-step},ArrowDown:{x:0,y:step}}[e.key];if(d&&api[action]){e.preventDefault();api[action](d);}};
}
resizeHandler($('resize-grip'));resizeHandler($('avatar-resize-grip'),'resizeAvatar');
$('mascot').oncontextmenu=e=>{e.preventDefault();api.menu();};let lastMascotTap=null;dragHandler($('mascot'),e=>{const tap={time:performance.now(),x:e.screenX,y:e.screenY};if(window.DottyNavigation.isDoubleTap(lastMascotTap,tap)){lastMascotTap=null;switchPanel('chat');}else{lastMascotTap=tap;openFromMascot();}});dragHandler($('drag-handle'),null);$('mascot').onkeydown=e=>{if(e.key==='Enter'||e.key===' '){e.preventDefault();openFromMascot();}};
document.addEventListener('keydown',e=>{if(e.key==='Escape'&&!pngView.open&&panel!=='none'){e.preventDefault();switchPanel('none');}});
let lastPanelActivity=0;for(const event of ['pointerdown','keydown','input','wheel','pointerenter'])$('panel').addEventListener(event,()=>{const now=Date.now();if(now-lastPanelActivity>200||document.body.dataset.fading==='true'){lastPanelActivity=now;api.panelActivity?.();}},{passive:true});
window.addEventListener('resize',queueBubbleFit);document.fonts?.ready?.then(queueBubbleFit).catch(()=>{});$('badge').onclick=()=>{if(s?.unread)switchPanel('reply');};$('badge').onkeydown=e=>{if((e.key==='Enter'||e.key===' ')&&s?.unread){e.preventDefault();switchPanel('reply');}};$('greeting').onclick=()=>{if(s?.newReplyPending||s?.unread)switchPanel('reply');};$('greeting').onkeydown=e=>{if((e.key==='Enter'||e.key===' ')&&(s?.newReplyPending||s?.unread)){e.preventDefault();switchPanel('reply');}};$('reply').addEventListener('pointerdown',()=>api.markRead?.());$('peek-text').addEventListener('pointerdown',()=>api.markRead?.());api.onState(updateUI);api.state().then(updateUI).catch(()=>{});
