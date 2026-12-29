'use strict';
const test=require('node:test'),assert=require('node:assert/strict'),vm=require('node:vm');
const {languageScript}=require('../dot-bridge.cjs');
const url='https://chatgpt.com/dots/0123456789abcdef~abcdef01234567';
const card={id:'a',labels:['Deutsch','English'],selected:null};
async function tryCard({groupName='Language',labels=card.labels,selected=false,href=url,id='a',request=card,chosen='English',toggles=false}={}){
 const clicks=[];
 const base={closest:()=>null,getClientRects:()=>[1],hasAttribute:()=>false,getAttribute:()=>null};
 const buttons=labels.map(label=>({...base,tagName:'BUTTON',innerText:label,click:()=>clicks.push(label),
   hasAttribute:k=>toggles&&k==='aria-pressed',getAttribute:k=>k==='aria-pressed'?(selected?'true':toggles?'false':null):null}));
 const group={...base,getAttribute:()=>groupName,querySelectorAll:()=>buttons};
 const row={...base,innerText:groupName+' '+labels.join(' '),getAttribute:()=>id,classList:{contains:()=>false},querySelectorAll:()=>[group]};
 const root={...base,querySelectorAll:q=>q.startsWith('article')?[row]:[]};
 await vm.runInNewContext(languageScript(url,request,chosen),{location:{href},URL,document:{querySelectorAll:q=>q==='main.thread-pane'?[root]:[]}});
 return clicks;
}
test('one exact original language control receives the click',async()=>{
 assert.deepEqual(await tryCard(),['English']);
});
test('reject sensitive, stale, duplicate, selected and cross-route cards',async()=>{
 for(const change of [{groupName:'Permissions'},{labels:['Approve','English']},{labels:['English','English']},{selected:true},{id:'b'},{href:url+'a'}]){
   assert.deepEqual(await tryCard(change),[]);
 }
});

test('explicit non-consent question options support arbitrary safe labels',async()=>{
 const labels=['Short','Detailed'];
 const request={id:'a',labels,selected:null,kind:'choice'};
 assert.deepEqual(await tryCard({groupName:'Choose an option',labels,request,chosen:'Detailed'}),['Detailed']);
});
test('generic permission or consent choices are never clicked in the bridge',async()=>{
 const labels=['Yes','No'];
 const request={id:'a',labels,selected:null,kind:'setup'};
 assert.deepEqual(await tryCard({groupName:'Choose an option',labels,request,chosen:'Yes'}),[]);
});

test('live question-labelled group with toggle buttons is recognized',async()=>{
 const groupName='Dotty UI-Test: Wähle eine Farbe.',labels=['Blau','Grün','Lavendel'];
 const request={id:'a',labels,selected:null,kind:'choice',prompt:groupName};
 assert.deepEqual(await tryCard({groupName,labels,request,chosen:'Grün',toggles:true}),['Grün']);
});
test('action approval group cannot trigger an action from the bridge',async()=>{
 const groupName='Genehmigung der Aktion',labels=['Einmal zulassen','Ablehnen'];
 const request={id:'a',labels,selected:null,kind:'setup',prompt:groupName};
 assert.deepEqual(await tryCard({groupName,labels,request,chosen:'Einmal zulassen',toggles:true}),[]);
});
