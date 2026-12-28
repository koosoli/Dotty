'use strict';
// Shared by local renderer and main. A block is data only.
const dottyProtocol=(()=>{
  function parse(raw,kind){
    if(typeof raw!=='string'||raw.length>12000||!['patch','visual'].includes(kind))return null;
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
      if(c==='['||c==='{'){if(++depth>3)return null;}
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
    if(Object.keys(item).sort().join()!=='bars,title,type,v'||item.type!=='bar'||
       !safe(item.title,80)||!Array.isArray(item.bars)||!item.bars.length||item.bars.length>12)return null;
    for(const pair of item.bars){
      if(!Array.isArray(pair)||pair.length!==2||!safe(pair[0],40)||
         !Number.isFinite(pair[1])||pair[1]<0||pair[1]>1e9)return null;
    }
    return block;
  }
  function render(el,raw){
    const block=visual(raw);
    if(!block){el.textContent=raw;return;}
    const {item,before,after}=block;
    const figure=document.createElement('figure');
    figure.className='local-chart';
    const caption=document.createElement('figcaption');
    caption.textContent=item.title;figure.append(caption);
    const max=Math.max(1,...item.bars.map(pair=>pair[1]));
    for(const [name,value] of item.bars){
      const row=document.createElement('div');
      const bar=document.createElement('meter');
      bar.max=max;bar.value=value;bar.setAttribute('aria-label',name);
      const label=document.createElement('span');label.textContent=name;
      row.append(label,bar,String(value));figure.append(row);
    }
    el.replaceChildren(before,figure,after);
  }
  return {parse,visual,render};
})();
if(typeof module!=='undefined')module.exports=dottyProtocol;
