// Same synthetic framed calls, preallocated caller buffers; all actual WASM.
const fs=require('node:fs'),path=require('node:path'),{performance}=require('node:perf_hooks'),{transientCore}=require('../../app/core.cjs');
const {cases}=JSON.parse(fs.readFileSync(process.argv[2],'utf8')),results={};
for(const name of ['dotty_scene_raster','dotty_office_archive','dotty_csv_table','dotty_xlsx_rows','dotty_pptx_slides','dotty_document_text','dotty_patch_preview']){
 const c=cases.find(x=>x.name===name&&Number(x.expected)>0);if(!c)throw Error('missing '+name);
 const e=transientCore(),args=[],s={u8:1,u16:2,u32:4,f64:8},alloc=[];
 for(const a of c.args){if(!a.mode){args.push(a.type==='u64'?BigInt(a.value):a.value);continue;}
  const bytes=a.length*s[a.type],p=e.blood_alloc(Math.max(bytes,1),16)>>>0;alloc.push([p,Math.max(bytes,1)]);args.push(p,a.length);
  if(a.mode==='in')Buffer.from(a.data,'base64').copy(Buffer.from(e.memory.buffer,p,bytes));else Buffer.from(e.memory.buffer,p,bytes).fill(165);
 }
 const f=e[name];for(let i=0;i<10;i++)f(...args);
 const n=name==='dotty_scene_raster'?40:1500,times=[];
 for(let run=0;run<7;run++){const t=performance.now();for(let i=0;i<n;i++)f(...args);times.push((performance.now()-t)*1000/n);}
 times.sort((a,b)=>a-b);results[name]={median_us:times[3],iterations:n};for(const [p,b] of alloc)e.blood_free(p,b);
}
console.log(JSON.stringify(results));
