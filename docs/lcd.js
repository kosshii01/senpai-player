/* Original Web LCD styling; title bitmaps are 4-bit antialiased column data. */
const TITLE_H=24,TITLE_VIEW=210,TITLE_GAP=36,TITLE_LIMIT=16384;
let titleMeasure;
function titleContext(){if(!titleMeasure){const c=document.createElement('canvas');titleMeasure=c.getContext('2d');titleMeasure.font='bold 17px sans-serif';}return titleMeasure;}
function titleWidth(s){const w=Math.max(1,Math.ceil(titleContext().measureText(s||'Untitled').width)+2);if(w>TITLE_LIMIT)throw Error('Title exceeds LCD bitmap limit');return w;}
function titleBytes(s){return 2+12*titleWidth(s);}
function titleRaster(s){const w=titleWidth(s),canvas=document.createElement('canvas');canvas.width=w;canvas.height=TITLE_H;const c=canvas.getContext('2d',{willReadFrequently:true});c.font='bold 17px sans-serif';c.fillStyle='#fff';c.textBaseline='alphabetic';c.fillText(s||'Untitled',1,20);const a=c.getImageData(0,0,w,TITLE_H).data,b=new Uint8Array(2+12*w);new DataView(b.buffer).setUint16(0,w,true);for(let x=0;x<w;x++)for(let y=0;y<TITLE_H;y++){const v=Math.round(a[(y*w+x)*4+3]*15/255);b[2+x*12+(y>>1)]|=v<<((y&1)*4);}return b;}
function titleOffset(width,ms){if(width<=TITLE_VIEW)return 0;const cycle=width+TITLE_GAP,period=1000+cycle*40;const t=Math.max(0,ms)%period;return t<1000?0:Math.min(cycle-1,Math.floor((t-1000)/40));}
let marqueeName='',marqueeStart=0;
function drawOriginalTitle(c,name,identity){const now=performance.now();if(identity!==marqueeName){marqueeName=identity;marqueeStart=now;}const w=titleWidth(name),off=titleOffset(w,now-marqueeStart);c.save();c.beginPath();c.rect(14,143,TITLE_VIEW,TITLE_H);c.clip();c.font='bold 17px sans-serif';c.fillStyle='#eef2f4';c.fillText(name,15-off,163);if(w>TITLE_VIEW)c.fillText(name,15-off+w+TITLE_GAP,163);c.restore();}
