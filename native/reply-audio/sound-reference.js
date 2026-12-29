'use strict';
// Original non-musical notification effects. No samples, services or music.
// Flat, soft transients, low pitch and bounded level keep them unobtrusive.
(function(root){
 const presets={pop:{duration:.095,from:420,to:190},bubble:{duration:.135,from:245,to:335},tap:{duration:.067,from:265,to:190}};
 function samples(style='pop',sampleRate=24000){
  const key=Object.hasOwn(presets,style)?style:'pop',p=presets[key],n=Math.round(p.duration*sampleRate),out=new Float32Array(n);let phase=0,seed=7331,filtered=0;
  for(let i=0;i<n;i++){const t=i/sampleRate,u=t/p.duration,attack=Math.min(1,t/.008),tail=Math.pow(1-u,3),env=attack*tail,frequency=p.from+(p.to-p.from)*(1-Math.exp(-4*u));phase+=2*Math.PI*frequency/sampleRate;seed=(Math.imul(seed,1664525)+1013904223)|0;filtered=filtered*.8+((seed>>>0)/2147483648-1)*.2;
   let signal=Math.sin(phase);if(key==='pop')signal=.85*signal+.15*Math.sin(phase*.5);else if(key==='bubble')signal=.9*signal+.1*Math.sin(phase*1.65);else signal=.7*signal+.3*filtered;
   out[i]=signal*env*.24;
  }return out;
 }
 const api={presets,samples};if(typeof module!=='undefined'&&module.exports)module.exports=api;else root.DottySoundPresets=api;
})(typeof window!=='undefined'?window:globalThis);
