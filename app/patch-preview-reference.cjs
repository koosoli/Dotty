'use strict';
function preview(text,relative,spec){
  const crlf=text.includes('\r\n');
  if(crlf&&text.replaceAll('\r\n','').includes('\n'))throw Error('mixed');
  const normalize=s=>crlf?s.replaceAll('\n','\r\n'):s;
  const old=normalize(spec.before),replacement=normalize(spec.after);
  const i=text.indexOf(old);
  if(i<0||i!==text.lastIndexOf(old))throw Error('ambiguous');
  const end=i+old.length;
  if((i>0&&text[i-1]!=='\n'&&!(i===1&&text[0]==='\ufeff'))||
     (end<text.length&&!text.startsWith(crlf?'\r\n':'\n',end)))throw Error('partial line');
  const next=text.slice(0,i)+replacement+text.slice(end);
  if(Buffer.byteLength(next)>262144||Buffer.from(next).toString()!==next)throw Error('size');
  const mark=(prefix,s)=>s.split('\n').map(line=>prefix+line.replaceAll('\t','    ')).join('\n');
  const line=text.slice(0,i).split('\n').length;
  const diff=relative+' @ '+line+'\n'+mark('- ',spec.before)+'\n'+mark('+ ',spec.after);
  return {next,diff};
}
module.exports={preview};
