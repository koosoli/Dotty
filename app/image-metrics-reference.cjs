'use strict';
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

module.exports={dimensions,bounds};
