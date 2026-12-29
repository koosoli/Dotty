'use strict';
// Fixed trusted-host fixture input only; never load selected project or
// execute arbitrary source. Existing reference remains the authority.
const fs=require('node:fs'),path=require('node:path');
const source=path.resolve(process.argv[2]);
const frame=require(path.join(source,'settings-frame.cjs'));
const {clean}=require(path.join(source,'reference','preferences-reference.cjs'));
const {savedDot}=require(path.join(source,'reference','policy.cjs'));
const bytes=fs.readFileSync(0);
if(bytes.length>600000)throw Error('bounded synthetic request');
const req=JSON.parse(bytes.toString('utf8'));let next;
switch(req.op){
 case 'initial':next=clean({});break;
 case 'form':next=frame.formUpdate(req.current,req.values);break;
 case 'root':
   // Current exportAction choose/reset assigns outputRoot only, after trusted
   // directory validation; not a generic form input or remote message.
   if(typeof req.root!=='string'||req.root.length>1024)throw Error('root');
   next={...req.current,outputRoot:req.root};break;
 case 'session':
   // Selected Dot/session change revokes remembered approval, matching host.
   next={...req.current,url:savedDot(req.url),micApproved:false};break;
 default:throw Error('operation');
}
const saved=frame.saveBytes(next);
if(JSON.stringify(frame.decode(saved.frame),null,2)!==saved.bytes.toString('utf8'))throw Error('typed frame/JSON mismatch');
process.stdout.write(JSON.stringify({bytes:saved.bytes.toString('base64'),frame:saved.frame.toString('base64')}));
