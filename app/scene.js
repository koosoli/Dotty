'use strict';
// Orthographic camera. Use analytic intersections so overlapping solids occlude correctly.
const dottyScene=(()=>{
  const colors=[[133,105,239],[20,177,161],[249,139,62],[223,88,142]];
  function hit(shape,x,y,z,r,[a,b,c]){
    const radius=r*r;
    if(shape==='sphere'){
      const t=x*a+y*b+z*c;
      const d=t*t+radius-x*x-y*y-z*z;
      return d<0?Infinity:-t-Math.sqrt(d);
    }
    let near=-Infinity,far=Infinity;
    if(shape==='cylinder'){
      const k=a*a+c*c,t=x*a+z*c,d=t*t-k*(x*x+z*z-radius);
      if(d<0)return Infinity;
      near=(-t-Math.sqrt(d))/k;
      far=(-t+Math.sqrt(d))/k;
    }
    for(let axis=0;axis<3;axis++){
      if(shape==='cylinder'&&axis!==1)continue;
      const pos=axis===0?x:axis===1?y:z,dir=axis===0?a:axis===1?b:c;
      if(Math.abs(dir)<1e-8){if(Math.abs(pos)>r)return Infinity;continue;}
      const center=-pos/dir,half=r/Math.abs(dir);
      near=Math.max(near,center-half);far=Math.min(far,center+half);
    }
    return near<=far?near:Infinity;
  }
  function draw(canvas,objects,yaw,pitch,raster=null){
    const ctx=canvas.getContext('2d'),w=canvas.width,h=canvas.height;
    const frame=ctx.createImageData(w,h),pixels=frame.data;
    const s=Math.sin(yaw),c=Math.cos(yaw),u=Math.sin(pitch),v=Math.cos(pitch);
    const dir=[-s*v,-u,-c*v];
    const extent=Math.max(...objects.map(o=>Math.hypot(...o.at)+o.size*0.87));
    const scale=2.12*extent/h;
    if(ArrayBuffer.isView(raster)&&raster.BYTES_PER_ELEMENT===1&&raster.length===pixels.length){
      pixels.set(raster);
    }else{
    for(let j=0;j<h;j++)for(let i=0;i<w;i++){
      const right=(i-w/2)*scale,up=(h/2-j)*scale;
      const x=right*c-up*s*u,y=up*v,z=-right*s-up*c*u;
      let best=Infinity,index=-1;
      for(let n=0;n<objects.length;n++){
        const o=objects[n],p=o.at;
        const t=hit(o.shape,x-p[0],y-p[1],z-p[2],o.size/2,dir);
        if(t<best){best=t;index=n;}
      }
      if(index<0)continue;
      const o=objects[index],p=o.at,r=o.size/2;
      let nx=(x+best*dir[0]-p[0])/r,ny=(y+best*dir[1]-p[1])/r,nz=(z+best*dir[2]-p[2])/r;
      if(o.shape==='cube'){
        nx=Math.abs(nx)>.99999?Math.sign(nx):0;
        ny=Math.abs(ny)>.99999?Math.sign(ny):0;
        nz=Math.abs(nz)>.99999?Math.sign(nz):0;
      }else if(o.shape==='cylinder'){
        if(Math.abs(ny)>.99999){nx=nz=0;}else ny=0;
      }
      const light=.65+.36*(-.42*nx+.8*ny+.41*nz)-.15*(nx*dir[0]+ny*dir[1]+nz*dir[2]);
      const at=(j*w+i)*4;
      for(let channel=0;channel<3;channel++)pixels[at+channel]=colors[index][channel]*light;
      pixels[at+3]=255;
    }
    // Opaque background keeps the axis key legible across themes.
    for(let i=0;i<pixels.length;i+=4)if(!pixels[i+3]){
      pixels[i]=25;pixels[i+1]=23;pixels[i+2]=43;pixels[i+3]=255;
    }
    }
    ctx.putImageData(frame,0,0);
    ctx.font='bold 13px sans-serif';
    for(const [label,dx,dy,color] of [['X',c,s*u,'#ff9999'],['Y',0,-v,'#92eed4'],['Z',-s,c*u,'#b0caff']]){
      ctx.strokeStyle=ctx.fillStyle=color;ctx.beginPath();ctx.moveTo(36,36);
      ctx.lineTo(36+20*dx,36+20*dy);ctx.stroke();ctx.fillText(label,32+27*dx,40+27*dy);
    }
  }
  return function mount(figure,item,de){
    const make=name=>document.createElement(name);
    const toggle=make('button'),host=make('section');
    toggle.type='button';toggle.className='text-btn';figure.append(toggle,host);
    let generation=0;
    function close(){
      generation++;
      host.replaceChildren();toggle.setAttribute('aria-expanded','false');
      toggle.textContent=de?'3D öffnen':'Open 3D';
    }
    close();
    toggle.onclick=()=>{
      if(host.childElementCount){close();return;}
      const canvas=make('canvas'),controls=make('div');
      canvas.width=360;canvas.height=200;canvas.setAttribute('role','img');
      canvas.setAttribute('aria-label',item.title);
      let yaw=.6,pitch=.35,pending=false,painting=false,frames=0;
      const epoch=++generation;
      // Coalesce rapid orbit requests and ignore obsolete async results when
      // the scene closes or the reply is replaced. No second call in flight.
      const paint=async()=>{
        pending=true;
        if(painting)return;
        painting=true;
        try{
          while(pending&&epoch===generation&&canvas.isConnected){
            pending=false;
            const y=yaw,p=pitch;
            let raster=null;
            try{
              if(typeof window.dotty?.sceneRaster==='function'){
                const objects=item.objects.map(({shape,at,size})=>({shape,at,size}));
                raster=await window.dotty.sceneRaster(objects,y,p);
              }
            }catch{}
            if(epoch!==generation||!canvas.isConnected)break;
            if(pending)continue;
            const native=ArrayBuffer.isView(raster)&&raster.BYTES_PER_ELEMENT===1&&raster.length===360*200*4;
            draw(canvas,item.objects,y,p,native?raster:null);
            canvas.dataset.sceneEngine=native?'blood':'js';
            canvas.dataset.sceneFrame=String(++frames);
          }
        }catch{
          if(epoch===generation&&canvas.isConnected){host.textContent=de?'3D nicht verf\u00fcgbar':'3D unavailable';}
        }finally{painting=false;}
      };
      toggle.textContent=de?'3D schließen':'Close 3D';toggle.setAttribute('aria-expanded','true');
      host.className='scene-preview';host.append(canvas,controls);
      for(const [symbol,label,dx,dy] of [
        ['←',de?'Links':'Left',-1,0],['→',de?'Rechts':'Right',1,0],
        ['↑',de?'Oben':'Up',0,1],['↓',de?'Unten':'Down',0,-1],['↺',de?'Zurücksetzen':'Reset',0,0]]){
        const button=make('button');button.type='button';button.textContent=symbol;
        button.title=label;button.setAttribute('aria-label',label);
        button.onclick=()=>{
          if(!dx&&!dy){yaw=.6;pitch=.35;}
          else{yaw+=dx*Math.PI/8;pitch=Math.max(-1.35,Math.min(1.35,pitch+dy*.25));}
          paint();
        };
        controls.append(button);
      }
      item.objects.forEach((o,i)=>{
        const row=make('div'),mark=make('span');
        mark.textContent='● ';mark.style.color='rgb('+colors[i].join(',')+')';
        row.append(mark,o.label);host.append(row);
      });
      paint();
    };
  };
})();
