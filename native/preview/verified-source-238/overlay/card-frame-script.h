#pragma once
static constexpr wchar_t dotty_card_frame_script[]=LR"DOTTYCARD((()=>{if(window.top!==window||location.href!=='https://dotty-ui.invalid/avatar.html')return null;
'use strict';
// Shared by local renderer and main. A block is data only.
const dottyProtocol=(()=>{
  function parse(raw,kind){
    if(typeof raw!=='string'||raw.length>12000||!['patch','visual','film','slides'].includes(kind))return null;
    const lines=raw.split(/\r?\n/);
    const fences=[];
    for(let i=0;i<lines.length;i++)if(/^\s*```/.test(lines[i]))fences.push(i);
    if(fences.length!==2||lines[fences[0]].trimEnd()!=='```dotty-'+kind||lines[fences[1]].trimEnd()!=='```')return null;
    const data=lines.slice(fences[0]+1,fences[1]).join('\n');
    if(data.length>6000)return null;
    let depth=0,quoted=false;
    for(let i=0;i<data.length;i++){
      const c=data[i];
      if(quoted&&c==='\\'){i++;continue;}
      if(c==='"')quoted=!quoted;
      if(quoted)continue;
      if(c==='['||c==='{'){if(++depth>(kind==='film'?5:['slides','visual'].includes(kind)?4:3))return null;}
      if(c===']'||c==='}')depth--;
    }
    try{
      const item=JSON.parse(data);
      if(!item||item.v!==1||Array.isArray(item))return null;
      return {item,before:lines.slice(0,fences[0]).join('\n'),after:lines.slice(fences[1]+1).join('\n')};
    }catch{return null;}
  }
  function visual(raw){
    const block=parse(raw,'visual');
    if(!block)return null;
    const {item}=block;
    const safe=(s,n)=>typeof s==='string'&&s.length<=n&&s.trim()&&!/[\x00-\x1f<>\u202a-\u202e\u2066-\u2069]/u.test(s);
    if(!safe(item.title,80))return null;
    const fields=keys=>Object.keys(item).sort().join()===keys;
    const list=(arr,min,max,limit)=>Array.isArray(arr)&&arr.length>=min&&arr.length<=max&&arr.every(x=>safe(x,limit));
    const numeric=n=>Number.isFinite(n)&&Math.abs(n)<=1e9;
    switch(item.type){
      case 'scene3d':
        return fields('objects,title,type,v')&&Array.isArray(item.objects)&&
          item.objects.length>=1&&item.objects.length<=4&&item.objects.every(o=>
            o&&Object.keys(o).sort().join()==='at,label,shape,size'&&
            ['cube','sphere','cylinder'].includes(o.shape)&&safe(o.label,24)&&
            Array.isArray(o.at)&&o.at.length===3&&o.at.every(x=>Number.isFinite(x)&&Math.abs(x)<=3)&&
            Number.isFinite(o.size)&&o.size>=0.5&&o.size<=3)?block:null;
      case 'checklist':
        return fields('items,title,type,v')&&list(item.items,1,12,100)?block:null;
      case 'poll':
      case 'quiz':{
        const quiz=item.type==='quiz';
        if(!fields(quiz?'answer,options,title,type,v':'options,title,type,v')||
           !list(item.options,2,6,80)||new Set(item.options).size!==item.options.length)return null;
        return !quiz||Number.isInteger(item.answer)&&item.answer>=0&&item.answer<item.options.length?block:null;
      }
      case 'table':
        return fields('columns,rows,title,type,v')&&list(item.columns,1,5,40)&&Array.isArray(item.rows)&&
          item.rows.length>0&&item.rows.length<=20&&item.rows.every(row=>Array.isArray(row)&&
            row.length===item.columns.length&&row.every(cell=>safe(cell,100)||numeric(cell)))?block:null;
      case 'calculator':
        return fields('a,b,op,title,type,v')&&['+','-','*','/'].includes(item.op)&&numeric(item.a)&&numeric(item.b)?block:null;
    }
    if(Object.keys(item).sort().join()!=='bars,title,type,v'||item.type!=='bar'||
       !safe(item.title,80)||!Array.isArray(item.bars)||!item.bars.length||item.bars.length>12)return null;
    for(const pair of item.bars){
      if(!Array.isArray(pair)||pair.length!==2||!safe(pair[0],40)||
         !Number.isFinite(pair[1])||pair[1]<0||pair[1]>1e9)return null;
    }
    return block;
  }
  return {parse,visual};
})();

const {parse}=dottyProtocol;
function slides(raw){
  const deck=parse(raw,'slides')?.item;
  const valid=(s,n)=>typeof s==='string'&&s.trim()&&s.length<=n&&
    !/[<>\x00-\x1f\\\u202a-\u202e\u2066-\u2069\ufffe\uffff\ud800-\udfff]|[a-z][a-z0-9+.-]*:\/\/|www\.|\/\/|(?:data|file|javascript|mailto):/iu.test(s);
  if(!deck||Object.keys(deck).sort().join()!=='slides,v'||!Array.isArray(deck.slides)||
    !deck.slides.length||deck.slides.length>8)return null;
  return deck.slides.every(s=>s&&Object.keys(s).sort().join()==='points,title'&&
    valid(s.title,42)&&Array.isArray(s.points)&&s.points.length>=1&&s.points.length<=4&&
    s.points.every(p=>valid(p,68)))?deck.slides:null;
}
// Fixed trusted local card framing only. `raw` comes from the actual owning
// native current selected-Dot status, quoted as data by the host. Never eval
// any content; no DOM reads/writes, file/device, network, or posted messages.
function frameCard(raw){
 const blank={v:1,kind:0,document:'',csv:'',rows:'',slides:''};
 if(typeof raw!=='string'||raw.length>12000||!raw.length)return null;
 const base64=bytes=>{let s='';for(let i=0;i<bytes.length;i++)s+=String.fromCharCode(bytes[i]);return btoa(s);};
 const utf16=s=>{const b=new Uint8Array(s.length*2);for(let i=0;i<s.length;i++){let c=s.charCodeAt(i);b[2*i]=c&255;b[2*i+1]=c>>8;}return b;};
 const encoder=new TextEncoder(),put16=(b,n)=>{b.push(n&255,n>>8);},append=(b,d)=>{for(const x of d)b.push(x);};
 const tableFrame=(card,sheet)=>{const bytes=[];for(const row of [card.columns,...card.rows])for(let i=0;i<row.length;i++){
   const v=row[i],string=typeof v==='string';if(sheet&&string&&/[\u0000-\u001f\ufffe\uffff\ud800-\udfff]/u.test(v))return '';
   const data=encoder.encode(String(v));if(!data.length||data.length>400)return '';bytes.push((string?1:0)|(i===row.length-1?2:0));put16(bytes,data.length);append(bytes,data);
  }return bytes.length<=32768?base64(bytes):'';};
 const card=dottyProtocol.visual(raw);
 if(card){const {before,after,item}=card;let kind,rows;
  switch(item.type){case 'scene3d':kind=1;rows=item.objects.map(o=>[o.label,o.shape,...o.at]);break;case 'bar':kind=2;rows=item.bars;break;case 'table':kind=3;rows=[item.columns,...item.rows];break;case 'calculator':kind=4;rows=[[item.a,item.op,item.b]];break;default:kind=5;rows=(item.items||item.options).map(x=>[x]);}
  let frame=String.fromCharCode(kind);for(const s of [before,item.title,after])frame+=String.fromCharCode(s.length)+s;frame+=String.fromCharCode(rows.length);
  for(const row of rows){frame+=String.fromCharCode(row.length);for(const v of row){const s=String(v);if(!s.length||s.length>100)return null;frame+=String.fromCharCode(s.length)+s;}}
  const data=utf16(frame);if(data.length>32768)return null;
  return {...blank,kind:item.type==='table'?2:1,document:base64(data),csv:item.type==='table'?tableFrame(item,false):'',rows:item.type==='table'?tableFrame(item,true):''};
 }
 const pages=slides(raw);if(!pages)return blank;const bytes=[pages.length];
 for(const page of pages){const fields=[page.title,...page.points].map(s=>encoder.encode(s));if(fields.some((b,i)=>!b.length||b.length>(i===0?126:204)))return null;bytes.push(fields.length-1);for(const field of fields){put16(bytes,field.length);append(bytes,field);}}
 return bytes.length<=8192?{...blank,kind:3,slides:base64(bytes)}:null;
}

return frameCard(DOTTY_CARD_RAW_PLACEHOLDER);})())DOTTYCARD";
