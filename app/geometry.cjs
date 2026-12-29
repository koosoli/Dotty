'use strict';
const BASE_WIDTH=144,BASE_HEIGHT=193,LEGACY_FOOTER=106;
function footprint(size){return{width:Math.round(BASE_WIDTH*size/100),height:Math.round(BASE_HEIGHT*size/100)};}
function windowDimensions(panel,size,panelDimensions,work){
 const avatar=footprint(size);
 if(panel==='none')return{width:Math.min(work.width,avatar.width),height:Math.min(work.height,avatar.height)};
 return{width:Math.min(work.width,Math.max(panelDimensions[0],avatar.width)),height:Math.min(work.height,Math.max(avatar.height,panelDimensions[1]-LEGACY_FOOTER+avatar.height))};
}
function maxPanelHeight(size,workHeight){return Math.floor(workHeight-footprint(size).height+LEGACY_FOOTER);}
// Only animate the displaced footer of an expanding speech bubble. The host
// window is already clamped; the previous anchor remains inside its new bounds.
function hopOffset(before,after){
 const dx=before.x+before.width-after.x-after.width,dy=before.y+before.height-after.y-after.height;
 if(!Number.isFinite(dx)||!Number.isFinite(dy)||Math.abs(dx)+Math.abs(dy)<4)return null;
 const limit=(v,space)=>Math.max(-Math.max(0,space),Math.min(0,v));
 const x=limit(dx,after.width-before.width),y=limit(dy,after.height-before.height);
 return{x,y};
}
// Cursor-selected work area, not current top-left: allow crossing monitor seams.
function dragBounds(before,dimensions,delta,work){
 const width=Math.min(dimensions.width,work.width),height=Math.min(dimensions.height,work.height);
 const axis=(v,lo,hi)=>Math.max(lo,Math.min(hi,v));
 return{width,height,x:axis(before.x+before.width+Math.round(delta.x)-width,work.x,work.x+work.width-width),y:axis(before.y+before.height+Math.round(delta.y)-height,work.y,work.y+work.height-height)};
}
module.exports={BASE_WIDTH,BASE_HEIGHT,LEGACY_FOOTER,footprint,windowDimensions,maxPanelHeight,hopOffset,dragBounds};
