'use strict';
const fs=require('node:fs'),path=require('node:path'),{app,nativeImage,BrowserWindow}=require('electron');
const root=__dirname,profile=path.join(root,'synthetic-profile');fs.mkdirSync(profile,{recursive:true});app.setName('NativeWicOracle');app.setPath('userData',profile);
const old=require(path.join(root,'..','blood6-release','Dotty','resources','app','image-copy.cjs'));
app.whenReady().then(()=>{
 const records=[],out=path.join(root,'raw-oracle');fs.mkdirSync(out,{recursive:true});
 for(const name of fs.readdirSync(path.join(root,'fixtures'))){
  const b=fs.readFileSync(path.join(root,'fixtures',name));
  try{
   const expected=old.dimensions(b),image=nativeImage.createFromBuffer(b);
   if(image.isEmpty()||image.getSize().width!==expected.width||image.getSize().height!==expected.height)throw Error('decode');
   const raw=image.toBitmap();fs.writeFileSync(path.join(out,name+'.bgra'),raw);
   for(const format of ['png','jpg'])fs.writeFileSync(path.join(out,name+'.'+format),old.convert(nativeImage,b,'full',format));
   records.push({name,w:expected.width,h:expected.height,length:raw.length});
  }catch(e){records.push({name,error:e.message});}
 }
 fs.writeFileSync(path.join(root,'raw-oracle.json'),JSON.stringify({records,windowCount:BrowserWindow.getAllWindows().length},null,2));app.quit();
}).catch(e=>{console.error(e);app.exit(1);});
