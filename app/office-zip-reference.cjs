'use strict';
const {crc32}=require('node:zlib');


// Fixed ASCII part names, stored ZIP entries, DOS date 1980-01-01.
function archive(parts){
  const local=[],central=[];
  let offset=0;
  for(const [name,xml] of Object.entries(parts)){
    const data=Buffer.from(xml);
    const header=Buffer.alloc(30);
    header.writeUInt32LE(0x04034b50);
    header.writeUInt16LE(20,4);
    header.writeUInt16LE(33,12);
    header.writeUInt32LE(crc32(data),14);
    header.writeUInt32LE(data.length,18);
    header.writeUInt32LE(data.length,22);
    header.writeUInt16LE(name.length,26);
    const record=Buffer.alloc(46);
    record.writeUInt32LE(0x02014b50);
    record.writeUInt16LE(20,4);
    header.copy(record,6,4);
    record.writeUInt32LE(offset,42);
    central.push(record,Buffer.from(name));
    local.push(header,Buffer.from(name),data);
    offset+=30+name.length+data.length;
  }
  const directory=Buffer.concat(central);
  const end=Buffer.alloc(22);
  end.writeUInt32LE(0x06054b50);
  end.writeUInt16LE(central.length/2,8);
  end.writeUInt16LE(central.length/2,10);
  end.writeUInt32LE(directory.length,12);
  end.writeUInt32LE(offset,16);
  if(offset+directory.length+22>65536)throw Error('office size');
  return Buffer.concat([...local,directory,end]);
}

module.exports={archive};
