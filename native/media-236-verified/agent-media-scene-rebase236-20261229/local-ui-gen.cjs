'use strict';
const fs=require('node:fs'),path=require('node:path');
const src=fs.readFileSync(path.join(__dirname,'local-ui-bridge.js'),'utf8');
if(src.includes(')DOTTYLOCAL"'))throw Error('unsafe raw literal delimiter');
const chars=Array.from(src),parts=[];
for(let i=0;i<chars.length;i+=4000)parts.push('LR"DOTTYLOCAL('+chars.slice(i,i+4000).join('')+')DOTTYLOCAL"');
fs.writeFileSync(process.argv[2]||path.join(process.cwd(),'local-ui-script.h'),'#pragma once\ninline constexpr wchar_t local_ui_bootstrap[]='+parts.join('\n')+';\n','utf8');
