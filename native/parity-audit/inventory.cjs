'use strict';
// Immutable reference inventory, not a proof of behaviour. No execution of old app code.
const ts=require('typescript'),cp=require('node:child_process'),crypto=require('node:crypto'),fs=require('node:fs'),path=require('node:path');
const [oldRepo,newRepo,output]=process.argv.slice(2);
const old='e43a28d157fdb5dbd1d054a9c2def04da0424099';
const git=(repo,args)=>cp.execFileSync('git',['-C',repo,...args],{maxBuffer:24*1024*1024,windowsHide:true});
const head=git(newRepo,['rev-parse','HEAD']).toString().trim();
const listed=git(oldRepo,['ls-tree','-r','--name-only',old]).toString().trim().split(/\r?\n/);
const current=new Set(git(newRepo,['ls-tree','-r','--name-only',head]).toString().trim().split(/\r?\n/));
const hash=b=>crypto.createHash('sha256').update(b).digest('hex');
const csv=(rows)=>rows.map(r=>r.map(v=>'"'+String(v??'').replaceAll('"','""')+'"').join(',')).join('\n')+'\n';
const files=[['legacy_file','legacy_lines','sha256','current_same_path','owner','audit_status']];
const funcs=[['legacy_file','start_line','end_line','kind','name_or_context','owner','parity_status','native_implementation','evidence']];
function owner(f){
 if(f==='app/main.cjs'||f==='app/preload.cjs'||f==='app/avatar.js'||f==='app/settings.js')return 'shared: bridge/ui/docs/image/platform/scene';
 if(/^app\/(avatar\.(css|html)|bubble\.|bubble-size|panel-timeout|panels\.css|settings\.html|fonts\/)/.test(f))return 'ui';
 if(/^app\/(local-speech|speech-text|sapi-list|microphone|neural|dictation|sound-presets)/.test(f)||f.startsWith('speech/'))return 'platform';
 if(/^app\/(attachment-bridge|capture\.|film\.js|image-|media-policy|opaque-png|outputs|office-zip|pptx|xlsx|csv|document-text|recipe|reply-image|scene(?:-raster)?\.)/.test(f)||f.startsWith('tools/opaque-png-worker/'))return 'image';
 if(/^app\/(brain\.|coding-request|pins|preferences|project-|patch-preview|policy|presets)/.test(f)||f==='tools/diagnostics.cjs')return 'docs';
 if(/^app\/(chord-process|dot-bridge|shortcuts|session|live)/.test(f)||f.startsWith('hotkey/'))return 'bridge';
 if(/^app\/(core|dom|history-bridge|navigation|parse-input|protocol|geometry)/.test(f)||f.startsWith('prototype/'))return 'scene';
 return 'root';
}
function label(n,sf){
 if(n.name)return n.name.getText(sf).slice(0,100);
 const p=n.parent;if(ts.isVariableDeclaration(p)||ts.isPropertyAssignment(p))return p.name.getText(sf).slice(0,100);
 if(ts.isBinaryExpression(p)&&p.right===n)return p.left.getText(sf).slice(0,100);
 if(ts.isCallExpression(p))return 'callback of '+p.expression.getText(sf).slice(0,92);
 return '<anonymous>';
}
for(const f of listed){
 const isCode=/\.(?:cjs|js|css|html|py|ps1|c|cpp|h|hpp|blood|json|yml|md|txt)$/i.test(f)||['LICENSE','NOTICE','.gitattributes','.gitignore'].includes(f);
 const bytes=git(oldRepo,['show',`${old}:${f}`]);const text=isCode?bytes.toString('utf8'):'';
 let same='absent';if(current.has(f))same=hash(bytes)===hash(git(newRepo,['show',`${head}:${f}`]))?'identical source bytes (not runtime parity)':'changed source bytes';
 const who=f.startsWith('app/tests/')?'test oracle / '+owner(f.replace('app/tests/','app/').replace('.test.cjs','.cjs')):owner(f);
 const lines=isCode?(text.length?text.split('\n').length-(text.endsWith('\n')?1:0):0):'binary';
 files.push([f,lines,hash(bytes),same,who,'unreviewed']);
 if(/\.(?:cjs|js)$/i.test(f)){
  const sf=ts.createSourceFile(f,text,ts.ScriptTarget.Latest,true,ts.ScriptKind.JS);
  function visit(n){if(ts.isFunctionLike(n)&&n.body){const a=sf.getLineAndCharacterOfPosition(n.getStart(sf)).line+1; const b=sf.getLineAndCharacterOfPosition(n.getEnd()).line+1; funcs.push([f,a,b,ts.SyntaxKind[n.kind],label(n,sf),who,'unreviewed','','']);}ts.forEachChild(n,visit);}
  visit(sf);
 }else if(/\.(?:blood|py|ps1|c|cpp|hpp|h)$/i.test(f)){
  // Declaration hints only: full line coverage for non-JS is manual. Never mark
  // a file covered just because the heuristic didn't identify a function.
  const rows=text.split('\n');for(let i=0;i<rows.length;i++){let m=rows[i].match(/^\s*(?:(?:pub|priv|extern|async)\s+)*(?:fn|def|function)\s+([A-Za-z_][\w-]*)\s*\(/i);if(!m&&/\.(?:c|cpp|hpp|h)$/i.test(f))m=rows[i].match(/^\s*(?:static\s+|inline\s+|extern\s+"C"\s+)?(?:[\w:*&<>]+\s+)+([A-Za-z_]\w*)\s*\([^;{}]*\)\s*\{/);if(m)funcs.push([f,i+1,'manual','declaration hint',m[1],who,'unreviewed','','']);}
 }
}
fs.mkdirSync(output,{recursive:true});fs.writeFileSync(path.join(output,'legacy-file-inventory.csv'),csv(files));fs.writeFileSync(path.join(output,'legacy-function-inventory.csv'),csv(funcs));
console.log(JSON.stringify({reference:old,nativeSource:head,files:files.length-1,sourceFunctions:funcs.length-1,sourceLines:files.slice(1).reduce((a,r)=>a+(Number.isInteger(r[1])?r[1]:0),0),identical:files.slice(1).filter(r=>r[3].startsWith('identical')).length}));
