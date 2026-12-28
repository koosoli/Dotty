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
