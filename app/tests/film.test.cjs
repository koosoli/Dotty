'use strict';
const test=require('node:test'),assert=require('node:assert/strict');
const {parse}=require('../protocol.js'),{valid,point}=require('../film.js');
const track={shape:'circle',label:'Ball',keys:[[0,10,20],[2,30,80],[4,60,40]]};
const scene={v:1,title:'Motion',duration:4,tracks:[track]};
const fence=obj=>'```dotty-film\n'+JSON.stringify(obj)+'\n```';
test('strict bounded keyframes interpolate locally',()=>{
 const data=parse(fence(scene),'film').item;
 assert.equal(valid(data),true);
 assert.deepEqual(point(track.keys,1),[20,50]);
 assert.deepEqual(point(track.keys,4),[60,40]);
 assert.equal(parse(fence(scene),'visual'),null);
});
test('invalid time, paths, URLs, scripts, excessive work and unsupported tracks fail closed',()=>{
 for(const change of [{duration:21},{v:2},{path:'../a'},{tracks:Array(5).fill(track)},{tracks:[]},{command:'run'}])
  assert.equal(valid({...scene,...change}),false);
 for(const change of [{shape:'script'},{src:'https://example.com'},{label:'<b>'},{keys:[[0,0,0],[0,1,1],[4,2,2]]},
     {keys:[[0,1,1],[4,102,0]]},{keys:[[0,1,1],[4,NaN,2]]},{keys:Array(25).fill([0,1,1])}])
  assert.equal(valid({...scene,tracks:[{...track,...change}]}),false);
 assert.equal(parse(fence(scene)+'\n'+fence(scene),'film'),null);
});
