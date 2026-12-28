'use strict';
const fs=require('node:fs/promises');

function dimensions(data){
  if(!Buffer.isBuffer(data)||data.length<33||data.length>12000000)throw Error('size');
  let width,height;
  if(data.subarray(0,16).toString('hex')==='89504e470d0a1a0a0000000d49484452'){
    width=data.readUInt32BE(16);height=data.readUInt32BE(20);
  }else if(data.readUInt16BE(0)===0xffd8){
    // Support the common baseline and progressive JPEG frames only.
    let i=2;
    for(let n=0;n<256&&i+4<=data.length;n++){
      if(data[i++]!==255)break;
      const marker=data[i++],size=data.readUInt16BE(i);
      if(size<2||i+size>data.length)break;
      if(marker===0xc0||marker===0xc2){
        if(size<11||data[i+2]!==8)break;
        height=data.readUInt16BE(i+3);width=data.readUInt16BE(i+5);break;
      }
      if(!(marker>=0xe0&&marker<=0xef||[0xdb,0xc4,0xdd,0xfe].includes(marker)))break;
      i+=size;
    }
  }
  if(!width||!height||width>8192||height>8192||width*height>12000000)throw Error('dimensions');
  return {width,height};
}

function bounds({width,height},mode){
  if(![width,height].every(n=>Number.isInteger(n)&&n>0&&n<=8192)||width*height>12000000)throw Error('bounds');
  if(mode==='full')return {x:0,y:0,width,height};
  if(!['square','wide'].includes(mode))throw Error('crop');
  const [a,b]=mode==='square'?[1,1]:[16,9];
  const unit=Math.floor(Math.min(width/a,height/b));
  if(!unit)throw Error('crop');
  const w=a*unit,h=b*unit;
  return {x:Math.floor((width-w)/2),y:Math.floor((height-h)/2),width:w,height:h};
}

async function readImage(file){
  if(!/\.(png|jpe?g)$/i.test(file)||/^[/\\]{2}/.test(file)||file.slice(2).includes(':'))throw Error('path');
  const stat=await fs.lstat(file);
  if(!stat.isFile()||stat.size>12000000||await fs.realpath(file)!==file)throw Error('size');
  const handle=await fs.open(file,'r');
  try{
    const current=await handle.stat();
    if(current.ino!==stat.ino||current.dev!==stat.dev||current.size!==stat.size)throw Error('changed');
    const data=Buffer.alloc(stat.size);
    if((await handle.read(data,0,data.length,0)).bytesRead!==data.length)throw Error('read');
    return data;
  }finally{await handle.close();}
}

function convert(nativeImage,data,mode,format,maxEdge){
  const size=dimensions(data),area=bounds(size,mode);
  const image=nativeImage.createFromBuffer(data);
  if(image.isEmpty()||image.getSize().width!==size.width||image.getSize().height!==size.height)throw Error('decode');
  let result=mode==='full'?image:image.crop(area);
  if(result.isEmpty()||result.getSize().width!==area.width||result.getSize().height!==area.height)throw Error('crop');
  if(maxEdge!==undefined){
    if(![256,640,1280].includes(maxEdge))throw Error('edge');
    if(Math.max(area.width,area.height)>maxEdge){
      const scale=maxEdge/Math.max(area.width,area.height);
      result=result.resize({width:Math.max(1,Math.round(area.width*scale)),
        height:Math.max(1,Math.round(area.height*scale)),quality:'best'});
    }
  }
  if(format==='png')return result.toPNG();
  if(format==='jpg')return result.toJPEG(90);
  throw Error('format');
}
module.exports={dimensions,bounds,readImage,convert};
