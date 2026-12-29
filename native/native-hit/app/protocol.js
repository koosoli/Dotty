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
  function calculate(op,a,b){
    if(![a,b].every(x=>Number.isFinite(x)&&Math.abs(x)<=1e9))return null;
    const value=op==='+'?a+b:op==='-'?a-b:op==='*'?a*b:op==='/'&&b!==0?a/b:NaN;
    return Number.isFinite(value)?Number(value.toPrecision(12)):null;
  }
  function interactive(figure,item,de){
    const make=tag=>document.createElement(tag);
    if(item.type==='table'){
      const table=make('table');
      for(const [i,row] of [item.columns,...item.rows].entries()){
        const tr=make('tr');
        for(const value of row){
          const cell=make(i?'td':'th');
          if(!i)cell.scope='col';
          cell.textContent=String(value);tr.append(cell);
        }
        table.append(tr);
      }
      figure.append(table);return;
    }
    const output=make('output');
    output.setAttribute('aria-live','polite');
    if(item.type==='calculator'){
      const controls=make('div');
      const inputs=['a','b'].map(k=>{
        const input=make('input');
        input.type='number';input.min='-1000000000';input.max='1000000000';input.step='any';
        input.setAttribute('aria-label',k.toUpperCase());input.value=String(item[k]);
        return input;
      });
      const update=()=>{
        const value=calculate(item.op,...inputs.map(x=>x.valueAsNumber));
        output.textContent=value===null?'—':'= '+String(value);
      };
      controls.append(inputs[0],item.op,inputs[1]);
      controls.oninput=update;update();figure.append(controls,output);return;
    }
    const check=item.type==='checklist',items=check?item.items:item.options;
    const group='dotty-'+crypto.randomUUID();
    const inputs=items.map((text,index)=>{
      const row=make('label'),input=make('input');
      input.type=check?'checkbox':'radio';input.name=group;
      row.append(input,text);figure.append(row);
      input.onchange=()=>{
        if(check)output.textContent=inputs.filter(x=>x.checked).length+' / '+items.length;
        else if(item.type==='poll')output.textContent=(de?'Lokal gewählt: ':'Local choice: ')+text;
        else output.textContent=index===item.answer?(de?'Richtig':'Correct'):(de?'Noch einmal':'Try again');
      };
      return input;
    });
    if(check)output.textContent='0 / '+items.length;
    figure.append(output);
  }
  function render(el,raw,de=false){
    const block=visual(raw);
    if(!block){
      const movie=parse(raw,'film');
      if(movie&&typeof dottyFilm!=='undefined'&&dottyFilm.valid(movie.item)&&dottyFilm.render(el,movie,de))return;
      el.textContent=raw;return;
    }
    const {item,before,after}=block;
    const figure=document.createElement('figure');
    figure.className='local-chart';
    const caption=document.createElement('figcaption');
    caption.textContent=item.title;figure.append(caption);
    if(item.type!=='bar'){
      figure.className='dotty-card';
      caption.textContent=(de?'Lokal · ':'Local · ')+item.title;
      if(item.type==='scene3d'){
        if(typeof dottyScene==='undefined'){el.textContent=raw;return;}
        dottyScene(figure,item,de);
      }else interactive(figure,item,de);
      el.replaceChildren(before,figure,after);return;
    }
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
  return {parse,visual,render,calculate};
})();
if(typeof module!=='undefined')module.exports=dottyProtocol;
