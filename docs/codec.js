/* SPDX-License-Identifier: GPL-3.0-only */
const SENPAI=(()=>{
const N=240, CAP=480*1024, MAX=128, HEAD=32, ENTRY=96, BITMAP=540;
const LEGACY={tiny:{label:'Tiny',rate:6000,k:6,codec:1},balanced:{label:'Balanced',rate:8000,k:10,codec:1},music:{label:'Music',rate:12000,k:16,codec:1},clear:{label:'Clear',rate:16000,k:0,codec:2},high:{label:'High',rate:22050,k:0,codec:2}};
const Q=Object.fromEntries(Object.entries(LEGACY).map(([k,v])=>[k,{...v,codec:v.codec===1?3:2}]));Q.natural={label:'Natural',rate:8000,k:0,codec:4};Q.balanced={label:'Balanced',rate:8000,k:19,codec:5};
Q.smart={label:'Smart VBR',rate:12000,k:12,codec:6};Q.smartplus={label:'Smart VBR+',rate:12000,k:16,codec:6};
const ENGINE_REV='2026-12-rice-vbr-3';
const RATES=[6000,8000,10000,12000,16000,22050];
function supported(codec,rate,k){return codec===1?Object.values(LEGACY).some(q=>q.codec===1&&q.rate===rate&&q.k===k):RATES.includes(rate)&&((codec===2||codec===4)?k===0:rate<=12000&&(codec===3?[6,10,16].includes(k):codec===5?[15,19,23].includes(k):codec===6&&[8,10,12,14,16,18,20,24,28].includes(k)));}
function profile(key){const q=typeof key==='string'?Q[key]:key;if(!q||!supported(q.codec,q.rate,q.k)||q.codec===1)throw Error('Invalid quality');const cutoff=Number(q.cutoff||0),mix=q.mix||'mono',gain=Number(q.gain??0);if(!Number.isFinite(cutoff)||cutoff<0||cutoff>q.rate/2||!['mono','left','right'].includes(mix)||![-6,-3,0,3,6].includes(gain))throw Error('Invalid audio settings');return {codec:q.codec,rate:q.rate,k:q.k,cutoff,mix,gain};}
const steps=[7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767],idx=[-1,-1,-1,-1,2,4,6,8];
const clamp=(v,a,b)=>Math.max(a,Math.min(b,v)),trunc=Math.trunc;
const G=Int32Array.from({length:256},(_,i)=>Math.round(2**(i/16))),C=Int16Array.from({length:8*N},(_,i)=>Math.round(32767*Math.cos(2*Math.PI*i/(8*N)))),W=Int16Array.from({length:2*N},(_,i)=>Math.round(32767*Math.sin(Math.PI*(i+.5)/(2*N))));
let M;
function matrix(){if(M)return M;M=new Float32Array(N*2*N);for(let k=0;k<N;k++)for(let i=0;i<2*N;i++)M[k*2*N+i]=C[((2*i+1+N)*(2*k+1))%(8*N)]/32767;return M;}
function groups(k){return k===16?[10,6]:[k];}
const widths=[0,8,15,22,28,33,38,43,48,53,58];
function compactStride(k){return Math.ceil((8+5*k+groups(k).reduce((s,g)=>s+widths[g],0))/8);}
function bytesFor(samples,q){return q.codec===1?(Math.ceil(samples/N)+1)*(1+Math.ceil(13*q.k/8)):q.codec===3?(Math.ceil(samples/N)+1)*compactStride(q.k):q.codec===5?Math.ceil((Math.ceil(samples/N)+1)/8)*(2+8*q.k):q.codec===6?vbrLimit(samples,q.k):Math.ceil(samples/256)*(q.codec===4?68:132);}
function info(duration,key){const q=profile(key),samples=Math.max(1,Math.round(duration*q.rate));return {...q,samples,bytes:bytesFor(samples,q)}}
function resample(channels,src,dst,cutoff=0,gain=0){const len=channels[0].length,out=new Int16Array(Math.max(1,Math.round(len*dst/src)));const ratio=src/dst,cut=Math.min(1,dst/src,cutoff?2*cutoff/src/.92:1)*.92,radius=Math.ceil(12/cut);const mono=new Float32Array(len);for(const c of channels)for(let i=0;i<len;i++)mono[i]+=c[i]/channels.length;
for(let i=0;i<out.length;i++){const t=i*ratio,b=Math.floor(t);let v=0,w=0;for(let j=b-radius+1;j<=b+radius;j++){if(j<0||j>=len)continue;const d=t-j;if(Math.abs(d)>=radius)continue;const s=d===0?cut:Math.sin(Math.PI*cut*d)/(Math.PI*d);const a=s*(.5+.5*Math.cos(Math.PI*d/radius));v+=mono[j]*a;w+=a;}out[i]=clamp(Math.round(32767*v/(w||1)*10**(gain/20)),-32768,32767);}return out;}
function mdctEncode(x,k,notify=()=>{}){const mat=matrix(),hops=Math.ceil(x.length/N),stride=1+Math.ceil(13*k/8),out=new Uint8Array((hops+1)*stride),window=new Float32Array(2*N),a=new Float32Array(N),chosen=new Int32Array(k),scores=new Float32Array(k);
for(let f=0;f<=hops;f++){for(let i=0;i<2*N;i++){const j=f*N-N+i;window[i]=(j>=0&&j<x.length?x[j]:0)*W[i]/32767;}scores.fill(-1);for(let z=0;z<N;z++){let s=0,o=z*2*N;for(let i=0;i<2*N;i++)s+=window[i]*mat[o+i];a[z]=s*2/N;const score=Math.abs(a[z])*Math.min(1.6,1+z/180);let m=0;for(let j=1;j<k;j++)if(scores[j]<scores[m])m=j;if(score>scores[m]){scores[m]=score;chosen[m]=z;}}
let max=1;for(const j of chosen)max=Math.max(max,Math.abs(a[j]));let g=clamp(Math.ceil(Math.log2(max)*16),0,255),o=f*stride;out[o++]=g;let bits=0,n=0;for(const j of chosen){const q=clamp(Math.round(15*Math.sqrt(Math.abs(a[j])/G[g])),0,15),v=j|(q<<8)|(a[j]<0?4096:0);bits|=v<<n;n+=13;while(n>=8){out[o++]=bits&255;bits>>>=8;n-=8;}}if(n)out[o]=bits&255;if(f%100===0)notify(f/(hops+1));}return out;}
function mdctDecode(data,samples,k){const stride=1+Math.ceil(13*k/8),out=new Int16Array(samples),acc=new Int32Array(2*N),prev=new Int32Array(N);for(let f=0;f<data.length/stride;f++){let o=f*stride,g=G[data[o++]],bits=0,n=0;acc.fill(0);for(let j=0;j<k;j++){while(n<13){bits|=data[o++]<<n;n+=8;}const c=bits&8191;bits>>>=13;n-=13;const ix=c&255,q=(c>>8)&15;let v=trunc(g*q*q/225);if(c&4096)v=-v;let ph=((1+N)*(2*ix+1))%(8*N),step=2*(2*ix+1);for(let i=0;i<2*N;i++){acc[i]+=(v*C[ph])>>15;ph+=step;if(ph>=8*N)ph-=8*N;}}
for(let i=0;i<N;i++){const a=Math.floor(acc[i]*W[i]/32768),b=Math.floor(acc[i+N]*W[i+N]/32768),at=(f-1)*N+i;if(f&&at<samples)out[at]=clamp(prev[i]+a,-32768,32767);prev[i]=b;}}return out;}

// Combinatorial number system: sorted, distinct frequency bins are represented
// by a rank. The decoder stores no entropy model and each frame is seekable.
// Quantizer search minimizes coefficient squared error, including the legacy
// frame among candidates; the perceptual score is not a listening-test claim.
const CH=Array.from({length:11},()=>Array(N+1).fill(0n));
for(let n=0;n<=N;n++){CH[0][n]=1n;for(let k=1;k<=10&&k<=n;k++)CH[k][n]=n===k?1n:CH[k][n-1]+CH[k-1][n-1];}
function rank(indices){return indices.reduce((s,n,j)=>s+CH[j+1][n],0n);}
function unrank(v,k){if(v>=CH[k][N])throw Error('Invalid combinatorial rank');const a=Array(k);let hi=N-1;for(let j=k;j>0;j--){let lo=j-1,r=hi;while(lo<r){let m=(lo+r+1)>>1;if(CH[j][m]<=v)lo=m;else r=m-1;}a[j-1]=lo;v-=CH[j][lo];hi=lo-1;}return a;}
function writeBits(out,base,bit,v,n){v=BigInt(v);for(let j=0;j<n;j++){if(v&1n)out[base+((bit+j)>>3)]|=1<<((bit+j)&7);v>>=1n;}return bit+n;}
function readBits(data,base,bit,n){let v=0n;for(let j=n-1;j>=0;j--)v=(v<<1n)|BigInt((data[base+((bit+j)>>3)]>>((bit+j)&7))&1);return v;}
function compactFrame(data,base,k){let bit=8,ids=[];for(const g of groups(k)){let v=readBits(data,base,bit,widths[g]);bit+=widths[g];let a=unrank(v,g);if(ids.length&&a[0]<=ids[ids.length-1])throw Error('Invalid coefficient order');ids.push(...a);}let codes=ids.map(ix=>{const q=Number(readBits(data,base,bit,5));bit+=5;return ix|(q<<8);});for(;bit<compactStride(k)*8;bit++)if(Number(readBits(data,base,bit,1)))throw Error('Invalid frame padding');return codes;}
function compactEncode(x,k,notify=()=>{}){
 const mat=matrix(),hops=Math.ceil(x.length/N),stride=compactStride(k),out=new Uint8Array((hops+1)*stride),window=new Float32Array(2*N),a=new Float32Array(N);
 for(let f=0;f<=hops;f++){
  for(let i=0;i<2*N;i++){const j=f*N-N+i;window[i]=(j>=0&&j<x.length?x[j]:0)*W[i]/32767;}
  for(let z=0;z<N;z++){let s=0,o=z*2*N;for(let i=0;i<2*N;i++)s+=window[i]*mat[o+i];a[z]=s*2/N;}
  const weighted=Array.from({length:N},(_,i)=>i).sort((i,j)=>Math.abs(a[j])*Math.min(1.6,1+j/180)-Math.abs(a[i])*Math.min(1.6,1+i/180)).slice(0,k);
  const energy=Array.from({length:N},(_,i)=>i).sort((i,j)=>Math.abs(a[j])-Math.abs(a[i])).slice(0,k);
  let best=-Infinity,bg=0,bc=[];
  function evaluate(ids,g,legacy){
   let score=0,codes=[];
   for(const j of ids){let x=Math.abs(a[j]),q=clamp(Math.round(15*Math.sqrt(x/G[g])),0,15);
    if(!legacy){let r=15*Math.sqrt(x/G[g]),lo=clamp(Math.floor(r),0,15),hi=clamp(lo+1,0,15);q=Math.abs(x-trunc(G[g]*lo*lo/225))<=Math.abs(x-trunc(G[g]*hi*hi/225))?lo:hi;}
    let v=trunc(G[g]*q*q/225);score+=2*x*v-v*v;codes.push(j|q<<8|(a[j]<0?4096:0));}
   if(score>best){best=score;bg=g;bc=codes;}
  }
  for(const ids of [weighted,energy]){let max=1;for(const j of ids)max=Math.max(max,Math.abs(a[j]));let g=clamp(Math.ceil(Math.log2(max)*16),0,255);evaluate(ids,g,true);for(let n=Math.max(0,g-16);n<=Math.min(255,g+12);n++)evaluate(ids,n,false);}
  bc.sort((a,b)=>(a&255)-(b&255));const base=f*stride;out[base]=bg;let bit=8,at=0;
  for(const g of groups(k)){bit=writeBits(out,base,bit,rank(bc.slice(at,at+g).map(c=>c&255)),widths[g]);at+=g;}
  for(const c of bc)bit=writeBits(out,base,bit,c>>>8,5);
  if(f%100===0)notify(f/(hops+1));
 }
 return out;
}
function compactDecode(data,samples,k){const stride=compactStride(k),oldStride=1+Math.ceil(13*k/8),old=new Uint8Array(data.length/stride*oldStride);for(let f=0;f<data.length/stride;f++){const at=f*stride,base=f*oldStride;old[base]=data[at];let bit=8;for(const c of compactFrame(data,at,k))bit=writeBits(old,base,bit,c,13);}return mdctDecode(old,samples,k);}


// Adaptive compact MDCT, codec 5. Each eight-frame packet has a fixed byte
// budget, but individual frames choose 6, 10 or 16 coefficients. Two bytes
// encode the allocation map. Exact DP maximizes weighted retained energy.
// Fixed packet offsets preserve O(1) random access and predictable storage.
const AK=[6,10,16],AS=[10,15,23];
function adaptivePacket(data,base,budget){
 const map=data[base]|data[base+1]<<8,frames=[];let at=base+2;
 for(let i=0;i<8;i++){const m=map>>(2*i)&3;if(m===3||at+AS[m]>base+2+8*budget)throw Error('Invalid adaptive allocation');frames.push({at,k:AK[m]});compactFrame(data,at,AK[m]);at+=AS[m];}
 for(;at<base+2+8*budget;at++)if(data[at])throw Error('Invalid adaptive padding');return frames;
}
function adaptiveEncode(x,budget,notify=()=>{}){
 const mat=matrix(),hops=Math.ceil(x.length/N),packets=Math.ceil((hops+1)/8),stride=2+8*budget,out=new Uint8Array(packets*stride),a=new Float64Array(N),win=new Float64Array(2*N);
 function candidate(k){
  // Mildly prioritize low/mid-band energy, not isolated high-frequency peaks.
  const ids=Array.from({length:N},(_,i)=>i).sort((i,j)=>Math.abs(a[j])/Math.sqrt(1+(j/145)**2)-Math.abs(a[i])/Math.sqrt(1+(i/145)**2)).slice(0,k).sort((i,j)=>i-j);
  let max=1;for(const i of ids)max=Math.max(max,Math.abs(a[i]));const center=clamp(Math.ceil(Math.log2(max)*16),0,255);let best=-Infinity,bg=0,codes=[];
  for(let g=Math.max(0,center-16);g<=Math.min(255,center+12);g++){let score=0,cs=[];for(const i of ids){const v=Math.abs(a[i]),r=15*Math.sqrt(v/G[g]),lo=clamp(Math.floor(r),0,15),hi=clamp(lo+1,0,15),l=trunc(G[g]*lo*lo/225),h=trunc(G[g]*hi*hi/225),q=Math.abs(v-l)<=Math.abs(v-h)?lo:hi,z=trunc(G[g]*q*q/225);score+=(2*v*z-z*z)/(1+(i/145)**2);cs.push(i|q<<8|(a[i]<0?4096:0));}if(score>best){best=score;bg=g;codes=cs;}}
  const frame=new Uint8Array(compactStride(k));frame[0]=bg;let bit=8,at=0;for(const g of groups(k)){bit=writeBits(frame,0,bit,rank(codes.slice(at,at+g).map(c=>c&255)),widths[g]);at+=g;}for(const c of codes)bit=writeBits(frame,0,bit,c>>>8,5);return {score:best,frame};
 }
 for(let p=0;p<packets;p++){let options=[];
  for(let i=0;i<8;i++){const f=p*8+i;for(let j=0;j<2*N;j++){const t=f*N-N+j;win[j]=(t>=0&&t<x.length?x[t]:0)*W[j]/32767;}for(let z=0;z<N;z++){let v=0,o=z*2*N;for(let j=0;j<2*N;j++)v+=win[j]*mat[o+j];a[z]=v*2/N;}options.push(AK.map(candidate));}
  const cap=8*budget;let dp=new Float64Array(cap+1).fill(-Infinity);dp[0]=0;let choices=[];
  for(let i=0;i<8;i++){let next=new Float64Array(cap+1).fill(-Infinity),pick=new Int8Array(cap+1).fill(-1);for(let j=0;j<=cap;j++)if(Number.isFinite(dp[j]))for(let m=0;m<3;m++){const end=j+AS[m];if(end>cap)continue;const score=dp[j]+options[i][m].score;if(score>next[end]){next[end]=score;pick[end]=m;}}dp=next;choices.push(pick);}
  let end=0;for(let j=1;j<=cap;j++)if(dp[j]>dp[end])end=j;let modes=[];for(let i=7;i>=0;i--){const m=choices[i][end];if(m<0)throw Error('Adaptive allocation failed');modes[i]=m;end-=AS[m];}
  const base=p*stride;let map=0,at=base+2;for(let i=0;i<8;i++){const m=modes[i];map|=m<<(2*i);out.set(options[i][m].frame,at);at+=AS[m];}out[base]=map&255;out[base+1]=map>>8;if(p%12===0)notify(p/packets);
 }return out;
}
function adaptiveDecode(data,samples,budget){
 const stride=2+8*budget,oldStride=1+Math.ceil(13*16/8),frames=Math.ceil(samples/N)+1,old=new Uint8Array(frames*oldStride);let n=0;
 for(let p=0;p<data.length;p+=stride)for(const f of adaptivePacket(data,p,budget)){if(n>=frames)break;const base=n++*oldStride;old[base]=data[f.at];let bit=8;for(const c of compactFrame(data,f.at,f.k))bit=writeBits(old,base,bit,c,13);/* remaining zero-amplitude coefficients are harmless */}
 return mdctDecode(old,samples,16);
}


// Codec 6: globally allocated, Rice-coded spectral positions. Independent
// frames with an index every eight frames. Encoder does all optimization.
// The byte ceiling includes the seek table; actual bytes can be lower.
function vbrCount(samples){return Math.ceil(samples/N)+1;}
function vbrLimit(samples,budget){let n=vbrCount(samples);return 3*(Math.ceil(n/8)+1)+n*budget;}
function riceFrame(g,codes,dict=[]){
 codes=codes.filter(c=>(c>>8&15)!==0).sort((a,b)=>(a&255)-(b&255));
 function build(shared){
  const reused=shared?dict.map(ix=>codes.find(c=>(c&255)===ix)):[],others=shared?codes.filter(c=>!dict.includes(c&255)):codes;
  let best=Infinity,shift=1;for(let r=1;r<=4;r++){let bits=shared?dict.length+5*reused.filter(c=>c!==undefined).length:0,prev=-1;for(const c of others){const ix=c&255,gap=ix-prev-1;bits+=(gap>>r)+1+r+5;prev=ix;}if(bits<best){best=bits;shift=r;}}
  const out=new Uint8Array(2+Math.ceil(best/8));out[0]=g;out[1]=codes.length|(shared?32:0)|((shift-1)<<6);
  let at=16,prev=-1;function put(n,w){for(let j=0;j<w;j++,at++)if(n&(1<<j))out[at>>3]|=1<<(at&7);}
  if(shared){for(const c of reused)put(c===undefined?0:1,1);for(const c of reused)if(c!==undefined)put(c>>8,5);}
  for(const c of others){let gap=(c&255)-prev-1;at+=gap>>shift;put(1,1);put(gap&((1<<shift)-1),shift);put(c>>8,5);prev=c&255;}return out;
 }
 const a=build(false);if(!dict.length||!codes.length||codes.length>31)return a;const b=build(true);return b.length<a.length?b:a;
}
function riceRead(data,at,end,dict=[]){
 if(at+2>end)throw Error('Short Rice frame');const gain=data[at],raw=data[at+1]&63,shared=raw>32,n=shared?raw&31:raw,r=(data[at+1]>>6)+1,codes=[];
 let bit=(at+2)*8,prev=-1;
 function get(w){if(bit+w>end*8)throw Error('Short Rice code');let v=0;for(let j=0;j<w;j++,bit++)v|=((data[bit>>3]>>(bit&7))&1)<<j;return v;}
 if(shared){if(!dict.length)throw Error('Missing Rice dictionary');const mask=get(dict.length);for(let j=0;j<dict.length;j++)if(mask&(1<<j)){const c=get(5);if(!(c&15))throw Error('Invalid shared coefficient');codes.push(dict[j]|c<<8);}if(codes.length>n)throw Error('Invalid shared count');}
 for(let j=codes.length;j<n;j++){let q=0;while(!get(1)){if(++q>120)throw Error('Rice gap overflow');}let ix=prev+1+(q<<r)+get(r),c=get(5);if(ix>=N||!(c&15)||codes.some(v=>(v&255)===ix))throw Error('Invalid Rice coefficient');codes.push(ix|c<<8);prev=ix;}
 while(bit&7)if(get(1))throw Error('Invalid Rice padding');return {gain,codes,next:bit>>3};
}
function vbrWalk(data,samples,visit=()=>{}){
 let count=vbrCount(samples),groups=Math.ceil(count/8),head=3*(groups+1);if(data.length<head+2*count)throw Error('Short VBR index');
 const raw=i=>data[3*i]|data[3*i+1]<<8|data[3*i+2]<<16,off=i=>raw(i)&0x7fffff;let at=head;
 for(let g=0;g<groups;g++){if(off(g)!==at)throw Error('Invalid VBR offset');const end=off(g+1);if(end<=at||end>data.length)throw Error('Invalid VBR range');let dict=[];
  if(raw(g)&0x800000){const n=data[at++];if(!n||n>16||at+n>end)throw Error('Invalid VBR dictionary');dict=Array.from(data.subarray(at,at+n));at+=n;if(dict.some((v,i)=>v>=N||(i>0&&v<=dict[i-1])))throw Error('Invalid VBR dictionary order');}
  for(let i=g*8;i<Math.min(count,g*8+8);i++){let f=riceRead(data,at,end,dict);visit(f,i);at=f.next;}if(at!==end)throw Error('Invalid VBR packet length');}
 if(at!==data.length||raw(groups)!==at)throw Error('Invalid VBR tail');
}
function vbrEncode(x,budget,notify=()=>{}){
 const n=vbrCount(x.length),head=3*(Math.ceil(n/8)+1),mat=matrix(),a=new Float64Array(N),win=new Float64Array(2*N),opts=[],dicts=[];let cap=n*budget;
 for(let f=0;f<n;f++){
  for(let j=0;j<2*N;j++){let t=f*N-N+j;win[j]=(t>=0&&t<x.length?x[t]:0)*W[j]/32767;}
  for(let z=0;z<N;z++){let v=0,o=z*2*N;for(let j=0;j<2*N;j++)v+=win[j]*mat[o+j];a[z]=v*2/N;}
  // Weight broad low/mid energy without over-emphasizing isolated treble.
  let weights=Array.from({length:N},(_,i)=>1/(1+(i/180)**2)),power=a.reduce((s,v,i)=>s+v*v*weights[i],0);
  const ids=Array.from({length:N},(_,i)=>i).sort((i,j)=>Math.abs(a[j])*Math.sqrt(weights[j])-Math.abs(a[i])*Math.sqrt(weights[i]));
  let candidates=[{score:0,gain:0,codes:[],data:new Uint8Array(2)}];
  for(const k of [4,6,8,10,12,16,20,24,28,32]){
   const ix=ids.slice(0,k);let max=1;for(const i of ix)max=Math.max(max,Math.abs(a[i]));let center=clamp(Math.ceil(Math.log2(max)*16),0,255);
   let best=-Infinity,gain=0,codes=[];
   for(let g=Math.max(0,center-12);g<=Math.min(255,center+8);g+=2){let score=0,cs=[];for(const i of ix){let v=Math.abs(a[i]),r=15*Math.sqrt(v/G[g]),lo=clamp(Math.floor(r),0,15),hi=clamp(lo+1,0,15),l=trunc(G[g]*lo*lo/225),h=trunc(G[g]*hi*hi/225),q=Math.abs(v-l)<=Math.abs(v-h)?lo:hi,z=trunc(G[g]*q*q/225);score+=(2*v*z-z*z)*weights[i];cs.push(i|q<<8|(a[i]<0?4096:0));}if(score>best){best=score;gain=g;codes=cs;}}
   // Partial normalization preserves quieter syllables rather than starving
   // them in loud songs. Silent frames can consume just two bytes.
   candidates.push({score:Math.max(0,best)/Math.sqrt(Math.max(100,power)),gain,codes,data:riceFrame(gain,codes)});
  }
  opts.push(candidates);
  if(f%100===0)notify(.9*f/n);
 }
 // Use a packet-local dictionary only when it earns its own overhead.
 for(let g=0;g<Math.ceil(n/8);g++){
  const group=opts.slice(g*8,g*8+8),freq=new Uint8Array(N);
  for(const options of group)for(const c of options[6].codes)if(c>>8&15)freq[c&255]++;
  const dict=Array.from({length:N},(_,i)=>i).filter(i=>freq[i]>=3).sort((i,j)=>freq[j]-freq[i]).slice(0,16).sort((i,j)=>i-j);
  let savings=0;for(const options of group){const c=options[6];savings+=c.data.length-riceFrame(c.gain,c.codes,dict).length;}
  if(dict.length&&savings>dict.length+1){dicts[g]=dict;cap-=dict.length+1;for(const options of group)for(const c of options)c.data=riceFrame(c.gain,c.codes,dict);}
  else dicts[g]=[];
 }
 for(let i=0;i<opts.length;i++){let last=-1;opts[i].sort((a,b)=>a.data.length-b.data.length||b.score-a.score);opts[i]=opts[i].filter(c=>{if(c.score<=last)return false;last=c.score;return true;});}
 function choose(lambda){let bytes=0,items=[];for(const options of opts){let best=options[0],s=best.score-lambda*best.data.length;for(const o of options){let v=o.score-lambda*o.data.length;if(v>s){s=v;best=o;}}bytes+=best.data.length;items.push(best);}return {bytes,items};}
 let lo=0,hi=1,selected=choose(0);if(selected.bytes>cap){while(choose(hi).bytes>cap)hi*=2;for(let i=0;i<26;i++){let m=(lo+hi)/2;if(choose(m).bytes>cap)lo=m;else hi=m;}selected=choose(hi);}
 const out=new Uint8Array(head+selected.bytes+dicts.reduce((s,d)=>s+(d.length?1+d.length:0),0));let at=head;function index(i,flag=false){out[3*i]=at;out[3*i+1]=at>>8;out[3*i+2]=(at>>16)|(flag?128:0);}
 for(let i=0;i<n;i++){if(i%8===0){const d=dicts[i/8];index(i/8,!!d.length);if(d.length){out[at++]=d.length;out.set(d,at);at+=d.length;}}out.set(selected.items[i].data,at);at+=selected.items[i].data.length;}index(Math.ceil(n/8));notify(1);return out;
}
// Exact re-packing of the existing 16-peak Music stream: no coefficients
// are removed except zeros. If the new bitstream is not smaller, keep the
// original fixed format. The resulting decoded PCM is bit-for-bit identical.
function vbrPackExact(data,samples){
 const n=vbrCount(samples),groups=Math.ceil(n/8),head=3*(groups+1),packets=[];let size=head;
 for(let g=0;g<groups;g++){const frames=[],freq=new Uint8Array(N);for(let j=g*8;j<Math.min(n,g*8+8);j++){const at=j*23,cs=compactFrame(data,at,16);for(const c of cs)if(c>>8&15)freq[c&255]++;frames.push({gain:data[at],codes:cs,plain:riceFrame(data[at],cs)});}
  let best={dict:[],rows:frames.map(f=>f.plain)},cost=best.rows.reduce((s,b)=>s+b.length,0);
  const ranked=Array.from({length:N},(_,i)=>i).filter(i=>freq[i]>=2).sort((a,b)=>freq[b]-freq[a]);
  for(const k of [4,8,12,16]){const dict=ranked.slice(0,k).sort((a,b)=>a-b);if(!dict.length)continue;const rows=frames.map(f=>riceFrame(f.gain,f.codes,dict)),c=1+dict.length+rows.reduce((s,b)=>s+b.length,0);if(c<cost){cost=c;best={dict,rows};}}
  packets.push(best);size+=cost;if(size>=data.length)return null;
 }
 const out=new Uint8Array(size);let at=head;function index(i,flag){out[i*3]=at;out[i*3+1]=at>>8;out[i*3+2]=(at>>16)|(flag?128:0);}
 for(let g=0;g<groups;g++){const {dict,rows}=packets[g];index(g,dict.length);if(dict.length){out[at++]=dict.length;out.set(dict,at);at+=dict.length;}for(const b of rows){out.set(b,at);at+=b.length;}}index(groups,false);return out;
}
function vbrDecode(data,samples){const stride=53,old=new Uint8Array(vbrCount(samples)*stride);vbrWalk(data,samples,(f,i)=>{let at=i*stride;old[at]=f.gain;let bit=8;for(const c of f.codes)bit=writeBits(old,at,bit,c,13);});return mdctDecode(old,samples,32);}

function imaStep(pred,index,n){const s=steps[index];let d=s>>3;if(n&1)d+=s>>2;if(n&2)d+=s>>1;if(n&4)d+=s;return [clamp(pred+(n&8?-d:d),-32768,32767),clamp(index+idx[n&7],0,88)];}
function adpcmEncode(x,notify=()=>{}){let o=new Uint8Array(Math.ceil(x.length/256)*132),index=0;for(let p=0,b=0;p<x.length;p+=256,b+=132){let pred=x[p];o[b]=pred&255;o[b+1]=(pred>>8)&255;o[b+2]=index;o[b+3]=0;for(let i=1;i<256;i++){let diff=(x[Math.min(p+i,x.length-1)]-pred),n=diff<0?8:0;diff=Math.abs(diff);let s=steps[index];if(diff>=s){n|=4;diff-=s;}if(diff>=s>>1){n|=2;diff-=s>>1;}if(diff>=s>>2)n|=1;[pred,index]=imaStep(pred,index,n);o[b+4+((i-1)>>1)]|=n<<(((i-1)&1)*4);}if(b%13200===0)notify(p/x.length);}return o;}
function adpcmDecode(data,samples){const out=new Int16Array(samples);for(let p=0,b=0;p<samples;p+=256,b+=132){let pred=(data[b]|data[b+1]<<8)<<16>>16,index=data[b+2];out[p]=pred;for(let i=1;i<256&&p+i<samples;i++){const n=(data[b+4+((i-1)>>1)]>>(((i-1)&1)*4))&15;[pred,index]=imaStep(pred,index,n);out[p+i]=pred;}}return out;}

// Two-bit block adaptive DPCM. Predicts waveform directly rather than
// discarding spectral bins. Each block has a PCM anchor and optimized step.
// Predictor coefficient is stored in the formerly reserved fourth byte of
// each 68-byte block. Mode 0 is compatible with the first Natural encoder.
// All candidate evaluation is offline; the target performs only two adds,
// a short multiply/shift, and the existing adaptive step calculation.
const naturalCoeff=[0,4,7,8];
function naturalPredict(prev,last,mode){return clamp(last+((last-prev)*naturalCoeff[mode]>>3),-32768,32767);}
function naturalStep(pred,index,n){let s=steps[index],d=(s>>1)+((n&1)?s:0);return [clamp(pred+((n&2)?-d:d),-32768,32767),clamp(index+((n&1)?3:-2),0,88)];}
const naturalD=steps.map(s=>[s>>1,(s>>1)+s,-(s>>1),-((s>>1)+s)]);
const naturalI=steps.map((_,i)=>[Math.max(0,i-2),Math.min(88,i+3),Math.max(0,i-2),Math.min(88,i+3)]);
function naturalEncode(x,notify=()=>{},modes=4){
 const out=new Uint8Array(Math.ceil(x.length/256)*68);let previous=0;
 for(let p=0,b=0;p<x.length;p+=256,b+=68){
  const limit=Math.min(256,x.length-p);let best=Infinity,chosen=null,bestEnd=0;
  for(let mode=0;mode<modes;mode++){
   let avg=0;for(let i=1;i<Math.min(32,limit);i++)avg+=Math.abs(x[p+i]-naturalPredict(x[p+Math.max(0,i-2)],x[p+i-1],mode));avg/=Math.max(1,Math.min(31,limit-1));let base=0;while(base<88&&steps[base]<avg)base++;
   for(const initial of new Set([previous,base,clamp(base-8,0,88),clamp(base+8,0,88),clamp(base+16,0,88)])){
    let prev=x[p],last=prev,index=initial,err=0,block=new Uint8Array(68);block[0]=last&255;block[1]=last>>8;block[2]=index;block[3]=mode;
    for(let i=1;i<256;i++){
     const target=x[p+Math.min(i,limit-1)],next=x[p+Math.min(i+1,limit-1)],pred=naturalPredict(prev,last,mode),ds=naturalD[index],is=naturalI[index];let score=Infinity,code=0,np=last,ni=index;
     for(let n=0;n<4;n++){const v=clamp(pred+ds[n],-32768,32767),j=is[n];let cost=(target-v)**2;
      if(i<255){const zpred=naturalPredict(last,v,mode),d=naturalD[j];let future=Infinity;for(let k=0;k<4;k++){const z=clamp(zpred+d[k],-32768,32767);future=Math.min(future,(next-z)**2);}cost+=future*.35;}
      if(cost<score){score=cost;code=n;np=v;ni=j;}
     }
     prev=last;last=np;index=ni;if(i<limit)err+=(target-last)**2;block[4+((i-1)>>2)]|=code<<(((i-1)&3)*2);
    }
    if(err<best){best=err;chosen=block;bestEnd=index;}
   }
  }
  out.set(chosen,b);previous=bestEnd;if(b%6800===0)notify(p/x.length);
 }
 return out;
}
function naturalDecode(data,samples){let out=new Int16Array(samples);for(let p=0,b=0;p<samples;p+=256,b+=68){let last=(data[b]|data[b+1]<<8)<<16>>16,prev=last,index=data[b+2],mode=data[b+3];out[p]=last;for(let i=1;i<256&&p+i<samples;i++){let n=(data[b+4+((i-1)>>2)]>>(((i-1)&3)*2))&3;let [v,j]=naturalStep(naturalPredict(prev,last,mode),index,n);prev=last;last=v;index=j;out[p+i]=last;}}return out;}
function soften(pcm){let out=new Int16Array(pcm.length),a=pcm[0]||0,b=a;for(let i=0;i<pcm.length;i++){let c=pcm[i];out[i]=Math.floor((a+6*b+c)/8);a=b;b=c;}return out;}

function waveform(x){const a=new Uint8Array(32);for(let k=0;k<32;k++){let max=0;for(let i=Math.floor(k*x.length/32);i<Math.floor((k+1)*x.length/32);i++)max=Math.max(max,Math.abs(x[i]));a[k]=Math.min(255,Math.round(max/128));}return a;}
function encode(channels,src,key,notify=()=>{}){const q=profile(key);notify(0);if(q.mix!=='mono')channels=[channels[q.mix==='right'?Math.min(1,channels.length-1):0]];const pcm=resample(channels,src,q.rate,q.cutoff,q.gain);let data=q.codec===1?mdctEncode(pcm,q.k,notify):q.codec===3?compactEncode(pcm,q.k,notify):q.codec===5?adaptiveEncode(pcm,q.k,notify):q.codec===6?vbrEncode(pcm,q.k,notify):q.codec===4?naturalEncode(pcm,notify):adpcmEncode(pcm,notify);let codec=q.codec,k=q.k;if(codec===3&&k===16){const packed=vbrPackExact(data,pcm.length);if(packed){data=packed;codec=6;k=24;}}return {data,samples:pcm.length,rate:q.rate,codec,k,wave:waveform(pcm)};}
function decode(t){return t.codec===1?mdctDecode(t.data,t.samples,t.k):t.codec===3?soften(compactDecode(t.data,t.samples,t.k)):t.codec===5?soften(adaptiveDecode(t.data,t.samples,t.k)):t.codec===6?soften(vbrDecode(t.data,t.samples)):t.codec===4?naturalDecode(t.data,t.samples):adpcmDecode(t.data,t.samples);}
function crc32(bytes){let c=0xffffffff;for(const b of bytes){c^=b;for(let k=0;k<8;k++)c=(c>>>1)^((c&1)?0xedb88320:0);}return (~c)>>>0;}
function validTitle(b,stride=6){if(b.length<2+stride)return false;let w=b[0]|b[1]<<8;return w>0&&w<=16384&&b.length===2+stride*w;}
function bank(tracks,mode=0){if(tracks.length>MAX)throw Error('Maximum '+MAX+' tracks');const bitmap=tracks.length&&tracks.every(t=>t.bitmap instanceof Uint8Array)?(tracks.every(t=>validTitle(t.bitmap,12))?3:tracks.every(t=>t.bitmap.length===BITMAP)?1:2):0;if(tracks.some(t=>t.bitmap)&&!bitmap)throw Error('Mixed title bitmap formats');if(bitmap===2&&tracks.some(t=>!validTitle(t.bitmap)))throw Error('Invalid scrolling title');let total=HEAD+ENTRY*tracks.length+tracks.reduce((s,t)=>s+t.data.length+(bitmap?t.bitmap.length:0),0);if(total>CAP)throw Error('Bank exceeds capacity');let out=new Uint8Array(total),d=new DataView(out.buffer);out.set([83,80,66,49]);d.setUint16(4,1,true);d.setUint16(6,tracks.length,true);d.setUint32(8,total,true);out[16]=mode;out[17]=bitmap;let at=HEAD+ENTRY*tracks.length;for(let i=0;i<tracks.length;i++){const t=tracks[i],p=HEAD+i*ENTRY;d.setUint32(p,at,true);d.setUint32(p+4,t.data.length,true);d.setUint32(p+8,t.samples,true);d.setUint16(p+12,t.rate,true);out[p+14]=t.codec;out[p+15]=t.k;const enc=new TextEncoder();let name='';for(const c of (t.title||'Untitled')){if(enc.encode(name+c).length>47)break;name+=c;}out.set(enc.encode(name),p+16);out.set(t.wave,p+64);out.set(t.data,at);at+=t.data.length;if(bitmap){out.set(t.bitmap,at);at+=t.bitmap.length;}}d.setUint32(12,crc32(out.subarray(HEAD)),true);return out;}
function parse(bytes){if(bytes.length<HEAD)throw Error('Short bank');const d=new DataView(bytes.buffer,bytes.byteOffset,bytes.byteLength),n=d.getUint16(6,true);if(d.getUint32(0,true)!==0x31425053||d.getUint16(4,true)!==1||n>MAX||d.getUint32(8,true)!==bytes.length||bytes.length>CAP||HEAD+ENTRY*n>bytes.length||bytes[16]>1||bytes[17]>3||crc32(bytes.subarray(HEAD))!==d.getUint32(12,true))throw Error('Invalid bank');const tracks=[];let at=HEAD+ENTRY*n;for(let i=0;i<n;i++){const p=HEAD+i*ENTRY,off=d.getUint32(p,true),size=d.getUint32(p+4,true),samples=d.getUint32(p+8,true),rate=d.getUint16(p+12,true),codec=bytes[p+14],k=bytes[p+15],q={rate,codec,k};if(!supported(codec,rate,k)||!samples||(codec===6?size>bytesFor(samples,q):size!==bytesFor(samples,q))||off!==at||size>bytes.length-at)throw Error('Invalid track');let bl=0;if(bytes[17]===1)bl=BITMAP;else if(bytes[17]>=2){if(bytes.length-at-size<2)throw Error('Short scrolling title');const w=d.getUint16(at+size,true);if(!w||w>16384)throw Error('Invalid title width');bl=2+(bytes[17]===3?12:6)*w;}if(bl>bytes.length-at-size)throw Error('Short title bitmap');tracks.push({title:new TextDecoder().decode(bytes.subarray(p+16,p+64)).split('\0')[0],samples,rate,codec,k,wave:bytes.slice(p+64,p+96),data:bytes.slice(at,at+size),bitmap:bl?bytes.slice(at+size,at+size+bl):null});at+=size+bl;}if(at!==bytes.length)throw Error('Invalid trailing data');for(const t of tracks)if(t.codec===6)vbrWalk(t.data,t.samples);return {tracks,mode:bytes[16]};}
return {N,CAP,MAX,HEAD,ENTRY,BITMAP,Q,LEGACY,ENGINE_REV,RATES,profile,supported,vbrLimit,vbrWalk,vbrEncode,vbrDecode,vbrPackExact,adaptivePacket,adaptiveEncode,adaptiveDecode,G,C,W,info,bytesFor,encode,decode,bank,parse,crc32,resample,mdctEncode,mdctDecode,compactEncode,compactDecode,compactFrame,compactStride,adpcmEncode,adpcmDecode,naturalEncode,naturalDecode,soften};})();
if(typeof module!=='undefined')module.exports=SENPAI;
