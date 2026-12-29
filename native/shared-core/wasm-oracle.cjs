// Exact current WASM calls on synthetic data, for native ABI parity.
'use strict';
const fs=require('node:fs'),path=require('node:path'),crypto=require('node:crypto'),assert=require('node:assert/strict');
const app=path.resolve(__dirname,'../../app'),core=require(path.join(app,'core.cjs')),realLoad=core.loadCore,realTransient=core.transientCore;
const cases=[],covered=new Set();
const scalar={
 dotty_allow_capture:['u32','u32','u32','u32','u32','u32'],dotty_bubble_columns:['i32'],dotty_bubble_height:['i32','i32','i32'],dotty_bubble_lines:['i32','i32'],dotty_bubble_width:['i32','i32'],
 dotty_clamp:['i32','i32','i32'],dotty_fitted_bubble:['i32','f64','f64','f64','f64'],dotty_footprint_axis:['i32','i32'],dotty_image_crop:['u64','u64','i32'],dotty_live_classify:['u32'],dotty_max_panel_height:['i32','i32'],dotty_media_capture_rect:['u64','u64','u64','u64'],
 dotty_panel_can_dismiss:['i32','i32','u32'],dotty_panel_can_fade:['u32'],dotty_panel_seconds:['i32','i32','i32','i32'],dotty_pose:['u32','u32','u32'],dotty_preference_number:['f64','f64','f64','f64','i32'],dotty_session_assess:['u32'],dotty_show_reply:['u32','u32','u32','u32'],dotty_transition:['u32','u32'],dotty_unread:['u32','u32','u32'],dotty_window_height:['i32','i32','i32','i32'],dotty_window_width:['i32','i32','i32','i32']
};
const f64Out=new Set(['dotty_fitted_bubble','dotty_preference_number']),u64Out=new Set(['dotty_image_crop','dotty_image_dimensions','dotty_media_png_header','dotty_csv_table','dotty_document_text','dotty_office_archive','dotty_pptx_slides','dotty_scene_raster','dotty_xlsx_rows']);
const u32Out=new Set(['dotty_allow_capture','dotty_live_classify','dotty_patch_preview','dotty_pose','dotty_session_assess','dotty_show_reply','dotty_speech_segments','dotty_transition','dotty_unread','dotty_zip_crc32']);
const slice={
 dotty_csv_table:[['in','u8'],['out','u8']],dotty_document_text:[['in','u8'],['out','u8']],dotty_image_dimensions:[['in','u8']],dotty_media_attachment:[['in','u8'],'u64','u64','i32'],dotty_media_png_header:[['in','u8'],'u64'],
 dotty_office_archive:[['in','u8'],['out','u8']],dotty_patch_preview:[['in','u8'],['out','u8']],dotty_pptx_slides:[['in','u8'],['out','u8']],dotty_scene_raster:[['in','f64'],['out','u8']],dotty_speech_segments:[['in','u16'],['out','u32']],dotty_speech_text_eligible:[['in','u16']],dotty_xlsx_rows:[['in','u8'],['out','u8']],dotty_zip_crc32:[['in','u8']]
};
const byteSize={u8:1,u16:2,u32:4,f64:8},hash=b=>crypto.createHash('sha256').update(b).digest('hex');
const val=(x,t)=>t==='u64'?x.toString():t==='u32'?x>>>0:x;
function record(e,name,args,desc){
 let i=0,packed=[],outs=[];
 for(const d of desc){
  if(typeof d==='string'){packed.push({type:d,value:val(args[i++],d)});continue;}
  const [mode,type]=d,ptr=args[i++],length=args[i++],view=Buffer.from(e.memory.buffer,ptr,length*byteSize[type]);
  if(mode==='out'){view.fill(165);packed.push({type,mode,length});outs.push({view,ptr,length,type});}
  else packed.push({type,mode,length,data:view.toString('base64')});
 }
 assert.equal(i,args.length);
 let value=e[name](...args),ret=f64Out.has(name)?'f64':u64Out.has(name)?'u64':u32Out.has(name)?'u32':'i32';
 // WASM allocations can grow memory, use fresh views after call.
 const out=outs.map(o=>hash(Buffer.from(e.memory.buffer,o.ptr,o.length*byteSize[o.type])));
 cases.push({name,ret,expected:val(value,ret),args:packed,out});covered.add(name);return value;
}
function wrap(e){const w={...e};for(const [n,d] of Object.entries(slice))w[n]=(...a)=>record(e,n,a,d);return w;}
core.loadCore=()=>wrap(realLoad());core.transientCore=()=>wrap(realTransient());
const e=realLoad();
for(const [n,d] of Object.entries(scalar)){
 let samples=[];
 if(n==='dotty_media_capture_rect')samples=[[0,0,640,480],[1,1,1,50],[100,200,2000,1000],[1,2,2001,1000],[9007199254740991,0,32,32]];
 else if(n==='dotty_image_crop')samples=[[640,480,0],[1920,1080,1],[1080,1920,2],[0,2,0],[8192,8192,1]];
 else if(n==='dotty_fitted_bubble')samples=[[0,200,180,150,1080],[1,300,256,512,800],[0,50,123,999,320]];
 else if(n==='dotty_preference_number')samples=[[0,0,100,10,1],[15.4,0,100,10,1],[200,0,100,10,1],[-20,0,100,10,1],[0,0,100,10,0]];
 else if(n.includes('classify')||n.includes('assess')||n.includes('fade'))samples=Array.from({length:256},(_,x)=>[x]);
 else for(let j=0;j<20;j++)samples.push(d.map((_t,i)=>(j*(i+3)+i)%19));
 for(const a of samples)record(e,n,a.map((v,i)=>d[i]==='u64'?BigInt(v):v),d);
}
const get=n=>require(path.join(app,n));
const raw=c=>['```dotty-visual',JSON.stringify({v:1,title:'Synthetic',...c}),'```'].join('\n');
const table={type:'table',columns:['A','B'],rows:[['=SUM(A1)',2],['Fish & chips','Schrödi'],['line next',-7]]};
const txt=raw(table);
get('csv.cjs').csv(txt);get('outputs.cjs').xlsx(txt);
get('pptx.cjs').pptx(['```dotty-slides',JSON.stringify({v:1,slides:[{title:'Start',points:['A','B']},{title:'End',points:['Schrödi']}]}),'```'].join('\n'));
for(const c of [table,{type:'bar',bars:[['A',1],['B',2]]},{type:'checklist',items:['One','Two']},{type:'quiz',options:['A','B'],answer:0}]){
 try{get('document-text.cjs').documentText(raw(c));}catch{}
}
get('office-zip.cjs').archive({'one.txt':'abc','dir/two.txt':'Schrödi'});
get('patch-preview.cjs').preview('hello\r\nworld\r\n','example.txt',{before:'world',after:'new world'});
for(const shape of ['cube','sphere','cylinder'])for(const [yaw,pitch] of [[.6,.35],[0,0],[1,.8]])assert.ok(get('scene-raster.cjs').raster([{shape,at:[0,0,0],size:1.5}],yaw,pitch));
for(const text of ['Hallo! Was geht?','Schrödi — test.','A'.repeat(360),'\ud800','こんにちは']){get('speech-text.cjs').segments(text);get('speech-text.cjs').eligible(text,{language:'de',speechEngine:'auto'});}
const png=Buffer.alloc(33);Buffer.from('89504e470d0a1a0a0000000d49484452','hex').copy(png);png.writeUInt32BE(640,16);png.writeUInt32BE(480,20);
get('image-copy.cjs').dimensions(png);get('media-policy.cjs').pngHeader(png);get('media-policy.cjs').attachmentAllowed('image.png','image/png',4194304);
const ptr=e.blood_alloc(16,16)>>>0;assert.ok(ptr);Buffer.from('synthetic bytes!').copy(Buffer.from(e.memory.buffer,ptr,16));record(e,'dotty_zip_crc32',[ptr,16],slice.dotty_zip_crc32);e.blood_free(ptr,16);
const expected=[...Object.keys(scalar),...Object.keys(slice)].sort();
assert.deepEqual([...covered].sort(),expected);
assert.deepEqual(Object.keys(e).filter(x=>x.startsWith('dotty_')).sort(),expected);
fs.writeFileSync(process.argv[2],JSON.stringify({exports:expected,cases}));console.log('WASM oracle',cases.length,'calls',expected.length,'exports');
