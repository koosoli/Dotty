'use strict';
const reference=require('./geometry-reference.cjs');
const {BASE_WIDTH,BASE_HEIGHT,LEGACY_FOOTER,hopOffset}=reference;
let native;
function blood(){
 if(native===undefined){try{const e=require('./core.cjs').loadCore();native=['dotty_footprint_axis','dotty_window_width','dotty_window_height','dotty_max_panel_height'].every(k=>typeof e[k]==='function')?e:null;}catch{native=null;}}
 return native;
}
const bounded=n=>Number.isSafeInteger(n)&&n>=0&&n<=1000000;
const supportedSize=n=>bounded(n)&&n<=10000;
function footprint(size){const e=blood();if(!e||!supportedSize(size))return reference.footprint(size);return{width:e.dotty_footprint_axis(size,BASE_WIDTH),height:e.dotty_footprint_axis(size,BASE_HEIGHT)};}
function windowDimensions(panel,size,panelDimensions,work){const e=blood();if(!e||!supportedSize(size)||!bounded(work.width)||!bounded(work.height)||!(panel==='none'||Array.isArray(panelDimensions)&&panelDimensions.length>=2&&panelDimensions.slice(0,2).every(bounded)))return reference.windowDimensions(panel,size,panelDimensions,work);const a=footprint(size),open=panel==='none'?0:1;return{width:e.dotty_window_width(a.width,open?panelDimensions[0]:0,work.width,open),height:e.dotty_window_height(a.height,open?panelDimensions[1]:0,work.height,open)};}
function maxPanelHeight(size,workHeight){const e=blood();return !e||!supportedSize(size)||!bounded(workHeight)?reference.maxPanelHeight(size,workHeight):e.dotty_max_panel_height(footprint(size).height,workHeight);}
function dragBounds(before,dimensions,delta,work){const e=blood();const values=[before.x,before.y,before.width,before.height,dimensions.width,dimensions.height,work.x,work.y,work.width,work.height];if(!e||!values.every(n=>Number.isSafeInteger(n)&&Math.abs(n)<=1000000)||![delta.x,delta.y].every(n=>Number.isFinite(n)&&Math.abs(n)<=1000000))return reference.dragBounds(before,dimensions,delta,work);const width=Math.min(dimensions.width,work.width),height=Math.min(dimensions.height,work.height);return{width,height,x:e.dotty_clamp(before.x+before.width+Math.round(delta.x)-width,work.x,work.x+work.width-width),y:e.dotty_clamp(before.y+before.height+Math.round(delta.y)-height,work.y,work.y+work.height-height)};}
module.exports={BASE_WIDTH,BASE_HEIGHT,LEGACY_FOOTER,footprint,windowDimensions,maxPanelHeight,hopOffset,dragBounds};
