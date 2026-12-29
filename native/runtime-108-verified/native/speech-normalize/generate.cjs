const fs=require('node:fs');if(process.versions.unicode!=='16.0')throw new Error('Review Unicode version before changing table');
const ranges=[];let start=-1;for(let i=0;i<=0x110000;i++){const yes=i<0x110000&&/\p{L}/u.test(String.fromCodePoint(i));if(yes&&start<0)start=i;if(!yes&&start>=0){ranges.push([start,i-1]);start=-1;}}
function tree(a,b,indent){if(a===b){const [lo,hi]=ranges[a];return `${indent}c>=${lo}&&c<=${hi}`;}
 const m=(a+b)>>1,limit=ranges[m][1];return `${indent}if c<=${limit}{\n${tree(a,m,indent+' ')}\n${indent}}else{\n${tree(m+1,b,indent+' ')}\n${indent}}`;}
const base=fs.readFileSync(process.argv[2],'utf8').replace(/^\uFEFF/,'');fs.writeFileSync(process.argv[3],base+'\n// Generated 677 Unicode 16.0 letter intervals.\npriv fn letter(c:u32)->bool{\n'+tree(0,ranges.length-1,' ')+'\n}\n');console.log(process.version,process.versions.unicode,ranges.length);
