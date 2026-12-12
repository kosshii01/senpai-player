// SPDX-License-Identifier: GPL-3.0-only
// Adapted from Foma tools/fm1pkg_make.py (Leo Kuroshita, Hügelton Instruments).
const CAP=491520,SLOT=0x8dfbc,FLASH=0x93000,PRODUCT='FM-1_114514';
function need(ok,msg){if(!ok)throw Error(msg);}
const view=b=>new DataView(b.buffer,b.byteOffset,b.byteLength);
const u16=(b,o)=>view(b).getUint16(o,true),u32=(b,o)=>view(b).getUint32(o,true);
const w16=(b,o,v)=>view(b).setUint16(o,v,true);
const ascii=b=>String.fromCharCode(...b).split('\0')[0];
export async function sha(b){return [...new Uint8Array(await crypto.subtle.digest('SHA-256',b))].map(x=>x.toString(16).padStart(2,'0')).join('');}
export function crc16(b){let c=0;for(const x of b){c^=x<<8;for(let i=0;i<8;i++)c=((c<<1)^((c&0x8000)?0x1021:0))&65535;}return c;}
function enc(b,o,n,k=65535){for(let i=0;i<n;i++){b[o+i]^=k&255;k=((k<<1)^((k&0x8000)?0x1021:0))&65535;}}
function sfc(b){for(let i=0;i<b.length;i+=32)enc(b,i,Math.min(32,b.length-i),0x980f^(i>>>2));}
export function unpack(raw){
 need(raw.length>=1024&&raw.length<2*1024*1024,'Invalid FWSC length');const l=new Uint8Array(raw.length-20);let product='';
 for(let i=0;i<20;i++){l.set(raw.subarray(i*48,i*48+47),i*47);if(raw[i*48+47]!==125)product+=String.fromCharCode((raw[i*48+47]-i-1)&255);}
 l.set(raw.subarray(960),940);
 let h=l.slice(0,64);enc(h,0,64);need(u16(h,0)===crc16(h.subarray(2))&&u32(h,4)===l.length&&u16(h,8)===2&&ascii(h.subarray(16,22))==='AC791N','FWSC header CRC/layout');
 need(u16(h,2)===crc16(l.subarray(64,224)),'FWSC table CRC');
 let entries=[];for(let i=0;i<2;i++){let e=l.slice(64+80*i,144+80*i);enc(e,0,80);let off=u32(e,8),n=u32(e,12);need(u16(e,2)===i&&off>=1024&&off+n<=l.length&&u32(e,16)===Math.ceil(n/32)*32,'FWSC file range');need(crc16(l.subarray(off,off+n))===u16(e,4),'FWSC file CRC');entries.push({e,off,n,name:ascii(e.subarray(64,80))});}
 need(entries[0].name==='flash.bin'&&entries[0].n===FLASH&&entries[1].name==='ota.bin'&&entries[1].off>=entries[0].off+FLASH,'FWSC file set');return {l,product,h,entries};
}
function wrap(l,raw){let out=raw.slice();for(let i=0;i<20;i++)out.set(l.subarray(i*47,i*47+47),i*48);out.set(l.subarray(940),960);return out;}
function areaOf(f){let head=f.slice(0x4000,0x4020);sfc(head);let n=u32(head,8);need(u16(head,0)===crc16(head.subarray(2))&&ascii(head.subarray(16,32))==='app_area_head'&&n>=0x120+SLOT&&0x4000+n<=f.length,'Flash area header');let a=f.slice(0x4000,0x4000+n);sfc(a);need(u16(a,2)===crc16(a.subarray(32))&&u16(a,32)===crc16(a.subarray(34,64))&&u32(a,36)===0x120&&u32(a,40)===SLOT&&u16(a,34)===crc16(a.subarray(0x120,0x120+SLOT)),'App CRC/layout');return a;}
export function validateBank(b,S){const p=S.parse(b);need(b.length<=CAP&&p.tracks.length<=128,'Invalid bank capacity');for(const t of p.tracks){need(t.samples<=3600*22050,'Track duration limit');if(t.codec===1){const stride=1+Math.ceil(13*t.k/8);for(let f=0;f<t.data.length;f+=stride){let bits=0,nb=0,i=f+1;for(let k=0;k<t.k;k++){while(nb<13){bits|=t.data[i++]<<nb;nb+=8;}need((bits&255)<240,'Invalid MDCT coefficient');bits>>>=13;nb-=13;}}}else if(t.codec===3){const stride=S.compactStride(t.k);for(let f=0;f<t.data.length;f+=stride)S.compactFrame(t.data,f,t.k);}else if(t.codec===5){const stride=2+8*t.k;for(let f=0;f<t.data.length;f+=stride)S.adaptivePacket(t.data,f,t.k);}else if(t.codec===6){S.vbrWalk(t.data,t.samples);}else {let stride=t.codec===4?68:132;for(let f=0;f<t.data.length;f+=stride)need(t.data[f+2]<=88&&(t.codec!==4||t.data[f+3]<=3),'Invalid ADPCM index or predictor');}}return p;}
export async function assemble(raw,m,b,S){
 const p=validateBank(b,S);need(m.version==='1.1.4'&&m.product===PRODUCT&&m.capacity===CAP&&m.slot===SLOT&&Number.isInteger(m.offset)&&Number.isInteger(m.app_bytes)&&m.offset>=0&&m.app_bytes<=SLOT&&m.offset+CAP<=m.app_bytes,'Invalid template manifest');need(await sha(raw)===m.template_sha256,'Template SHA-256 mismatch');
 let {l,product,h,entries}=unpack(raw);need(product===PRODUCT,'Wrong firmware identity');let e=entries[0],f=l.subarray(e.off,e.off+e.n),a=areaOf(f),app=a.subarray(0x120,0x120+m.app_bytes);need(await sha(app)===m.app_sha256,'App SHA-256 mismatch');let slot=app.subarray(m.offset,m.offset+CAP);need(await sha(slot)===m.placeholder_sha256,'Bank placeholder mismatch');
 slot.fill(255);slot.set(b);need(await sha(slot.subarray(0,b.length))===await sha(b),'Bank insertion mismatch');
 w16(a,34,crc16(a.subarray(0x120,0x120+SLOT)));w16(a,32,crc16(a.subarray(34,64)));w16(a,2,crc16(a.subarray(32)));w16(a,0,crc16(a.subarray(2,32)));sfc(a);f.set(a,0x4000);
 w16(e.e,4,crc16(f));enc(e.e,0,80);l.set(e.e,64);w16(h,2,crc16(l.subarray(64,224)));w16(h,0,crc16(h.subarray(2)));enc(h,0,64);l.set(h,0);
 const fw=wrap(l,raw),check=unpack(fw),final=areaOf(check.l.subarray(e.off,e.off+e.n));need(await sha(final.subarray(0x120+m.offset,0x120+m.offset+b.length))===await sha(b),'Final bank verification failed');return {fw,image:check.l,product,tracks:p.tracks.length,bankCRC:u32(b,12),flashOffset:e.off,flashSize:e.n,sha:await sha(fw)};
}
