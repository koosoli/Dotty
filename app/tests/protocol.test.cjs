'use strict';
const test=require('node:test'),assert=require('node:assert/strict');
const {visual,render}=require('../protocol.js');
const card=over=>'note\n```dotty-visual\n'+JSON.stringify({v:1,type:'bar',title:'Hours',bars:[['A',4],['B',8]],...over})+'\n```\nend';
test('single bounded chart, preserves surrounding text',()=>{
 const result=visual(card());
 assert.equal(result.before,'note');assert.equal(result.after,'end');assert.equal(result.item.bars.length,2);
});
test('no code, extra keys, excess work, nested input or malformed fences',()=>{
 for(const raw of [card()+card(),card({command:'test'}),card({v:2}),card({type:'html'}),card({title:'<img>'}),
  card({bars:Array(13).fill(['a',1])}),card({bars:[['a',-1]]}),card({bars:[['a',1e10]]}),
  card({bars:[['a',[3]]]}),card().replace('dotty-visual','json'),'a'.repeat(12001)]){
    const el={};assert.equal(visual(raw),null);render(el,raw);assert.equal(el.textContent,raw);
 }
});

const scenes=objects=>'```dotty-visual\n'+JSON.stringify({v:1,type:'scene3d',title:'Demo',objects})+'\n```';
const solid={shape:'cube',at:[0,0,0],label:'Box',size:2};
test('bounded scenes and both optional presets are valid',()=>{
 const {presets,englishPresets}=require('../presets.cjs');
 for(const p of [presets,englishPresets])assert.equal(visual(p.scene3d.text).item.objects.length,3);
 assert.ok(visual(scenes(Array(4).fill(solid))));
 assert.match(require('../outputs.cjs').documentText(scenes([solid])),/Box/);
});
test('reject scene overflow, malformed geometry and active content as plain text',()=>{
 for(const objects of [[],Array(5).fill(solid),[null],...[{shape:'mesh'},{size:0},{size:3.1},{at:[1,2]},
   {at:[0,0,4]},{at:[0,null,1]},{size:'1'},{label:'<svg>'},{label:'x'.repeat(25)},
   {url:'https://example.org'},{script:'run()'}].map(extra=>[{...solid,...extra}])]){
   const raw=scenes(objects),el={};assert.equal(visual(raw),null);render(el,raw);assert.equal(el.textContent,raw);
 }
});
