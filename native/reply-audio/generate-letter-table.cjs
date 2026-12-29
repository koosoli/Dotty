const fs=require('node:fs');
if(process.versions.unicode!=='16.0')throw new Error('Review Unicode version before changing pinned table');
const ranges=[];let start=-1;for(let i=0;i<=0x110000;i++){const yes=i<0x110000&&/\p{L}/u.test(String.fromCodePoint(i));if(yes&&start<0)start=i;if(!yes&&start>=0){ranges.push([start,i-1]);start=-1;}}
const out='#pragma once\n#include <array>\n#include <cstdint>\n#include <utility>\n// Generated from pinned Unicode 16.0 Node/V8 ECMAScript property L, not Windows NLS.\nnamespace dotty_reply_audio {\ninline constexpr std::array<std::pair<uint32_t,uint32_t>,'+ranges.length+'> letter_ranges={{\n'+ranges.map(([a,b])=>` {0x${a.toString(16)},0x${b.toString(16)}}`).join(',\n')+'\n}};\n}\n';
fs.writeFileSync(process.argv[2],out);console.log(process.version,process.versions.unicode,ranges.length);
