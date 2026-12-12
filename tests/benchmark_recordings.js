/* Reproducible real-recording benchmark; source files are never committed. */
const S=require('../docs/codec.js'),assert=require('node:assert/strict'),fs=require('node:fs'),cp=require('node:child_process'),path=require('node:path');
function ff(args){const r=cp.spawnSync('ffmpeg',['-v','error',...args],{maxBuffer:64*1024*1024});if(r.status!==0)throw Error(r.stderr.toString());return r.stdout;}
function pcm(b){return Float32Array.from({length:b.length/2},(_,i)=>b.readInt16LE(i*2)/32768);}
function score(x,y,delay=1){let a=0,b=0;for(let i=delay;i<Math.min(x.length+delay,y.length);i++){a+=x[i-delay]**2;b+=(x[i-delay]-y[i])**2;}return 10*Math.log10(a/Math.max(1,b));}
const dir=process.argv[2];
for(const name of fs.readdirSync(dir).filter(s=>s.endsWith('.ogg'))){
 const input=path.join(dir,name),x=pcm(ff(['-i',input,'-t','20','-ac','1','-ar','24000','-f','s16le','-'])),sr=24000,ref=S.resample([x],sr,12000),old={codec:3,k:16,rate:12000,samples:ref.length,data:S.compactEncode(ref,16)},exact=S.encode([x],sr,'music');
 assert(exact.data.length<=old.data.length);assert.deepEqual(S.decode(exact),S.decode(old));
 const values={name,duration:x.length/sr,musicBytes:old.data.length,exactBytes:exact.data.length,savingPercent:+(100*(1-exact.data.length/old.data.length)).toFixed(2),musicSNR:+score(ref,S.decode(old)).toFixed(2)};
 for(const k of ['smart','smartplus']){const t=S.encode([x],sr,k);values[k+'Bytes']=t.data.length;values[k+'SNR']=+score(ref,S.decode(t)).toFixed(2);}
 // Reference external codec only, not a claim it fits FM-1. Ogg overhead is included.
 const op=path.join(dir,'reference.opus');ff(['-y','-i',input,'-t','20','-ac','1','-ar','12000','-c:a','libopus','-application','audio','-b:a','6000',op]);const dec=pcm(ff(['-i',op,'-ac','1','-ar','12000','-f','s16le','-']));values.opus6OggBytes=fs.statSync(op).size;values.opus6SNR=+score(ref,Float32Array.from(dec,v=>v*32768),0).toFixed(2);
 console.log('RECORDING '+JSON.stringify(values));
}
