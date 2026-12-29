'use strict';
const reference=require('./bubble-size-reference.cjs');
let native;
function blood(){if(native===undefined){try{const e=require('./core.cjs').loadCore();native=['dotty_bubble_width','dotty_bubble_columns','dotty_bubble_lines','dotty_bubble_height','dotty_fitted_bubble'].every(k=>typeof e[k]==='function')?e:null;}catch{native=null;}}return native;}
function bubbleSize(panel,text,hasImage=false){
 const e=blood();if(!e)return reference.bubbleSize(panel,text,hasImage);
 const value=typeof text==='string'?text.trim().slice(0,12000):'',peek=panel==='peek'?1:0;
 const width=e.dotty_bubble_width(peek,Array.from(value).length),columns=e.dotty_bubble_columns(width);
 const lines=value.split(/\r?\n/).reduce((n,line)=>n+e.dotty_bubble_lines(Array.from(line).length,columns),0);
 return[width,e.dotty_bubble_height(peek,lines,hasImage?1:0)];
}
function fittedHeight(panel,current,viewport,content,screenLimit){
 const e=blood();if(!e||![current,viewport,content,screenLimit].every(n=>Number.isFinite(n)&&Math.abs(n)<=1000000))return reference.fittedHeight(panel,current,viewport,content,screenLimit);
 return e.dotty_fitted_bubble(panel==='peek'?1:0,current,viewport,content,screenLimit);
}
module.exports={bubbleSize,fittedHeight};
