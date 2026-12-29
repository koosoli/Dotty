'use strict';
// One local timeline. Each key is [seconds, horizontal percent, vertical percent].
const dottyFilm=(()=>{
  function valid(scene){
    const label=(v,n)=>typeof v==='string'&&v.trim()&&v.length<=n&&!/[\x00-\x1f<>\u202a-\u202e\u2066-\u2069]/u.test(v);
    const fields=(v,s)=>!!v&&typeof v==='object'&&Object.keys(v).sort().join()===s;
    if(!fields(scene,'duration,title,tracks,v')||scene.v!==1||!label(scene.title,64)||
      !Number.isFinite(scene.duration)||scene.duration<1||scene.duration>20||
      !Array.isArray(scene.tracks)||!scene.tracks.length||scene.tracks.length>4)return false;
    return scene.tracks.every(track=>{
      if(!fields(track,'keys,label,shape')||!label(track.label,20)||!['circle','square','triangle'].includes(track.shape)||
        !Array.isArray(track.keys)||track.keys.length<2||track.keys.length>24)return false;
      let prior=-1;
      for(const key of track.keys){
        if(!Array.isArray(key)||key.length!==3||!key.every(Number.isFinite))return false;
        const [t,x,y]=key;
        if(t<=prior||t>scene.duration||x<0||x>100||y<0||y>100)return false;
        prior=t;
      }
      return track.keys[0][0]===0&&prior===scene.duration;
    });
  }
  function point(keys,t){
    const i=keys.findIndex(k=>k[0]>=t);
    if(i<=0)return keys[i===0?0:keys.length-1].slice(1);
    const [a,x,y]=keys[i-1],[b,u,v]=keys[i];
    return [x+(u-x)*(t-a)/(b-a),y+(v-y)*(t-a)/(b-a)];
  }
  function render(el,block,de){
    const scene=block.item;
    const make=tag=>document.createElement(tag);
    const figure=make('figure'),caption=make('figcaption'),canvas=make('canvas');
    figure.className='dotty-card local-film';caption.textContent=scene.title;
    canvas.width=560;canvas.height=300;
    const ctx=canvas.getContext('2d');
    if(!ctx)return false;
    const row=make('div'),btn=make('button'),slider=make('input'),time=make('output');
    btn.type='button';slider.type='range';slider.min='0';slider.max=String(scene.duration);slider.step='0.01';
    slider.setAttribute('aria-label',de?'Zeit in Sekunden':'Time in seconds');
    row.append(btn,slider,time);figure.append(caption,canvas,row);
    let t=0,frame=0,origin=0,last=-1;
    const play=de?'Start':'Play';
    btn.textContent=play;
    function draw(){
      ctx.fillStyle='#201932';ctx.fillRect(0,0,560,300);
      ctx.lineWidth=2;ctx.font='20px system-ui';ctx.textAlign='center';
      const labels=[];
      scene.tracks.forEach(({keys,shape,label},index)=>{
        const color=['#d2b3ff','#89e6cc','#ffd28f','#ff9bbe'][index];
        const [x,y]=point(keys,t),cx=24+5.12*x,cy=42+2.34*y;
        ctx.strokeStyle=color;ctx.globalAlpha=.38;ctx.beginPath();
        for(const [,u,v] of keys)ctx.lineTo(24+5.12*u,42+2.34*v);
        ctx.stroke();ctx.globalAlpha=1;ctx.fillStyle=color;ctx.beginPath();
        if(shape==='circle')ctx.arc(cx,cy,13,0,Math.PI*2);
        else if(shape==='square')ctx.rect(cx-12,cy-12,24,24);
        else{ctx.moveTo(cx,cy-14);ctx.lineTo(cx+14,cy+12);ctx.lineTo(cx-14,cy+12);}
        ctx.fill();ctx.fillText(label,Math.min(468,Math.max(92,cx)),cy-19,180);
        labels.push(label+' '+Math.round(x)+'%, '+Math.round(y)+'%');
      });
      canvas.setAttribute('aria-label',labels.join(' · '));
      slider.value=String(t);time.textContent=t.toFixed(1)+' s';
    }
    function pause(){cancelAnimationFrame(frame);frame=0;btn.textContent=play;}
    function tick(now){
      if(document.hidden||!figure.isConnected||!figure.getClientRects().length){pause();return;}
      if(now-last>=40){
        t=Math.min(scene.duration,Math.max(0,(now-origin)/1000));last=now;draw();
        if(t>=scene.duration){pause();return;}
      }
      frame=requestAnimationFrame(tick);
    }
    btn.onclick=()=>{
      if(frame){pause();return;}
      if(t>=scene.duration)t=0;
      origin=performance.now()-t*1000;btn.textContent='Pause';frame=requestAnimationFrame(tick);
    };
    slider.oninput=()=>{pause();t=slider.valueAsNumber;draw();};
    el.replaceChildren(block.before,figure,block.after);draw();
    return true;
  }
  return {valid,point,render};
})();
if(typeof module!=='undefined')module.exports=dottyFilm;
