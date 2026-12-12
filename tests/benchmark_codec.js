const S=require('../docs/codec.js'),assert=require('node:assert/strict');
let seed=123456789;function rnd(){seed=(Math.imul(seed,1664525)+1013904223)>>>0;return seed/4294967296*2-1;}
const sr=16000,len=sr*3,signals={
 harmonic:i=>.34*Math.sin(i*2*Math.PI*221/sr)+.16*Math.sin(i*2*Math.PI*443/sr)+.09*Math.sin(i*2*Math.PI*883/sr),
 sweep:i=>.4*Math.sin(2*Math.PI*(180*i/sr+1000*(i/sr)**2/6)),
 polyphonic:i=>[196,261.6,329.6,392,523,659,784,1046,1568].reduce((a,f,j)=>a+.05*Math.sin(i*2*Math.PI*f/sr+j*.4),0),
 percussion:i=>{let t=(i/sr)%0.25;return .5*Math.exp(-t*38)*rnd()+.3*Math.exp(-t*22)*Math.sin(i*2*Math.PI*95/sr);},
 speechlike:i=>{let t=i/sr,env=Math.max(0,Math.sin(t*2*Math.PI*3));return env*(.3*Math.sin(t*2*Math.PI*133)+.12*Math.sin(t*2*Math.PI*665)+.07*Math.sin(t*2*Math.PI*1463))+.025*rnd();},
 noise:i=>.16*rnd()
};
function snr(ref,y){let a=0,b=0;for(let i=0;i<ref.length;i++){a+=ref[i]*ref[i];b+=(ref[i]-y[i])**2;}return 10*Math.log10(a/(b||1));}
for(const [key,q] of Object.entries(S.Q)){if(q.codec!==3)continue;let sum=0;for(const [name,fn] of Object.entries(signals)){let input=Float32Array.from({length:len},(_,i)=>fn(i)),pcm=S.resample([input],sr,q.rate),old=S.mdctEncode(pcm,q.k),neu=S.compactEncode(pcm,q.k),a=snr(pcm,S.mdctDecode(old,pcm.length,q.k)),b=snr(pcm,S.compactDecode(neu,pcm.length,q.k));assert(neu.length<old.length);sum+=b-a;console.log(key,name,'bytes',old.length,neu.length,'SNR',a.toFixed(3),b.toFixed(3),'delta',(b-a).toFixed(3));}console.log('MEAN',key,(sum/Object.keys(signals).length).toFixed(3));assert(sum>0,'average SNR did not improve');}
console.log('PASS compact codec benchmark: smaller payload and higher mean SNR on synthetic fixture set');
