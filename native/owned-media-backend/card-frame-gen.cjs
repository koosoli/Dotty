'use strict';
// Build-time read only exact legacy parser source (not execute requires).
const fs=require('node:fs'),path=require('node:path'),crypto=require('node:crypto');
const repo=path.resolve(process.argv[2]||path.join(__dirname,'../..'));
const output=process.argv[3]||path.join(__dirname,'card-frame-script.h');
const pins={'protocol.js':'b378c14ccb00ef8c26ee3bf672b4848176d294e39041d04bbcbe08d093de1a0b','pptx.cjs':'e79d3daa1dcb2c2c9d91231dde67562c2c06b3d4b71957798d54692ede8cc4b8'};
function pinned(name){const b=fs.readFileSync(path.join(repo,'app',name));if(crypto.createHash('sha256').update(b).digest('hex')!==pins[name])throw Error('Legacy parser source differs: '+name);return b.toString('utf8');}
const end="if(typeof module!=='undefined')module.exports=dottyProtocol;";
const proto=pinned('protocol.js');if(!proto.trimEnd().endsWith(end))throw Error('protocol marker');
const parserEnd=proto.indexOf('  function calculate(');if(parserEnd<0)throw Error('visual parser marker');const protocol=proto.slice(0,parserEnd)+'  return {parse,visual};\n})();\n';
const pptx=pinned('pptx.cjs'),first=pptx.indexOf('function slides(raw){'),last=pptx.indexOf('\nconst base=',first);if(first<0||last<0)throw Error('slide marker');const slides=pptx.slice(first,last).trimEnd();
const source=fs.readFileSync(path.join(__dirname,'card-frame-source.js'),'utf8');
const script=`(()=>{if(window.top!==window||location.href!=='https://dotty-ui.invalid/avatar.html')return null;\n${protocol}\nconst {parse}=dottyProtocol;\n${slides}\n${source}\nreturn frameCard(DOTTY_CARD_RAW_PLACEHOLDER);})()`;
if(script.includes(')DOTTYCARD"')||script.split('DOTTY_CARD_RAW_PLACEHOLDER').length!==2)throw Error('script sentinel');
fs.writeFileSync(output,'#pragma once\nstatic constexpr wchar_t dotty_card_frame_script[]=LR"DOTTYCARD('+script+')DOTTYCARD";\n');
if(process.argv[4])fs.writeFileSync(process.argv[4],script);
console.log('Pinned protocol/slides source generated',crypto.createHash('sha256').update(script).digest('hex'));
