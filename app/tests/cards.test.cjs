'use strict';
const {test}=require('node:test'),assert=require('node:assert/strict');
const {visual,calculate}=require('../protocol.js');
const wrap=props=>'```dotty-visual\n'+JSON.stringify({v:1,title:'Test',...props})+'\n```';
test('strict typed cards with bounded counts and values',()=>{
 for(const card of [
   {type:'checklist',items:['A']},{type:'quiz',options:['A','B'],answer:1},
   {type:'poll',options:['A','B']},{type:'table',columns:['A'],rows:[[0]]},
   {type:'calculator',a:1,b:2,op:'+'}
 ]){
   assert.equal(visual(wrap(card)).item.type,card.type);
   assert.equal(visual(wrap({...card,action:'submit'})),null);
 }
 for(const card of [
   {type:'checklist',items:Array(13).fill('A')},{type:'quiz',options:['A','B'],answer:2},
   {type:'poll',options:['A','A']},{type:'table',columns:['A'],rows:[[0,1]]},
   {type:'calculator',a:1,b:2,op:'eval'},{type:'poll',options:['<script>','OK']}
 ])assert.equal(visual(wrap(card)),null);
});
test('four fixed operations reject invalid and unbounded inputs',()=>{
 for(const [op,value] of [['+',9],['-',3],['*',18],['/',2]])assert.equal(calculate(op,6,3),value);
 for(const args of [['/',1,0],['+',NaN,2],['*',1e10,0],['eval',1,1]])assert.equal(calculate(...args),null);
});
