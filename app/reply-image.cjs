'use strict';
const {personalDotId,replyImageCandidate}=require('./dot-bridge.cjs');
function pixels(idFromUrl,candidate,expected,id,rectOnly=false){
  if(!expected||idFromUrl(location.href)!==expected||!id)return null;
  const visible=el=>!!el.getClientRects().length&&!el.closest('aside,nav,[hidden],[aria-hidden=true],[role=dialog]')&&
    getComputedStyle(el).visibility==='visible'&&Number(getComputedStyle(el).opacity)>0;
  const roots=[...document.querySelectorAll('main.thread-pane')].filter(visible);
  if(roots.length!==1)return null;
  const rows=[...roots[0].querySelectorAll('article.message-row[data-message-id]')].filter(visible);
  const row=rows.at(-1);
  if(!row||row.classList.contains('self')||row.getAttribute('data-message-id')!==id)return null;
  const img=candidate(row);
  if(!img)return null;
  const w=img.naturalWidth,h=img.naturalHeight;
  if(rectOnly){
    const r=img.getBoundingClientRect();
    const x=Math.ceil(r.x),y=Math.ceil(r.y),width=Math.floor(r.right)-x,height=Math.floor(r.bottom)-y;
    if(x<0||y<0||width<32||height<32||x+width>innerWidth||y+height>innerHeight||width*height>2000000)return null;
    // Confirm the exact visible image, not other content or an overlay.
    for(const [px,py] of [[x+2,y+2],[x+width-2,y+2],[x+width-2,y+height-2],[x+2,y+height-2],[x+width/2,y+height/2]]){
      if(document.elementFromPoint(px,py)!==img)return null;
    }
    return {x,y,width,height};
  }
  const canvas=document.createElement('canvas'),scale=Math.min(1,1280/Math.max(w,h));
  canvas.width=Math.round(w*scale);canvas.height=Math.round(h*scale);
  try{
    canvas.getContext('2d').drawImage(img,0,0,canvas.width,canvas.height);
    const url=canvas.toDataURL('image/png');
    return url.length<=8000000?url:null;
  }catch{return null;} // Respect cross-origin canvas restrictions.
}
function script(url,id,rectOnly=false){
  return '('+pixels.toString()+')('+personalDotId.toString()+','+replyImageCandidate.toString()+','+JSON.stringify(personalDotId(url))+','+JSON.stringify(id)+','+JSON.stringify(rectOnly===true)+')';
}
module.exports={script};
