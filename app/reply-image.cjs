'use strict';
const {personalDotId}=require('./dot-bridge.cjs');
function pixels(idFromUrl,expected,id){
  if(!expected||idFromUrl(location.href)!==expected||!id)return null;
  const visible=el=>!!el.getClientRects().length&&!el.closest('aside,nav,[hidden],[aria-hidden=true],[role=dialog]')&&
    getComputedStyle(el).visibility==='visible'&&Number(getComputedStyle(el).opacity)>0;
  const roots=[...document.querySelectorAll('main.thread-pane')].filter(visible);
  if(roots.length!==1)return null;
  const rows=[...roots[0].querySelectorAll('article.message-row[data-message-id]')].filter(visible);
  const row=rows.at(-1);
  if(!row||row.classList.contains('self')||row.getAttribute('data-message-id')!==id)return null;
  const images=[...row.querySelectorAll('.message-text img')].filter(img=>visible(img)&&
    img.complete&&img.naturalWidth>=96&&img.naturalHeight>=96&&img.clientWidth>=64&&img.clientHeight>=64);
  if(images.length!==1)return null;
  const img=images[0],w=img.naturalWidth,h=img.naturalHeight;
  if(w*h>12000000||Math.max(w,h)>8192)return null;
  const canvas=document.createElement('canvas'),scale=Math.min(1,1280/Math.max(w,h));
  canvas.width=Math.round(w*scale);canvas.height=Math.round(h*scale);
  try{
    canvas.getContext('2d').drawImage(img,0,0,canvas.width,canvas.height);
    const url=canvas.toDataURL('image/png');
    return url.length<=8000000?url:null;
  }catch{return null;} // Respect cross-origin canvas restrictions.
}
function script(url,id){
  return '('+pixels.toString()+')('+personalDotId.toString()+','+JSON.stringify(personalDotId(url))+','+JSON.stringify(id)+')';
}
module.exports={script};
