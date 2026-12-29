'use strict';
// Estimate readable line count from the text only. The renderer still wraps,
// handles long words, and scrolls long messages. Buckets avoid resizing on
// every streaming character. All dimensions include the legacy footer.
function bubbleSize(panel,text,hasImage=false){
 const value=typeof text==='string'?text.trim().slice(0,12000):'';
 const len=Array.from(value).length,peek=panel==='peek';
 const width=peek?(len<75?290:len<200?338:len<500?370:410):(len<75?350:len<200?380:len<500?410:455);
 const columns=Math.max(16,Math.floor((width-48)/7.6));
 const lines=value.split(/\r?\n/).reduce((n,line)=>n+Math.max(1,Math.ceil(Array.from(line).length/columns)),0);
 const estimate=(peek?188:260)+lines*22;
 const height=Math.min(peek?480:745,Math.max(peek?215:330,Math.ceil(estimate/22)*22));
 return[width,hasImage?Math.min(peek?640:850,height+168):height];
}
module.exports={bubbleSize};
function fittedHeight(panel,current,viewport,content,screenLimit){
 if(![current,viewport,content,screenLimit].every(Number.isFinite)||viewport<12||content<0)return current;
 const min=panel==='peek'?215:320,max=Math.max(min,Math.min(panel==='peek'?620:800,Math.floor(screenLimit)));
 const delta=content+8-viewport;
 if(Math.abs(delta)<12)return current;
 return Math.max(min,Math.min(max,Math.ceil((current+delta)/8)*8));
}
module.exports.fittedHeight=fittedHeight;
