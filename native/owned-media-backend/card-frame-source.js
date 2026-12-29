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
