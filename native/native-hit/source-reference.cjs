'use strict';
const fs=require('node:fs'),path=require('node:path');
const src=fs.readFileSync(path.join(__dirname,'resize-source.js'),'utf8');
const resize=new Function('prefs','delta',src);
const nav=require('./app/navigation.js');
const values=[-300,-193,-144,-14.4,-5.76,-4,-1.5,-1,-.5,-.001,0,.001,.5,1,1.5,4,5.76,14.4,144,193,300];
const rows=[];
for(const old of [50,51,75,99,100,149,150])for(const x of values)for(const y of values)rows.push(['R',old,x,y,resize({size:old},{x,y})].join(' '));
for(const panel of ['none','chat','reply','peek'])for(let flags=0;flags<8;flags++){
 const target=(flags&4)?'chat':nav.targetForClick(panel,!!(flags&1),!!(flags&2));
 rows.push(['N',['none','chat','reply','peek'].indexOf(panel),flags,['none','chat','reply'].indexOf(target)].join(' '));
}
for(const x of values)for(const y of values){
 rows.push(['D',x,y,Number(Math.hypot(x,y)>=4)].join(' '));
 for(const dt of [0,499,500,501])rows.push(['T',dt,x,y,Number(nav.isDoubleTap({time:1000,x:0,y:0},{time:1000+dt,x,y}))].join(' '));
}
fs.writeFileSync(path.join(__dirname,'maps','source-events.txt'),rows.join('\n')+'\n');
console.log(rows.length,'direct original JS reference event cases');
