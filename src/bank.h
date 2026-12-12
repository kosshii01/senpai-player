/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef SENPAI_BANK_H
#define SENPAI_BANK_H
#include <stdint.h>
#define SP_CAP (480u*1024u)
#define SP_HEAD 32u
#define SP_ENTRY 96u
#define SP_BITMAP 540u
#define SP_MAX 128u
#define SP_N 240u
#include "tables.h"
typedef struct {const uint8_t *bytes;uint32_t size,count,mode,error,bitmap;} SPBank;
typedef struct {const uint8_t *data,*title,*wave,*bitmap;uint32_t size,samples,rate,codec,k,bitmap_size,bitmap_width;} SPTrack;
static uint32_t sp_u16(const uint8_t*p){return (uint32_t)p[0]|(uint32_t)p[1]<<8;}
static uint32_t sp_u32(const uint8_t*p){return sp_u16(p)|sp_u16(p+2)<<16;}
static uint32_t sp_crc(const uint8_t*p,uint32_t n){uint32_t c=~0u;while(n--){c^=*p++;for(int i=0;i<8;i++)c=(c>>1)^((c&1u)?0xedb88320u:0u);}return ~c;}
static int32_t sp_clamp(int32_t x,int32_t l,int32_t h){return x<l?l:x>h?h:x;}
static int sp_track(const SPBank*b,uint32_t i,SPTrack*t){if(i>=b->count)return 0;const uint8_t*p=b->bytes+SP_HEAD+i*SP_ENTRY;uint32_t off=sp_u32(p),size=sp_u32(p+4);if(off>b->size||size>b->size-off)return 0;t->data=b->bytes+off;t->size=size;t->samples=sp_u32(p+8);t->rate=sp_u16(p+12);t->codec=p[14];t->k=p[15];t->title=p+16;t->wave=p+64;t->bitmap=0;t->bitmap_size=t->bitmap_width=0;if(b->bitmap){uint32_t left=b->size-off-size;const uint8_t *bmp=t->data+size;if(b->bitmap==1){t->bitmap_size=SP_BITMAP;t->bitmap_width=216;}else{if(left<2)return 0;t->bitmap_width=sp_u16(bmp);if(!t->bitmap_width||t->bitmap_width>16384)return 0;t->bitmap_size=2+(b->bitmap==3?12u:6u)*t->bitmap_width;}if(t->bitmap_size>left)return 0;t->bitmap=bmp;}return 1;}

#include "combinations.h"
static uint64_t sp_choose(unsigned n,unsigned k){
 if(n<k)return 0;
 if(k==1)return n;
 if(k==2)return n*(n-1u)/2u;
 if(k==3)return n*(n-1u)*(n-2u)/6u;
 if(k==4)return (n*(n-1u)*(n-2u)/6u)*(n-3u)/4u;
 return sp_choose_hi[k-5][n];
}
static unsigned sp_compact_stride(unsigned k){return k==6?10u:k==10?15u:23u;}
static uint64_t sp_bits(const uint8_t*p,unsigned bit,unsigned n){
 uint64_t v=0;for(unsigned j=0;j<n;j++)v|=(uint64_t)((p[(bit+j)>>3]>>((bit+j)&7u))&1u)<<j;return v;
}
static int sp_unrank(uint64_t v,unsigned k,uint8_t*out){
 unsigned hi=239;
 for(unsigned j=k;j;j--){unsigned lo=j-1,r=hi;while(lo<r){unsigned m=(lo+r+1)/2;if(sp_choose(m,j)<=v)lo=m;else r=m-1;}out[j-1]=(uint8_t)lo;v-=sp_choose(lo,j);hi=lo?lo-1:0;}
 return v==0;
}
static int sp_compact_frame(const uint8_t*p,unsigned k,uint16_t*codes){
 uint8_t ids[16];unsigned bit=8,g=k==6?6:10,w=g==6?38:58;
 if(!sp_unrank(sp_bits(p,bit,w),g,ids))return 0;bit+=w;
 if(k==16){if(!sp_unrank(sp_bits(p,bit,38),6,ids+10)||ids[10]<=ids[9])return 0;bit+=38;}
 for(unsigned i=0;i<k;i++){if(i&&ids[i]<=ids[i-1])return 0;codes[i]=(uint16_t)(ids[i]|((uint16_t)sp_bits(p,bit,5)<<8));bit+=5;}
 for(;bit<sp_compact_stride(k)*8;bit++)if(sp_bits(p,bit,1))return 0;
 return 1;
}

static int sp_rate(unsigned r){return r==6000||r==8000||r==10000||r==12000||r==16000||r==22050;}
static int sp_adaptive_frame(const uint8_t*p,unsigned budget,unsigned n,uint16_t*codes,unsigned*k){
 static const uint8_t ks[3]={6,10,16},sizes[3]={10,15,23};
 unsigned map=sp_u16(p),at=2;
 for(unsigned j=0;j<8;j++){unsigned m=(map>>(2*j))&3;if(m==3||at+sizes[m]>2+8*budget)return -1;if(j==n){*k=ks[m];return sp_compact_frame(p+at,*k,codes)?(int)at:-1;}at+=sizes[m];}return -1;
}
static int sp_adaptive_valid(const uint8_t*p,unsigned budget){
 static const uint8_t sizes[3]={10,15,23};unsigned map=sp_u16(p),at=2,k;uint16_t codes[16];
 for(unsigned j=0;j<8;j++){unsigned m=(map>>(2*j))&3;if(m==3||sp_adaptive_frame(p,budget,j,codes,&k)<0)return 0;at+=sizes[m];}
 for(;at<2+8*budget;at++)if(p[at])return 0;return 1;
}
static uint32_t sp_u24(const uint8_t*p){return sp_u16(p)|(uint32_t)p[2]<<16;}
static unsigned sp_vbr_count(uint32_t samples){return (samples+SP_N-1)/SP_N+1;}
/* All reads bounded by the current packet end. No entropy-state history. */
static int sp_rice(const uint8_t*p,unsigned len,uint16_t*codes,unsigned*k,const uint8_t*dict,unsigned dn){
 if(len<2)return -1;unsigned n=p[1]&63u,r=(p[1]>>6)+1,bit=16,j=0;int prev=-1;
 if(n>32){n&=31;if(!dn||bit+dn>len*8)return -1;unsigned mask=(unsigned)sp_bits(p,bit,dn);bit+=dn;
  for(unsigned i=0;i<dn;i++)if(mask&(1u<<i)){if(j>=n||bit+5>len*8)return -1;unsigned c=(unsigned)sp_bits(p,bit,5);bit+=5;if(!(c&15))return -1;codes[j++]=(uint16_t)(dict[i]|c<<8);}}
 for(;j<n;j++){unsigned q=0;while(1){if(bit>=len*8)return -1;if((p[bit/8]>>(bit%8))&1u){bit++;break;}bit++;if(++q>120)return -1;}if(bit+r+5>len*8)return -1;unsigned gap=(q<<r)|(unsigned)sp_bits(p,bit,r);bit+=r;unsigned c=(unsigned)sp_bits(p,bit,5);bit+=5;prev+=1+(int)gap;if(prev>=240||!(c&15))return -1;for(unsigned i=0;i<j;i++)if((codes[i]&255u)==(unsigned)prev)return -1;codes[j]=(uint16_t)((unsigned)prev|c<<8);}
 while(bit&7u){if(sp_bits(p,bit++,1))return -1;}*k=n;return (int)(bit/8);
}
static int sp_vbr_group(const SPTrack*t,unsigned g,unsigned*at,unsigned*end,const uint8_t**dict,unsigned*dn){
 unsigned raw=sp_u24(t->data+g*3);*at=raw&0x7fffffu;*end=sp_u24(t->data+(g+1)*3)&0x7fffffu;*dn=0;*dict=0;
 if(*end>t->size||*at>=*end)return 0;
 if(raw&0x800000u){*dn=t->data[(*at)++];if(!*dn||*dn>16||*dn>*end-*at)return 0;*dict=t->data+*at;for(unsigned i=0;i<*dn;i++)if((*dict)[i]>=240||(i&&(*dict)[i]<=(*dict)[i-1]))return 0;*at+=*dn;}return 1;
}
static int sp_vbr_frame(const SPTrack*t,unsigned f,uint16_t*codes,unsigned*k,const uint8_t**frame){
 unsigned n=sp_vbr_count(t->samples),groups=(n+7)/8,head=3*(groups+1),g=f/8,at,end,dn;const uint8_t*dict;
 if(f>=n||t->size<head||(sp_u24(t->data+g*3)&0x7fffffu)<head||!sp_vbr_group(t,g,&at,&end,&dict,&dn))return 0;
 for(unsigned j=0;j<=f%8;j++){if(at>=end)return 0;*frame=t->data+at;int len=sp_rice(*frame,end-at,codes,k,dict,dn);if(len<0)return 0;at+=(unsigned)len;}return 1;
}
static int sp_vbr_valid(const SPTrack*t){
 unsigned n=sp_vbr_count(t->samples),groups=(n+7)/8,head=3*(groups+1),at=head;
 if(t->size<head||t->size>head+n*t->k)return 0;uint16_t codes[32];unsigned k;
 for(unsigned g=0;g<groups;g++){unsigned end,start,dn;const uint8_t*dict;if((sp_u24(t->data+g*3)&0x7fffffu)!=at||!sp_vbr_group(t,g,&start,&end,&dict,&dn))return 0;at=start;
 for(unsigned f=g*8;f<n&&f<g*8+8;f++){if(at>=end)return 0;int len=sp_rice(t->data+at,end-at,codes,&k,dict,dn);if(len<0)return 0;at+=(unsigned)len;}if(at!=end)return 0;}return at==t->size&&sp_u24(t->data+groups*3)==at;
}
static __attribute__((noinline)) int sp_open(SPBank*b,const uint8_t*p,uint32_t available){b->count=0;b->bytes=p;b->size=0;b->mode=0;b->bitmap=0;b->error=1;if(available<SP_HEAD||sp_u32(p)!=0x31425053u||sp_u16(p+4)!=1u)return 0;uint32_t n=sp_u16(p+6),size=sp_u32(p+8);b->error=2;if(n>SP_MAX||size>available||size>SP_CAP||size<SP_HEAD+n*SP_ENTRY||p[16]>1||p[17]>3)return 0;b->error=3;if(sp_crc(p+SP_HEAD,size-SP_HEAD)!=sp_u32(p+12))return 0;b->error=4;b->count=n;b->size=size;b->mode=p[16];b->bitmap=p[17];uint32_t at=SP_HEAD+n*SP_ENTRY;for(uint32_t i=0;i<n;i++){SPTrack t;if(!sp_track(b,i,&t)||t.data!=p+at||!t.samples||t.samples>3600u*22050u||!t.size)goto bad;uint32_t expected=0;if(t.codec==1&&((t.rate==6000&&t.k==6)||(t.rate==8000&&t.k==10)||(t.rate==12000&&t.k==16))){expected=((t.samples+SP_N-1)/SP_N+1)*(1+(13*t.k+7)/8);if(expected!=t.size)goto bad;/* Validate coefficient index before any decode. */for(uint32_t f=0;f<t.size;f+=1+(13*t.k+7)/8){uint32_t bits=0,nb=0,byte=f+1;for(uint32_t j=0;j<t.k;j++){while(nb<13){bits|=(uint32_t)t.data[byte++]<<nb;nb+=8;}if((bits&255)>=SP_N)goto bad;bits>>=13;nb-=13;}}}else if(t.codec==3&&sp_rate(t.rate)&&t.rate<=12000&&(t.k==6||t.k==10||t.k==16)){unsigned stride=sp_compact_stride(t.k);expected=((t.samples+SP_N-1)/SP_N+1)*stride;if(expected!=t.size)goto bad;uint16_t codes[16];for(uint32_t f=0;f<t.size;f+=stride)if(!sp_compact_frame(t.data+f,t.k,codes))goto bad;}else if(t.codec==5&&sp_rate(t.rate)&&t.rate<=12000&&(t.k==15||t.k==19||t.k==23)){unsigned stride=2+8*t.k;expected=((((t.samples+SP_N-1)/SP_N+1)+7)/8)*stride;if(expected!=t.size)goto bad;for(uint32_t f=0;f<t.size;f+=stride)if(!sp_adaptive_valid(t.data+f,t.k))goto bad;}else if(t.codec==6&&sp_rate(t.rate)&&t.rate<=12000&&t.k>=8&&t.k<=28&&!(t.k&1u)&&t.k!=22&&t.k!=26){if(!sp_vbr_valid(&t))goto bad;}else if(t.codec==4&&sp_rate(t.rate)&&t.k==0){expected=((t.samples+255)/256)*68;if(expected!=t.size)goto bad;for(uint32_t f=0;f<t.size;f+=68)if(t.data[f+2]>88||t.data[f+3]>3)goto bad;}else if(t.codec==2&&t.k==0&&sp_rate(t.rate)){expected=((t.samples+255)/256)*132;if(expected!=t.size)goto bad;for(uint32_t f=0;f<t.size;f+=132)if(t.data[f+2]>88)goto bad;}else goto bad;if(at+t.size>size)goto bad;at+=t.size+t.bitmap_size;}if(at!=size){b->error=5;goto bad;}b->error=0;return 1;bad:b->count=0;b->size=0;return 0;}
typedef struct {SPTrack t;uint32_t cursor,frame;int32_t tail[SP_N],smooth_a,smooth_b;int16_t hop[256];} SPDecoder;
static void sp_mdct(SPDecoder*d,uint32_t f){unsigned peaks=d->t.k;const uint8_t*p;uint16_t codes[32];int valid=1;if(d->t.codec==6){valid=sp_vbr_frame(&d->t,f,codes,&peaks,&p);}else if(d->t.codec==5){p=d->t.data+(f/8)*(2+8*d->t.k);int off=sp_adaptive_frame(p,d->t.k,f%8,codes,&peaks);if(off<0)valid=0;else p+=off;}else{p=d->t.data+f*(d->t.codec==3?sp_compact_stride(d->t.k):1+(13*d->t.k+7)/8);if(d->t.codec==3)valid=sp_compact_frame(p,d->t.k,codes);}if(!valid){for(unsigned i=0;i<SP_N;i++)d->hop[i]=0;return;}static int32_t acc[2*SP_N];for(uint32_t i=0;i<2*SP_N;i++)acc[i]=0;uint32_t bits=0,nb=0,byte=1;for(uint32_t j=0;j<peaks;j++){uint32_t c;if(d->t.codec==3||d->t.codec==5||d->t.codec==6)c=codes[j];else{while(nb<13){bits|=(uint32_t)p[byte++]<<nb;nb+=8;}c=bits&8191u;bits>>=13;nb-=13;}uint32_t k=c&255u,q=(c>>8)&15u;int32_t v=sp_gain[p[0]]*(int32_t)(q*q)/225;if(c&4096u)v=-v;uint32_t step=2*(2*k+1),ph=(1+SP_N)*(2*k+1)%(8*SP_N);for(uint32_t i=0;i<2*SP_N;i++){acc[i]+=(v*sp_cos[ph])>>15;ph+=step;if(ph>=8*SP_N)ph-=8*SP_N;}}for(uint32_t i=0;i<SP_N;i++){int32_t a=(int32_t)(((int64_t)acc[i]*sp_window[i])>>15),b=(int32_t)(((int64_t)acc[i+SP_N]*sp_window[i+SP_N])>>15);d->hop[i]=(int16_t)sp_clamp(d->tail[i]+a,-32768,32767);d->tail[i]=b;}}
/* Standard IMA step table, identical to the browser encoder. */
static const int16_t sp_ima[89]={7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767};
static const int8_t sp_idx[8]={-1,-1,-1,-1,2,4,6,8};
static void sp_adpcm(SPDecoder*d,uint32_t f){const uint8_t*p=d->t.data+f*132;int32_t pred=(int16_t)sp_u16(p),idx=p[2];d->hop[0]=(int16_t)pred;for(uint32_t i=1;i<256;i++){uint32_t n=(p[4+(i-1)/2]>>(((i-1)&1)*4))&15;int32_t s=sp_ima[idx],v=s>>3;if(n&1)v+=s>>2;if(n&2)v+=s>>1;if(n&4)v+=s;pred=sp_clamp(pred+((n&8)?-v:v),-32768,32767);idx=sp_clamp(idx+sp_idx[n&7],0,88);d->hop[i]=(int16_t)pred;}}
static int sp_transform(const SPTrack*t){return t->codec==1||t->codec==3||t->codec==5||t->codec==6;}
static void sp_natural(SPDecoder*d,uint32_t f){const uint8_t*p=d->t.data+f*68;static const int8_t coeff[]={0,4,7,8};int32_t last=(int16_t)sp_u16(p),prev=last,idx=p[2],c=coeff[p[3]];d->hop[0]=(int16_t)last;for(unsigned i=1;i<256;i++){unsigned n=(p[4+(i-1)/4]>>(((i-1)&3)*2))&3;int32_t pred=sp_clamp(last+(((last-prev)*c)>>3),-32768,32767),s=sp_ima[idx],v=(s>>1)+((n&1)?s:0);prev=last;last=sp_clamp(pred+((n&2)?-v:v),-32768,32767);idx=sp_clamp(idx+((n&1)?3:-2),0,88);d->hop[i]=(int16_t)last;}}
static void sp_start(SPDecoder*d,const SPTrack*t){d->t=*t;d->cursor=0;d->frame=0;if(sp_transform(t)){for(uint32_t i=0;i<SP_N;i++)d->tail[i]=0;sp_mdct(d,0);sp_mdct(d,1);d->frame=1;}else if(t->codec==4)sp_natural(d,0);else sp_adpcm(d,0);d->smooth_a=d->smooth_b=d->hop[0];}
static int32_t sp_next(SPDecoder*d){if(d->cursor>=d->t.samples)return 0;uint32_t i=d->cursor++,n=sp_transform(&d->t)?SP_N:256;if(i&&i%n==0){d->frame++;if(sp_transform(&d->t))sp_mdct(d,d->frame);else if(d->t.codec==4)sp_natural(d,d->frame);else sp_adpcm(d,d->frame);}int32_t v=d->hop[i%n];if(d->t.codec==3||d->t.codec==5||d->t.codec==6){int32_t w=(d->smooth_a+6*d->smooth_b+v)>>3;d->smooth_a=d->smooth_b;d->smooth_b=v;return w;}return v;}
/* Seek by block index; prime the previous overlap hop and smoothing history. */
static void sp_seek(SPDecoder*d,const SPTrack*t,uint32_t target){
 if(target>=t->samples)target=t->samples-1;
 uint32_t n=sp_transform(t)?SP_N:256u,h=target/n;
 if(!h)sp_start(d,t);
 else if(sp_transform(t)){
  d->t=*t;d->frame=h;d->cursor=(h-1)*n+1;
  for(unsigned i=0;i<SP_N;i++)d->tail[i]=0;
  sp_mdct(d,h-1);sp_mdct(d,h);
  d->smooth_a=d->smooth_b=d->hop[0];
 }else{
  d->t=*t;d->frame=h-1;d->cursor=h*n;d->smooth_a=d->smooth_b=0;
 }
 while(d->cursor<target)(void)sp_next(d);
}
#endif
