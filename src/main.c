/* SPDX-License-Identifier: GPL-3.0-only */
#include "fm1.h"
#include "bank.h"
#include "qr.h"
#include "lcd_font.h"
#ifdef SP_TEST_BANK
#include SP_TEST_BANK
#else
#include "bank_slot.h"
#endif
static SPBank bank;
/* Volatile pointer load prevents folding a post-link-patched bank into the empty template. */
static const uint8_t *volatile runtime_bank=senpai_bank;
static SPDecoder dec;
static volatile uint32_t ready,command,ack,playing_req,mode_req,repeat_req,shown_track,shown_pos,shown_play;
static volatile uint32_t ended;
static uint32_t seq,selected,mode,repeat,show_qr,seen=~0u,track,phase,pos,playing;
static int32_t a,b;
static uint32_t last_draw,old_track=~0u,old_pos=~0u,old_play=~0u,old_mode=~0u,old_qr=~0u,old_repeat=~0u;
static uint16_t bg,fg,accent,muted,panel;
static unsigned last_bar=~0u,last_sec=~0u;
static unsigned slen(const char*s){unsigned n=0;while(s[n])n++;return n;}
static void label(int x,int y,const char*s,uint16_t color){for(;*s;s++,x+=8){unsigned c=(unsigned char)*s;if(c<32||c>126)c=63;for(unsigned j=0;j<16;j++){uint8_t r=lcd_font[(c-32)*16+j];for(unsigned k=0;k<8;k++)if(r&(1u<<k))rect(x+k,y+j,1,1,color);}}}
static void right(int x,int y,const char*s,uint16_t color){label(x-8*slen(s),y,s,color);}
static void center(int y,const char*s,uint16_t color){label((240-8*slen(s))/2,y,s,color);}
static void bitmap(const uint8_t*b){for(unsigned y=0;y<20;y++)for(unsigned x=0;x<216;x++)if(b[y*27+x/8]&(1u<<(x%8)))rect(12+x,139+y,1,1,0xffff);}
static void select_track(uint32_t t,int start){if(!bank.count)return;selected=t%bank.count;playing_req=start;seq=(seq+1)&0x00ffffffu;command=(seq<<8)|selected;}
static void move(int32_t d){if(!bank.count)return;int32_t t=(int32_t)selected+d%(int32_t)bank.count;if(t<0)t+=(int32_t)bank.count;select_track((uint32_t)t,playing_req!=0);}
static void begin(uint32_t t){SPTrack info;if(!sp_track(&bank,t,&info)){playing=0;return;}track=t;sp_start(&dec,&info);pos=phase=0;a=sp_next(&dec);b=info.samples>1?sp_next(&dec):a;shown_track=t;shown_pos=0;ended=0;}
static void txttime(char*s,uint32_t n){uint32_t m=n/60;if(m>999)m=999;unsigned k=0;if(m>=100)s[k++]='0'+m/100;if(m>=10)s[k++]='0'+m/10%10;s[k++]='0'+m%10;s[k++]=':';s[k++]='0'+n%60/10;s[k++]='0'+n%10;s[k]=0;}
static void num2(char*s,uint32_t n){unsigned i=0;if(n>=100)s[i++]='0'+n/100;s[i++]='0'+n/10%10;s[i++]='0'+n%10;s[i]=0;}
static void title_ascii(char *s,const uint8_t*p){unsigned n=0,j=0;while(j<47&&p[j]&&n<26){uint8_t c=p[j++];if(c<128){s[n++]=c>=32&&c<=126?(char)c:' ';}else{if((c&0xc0)!=0x80)s[n++]='?';}}s[n]=0;}
static void draw_qr(void){clear(bg);text(12,8,"SENPAI PLAYER",accent,FONT_SMALL);int scale=4,side=QR_N*scale,x=(240-side)/2,y=30;rect(x,y,side,side,WHITE);for(int j=0;j<QR_N;j++)for(int i=0;i<QR_N;i++)if(sp_qr[j*QR_N+i])rect(x+i*scale,y+j*scale,scale,scale,BLACK);text(12,190,bank.error?"BANK ERROR":bank.count?"SCAN TO MANAGE":"NO AUDIO LOADED",fg,FONT_SMALL);if(bank.error){char msg[]="ERROR E0 - REINSTALL";msg[7]='0'+bank.error;text(12,215,msg,muted,FONT_SMALL);}else text(12,215,bank.count?"HOME / GLO : BACK":"ADD AUDIO VIA WEB",muted,FONT_SMALL);}
static void draw(void){
 uint32_t q=show_qr||!bank.count;if(q){if(old_qr!=q)draw_qr();old_qr=q;return;}
 uint32_t t=ack==command?shown_track:selected,p=ack==command?shown_pos:0,on=playing_req&&shown_play;SPTrack x;if(!sp_track(&bank,t,&x))return;
 uint32_t width=(uint32_t)(((uint64_t)p*216)/x.samples),bars=(uint32_t)(((uint64_t)p*32)/x.samples);if(width>216)width=216;if(bars>32)bars=32;
 if(old_qr||old_track!=t||old_mode!=mode||old_repeat!=repeat){
  clear(bg);label(12,8,"SENPAI PLAYER",accent);char n[12];num2(n,t+1);unsigned k=slen(n);n[k++]='/';num2(n+k,bank.count);right(228,8,n,accent);
  label(12,28,mode?"SOUNDBOARD":"MUSIC",muted);right(228,28,repeat==1?"REPEAT":repeat==2?"ALL":"ONCE",muted);
  rect(12,50,216,79,panel);
  if(x.bitmap)bitmap(x.bitmap);else{char title[27];title_ascii(title,x.title);label(12,139,title,fg);}
  label(12,163,x.rate==6000?"6 kHz":x.rate==8000?"8 kHz":x.rate==12000?"12 kHz":x.rate==16000?"16 kHz":"22.05 kHz",muted);
  char s[10];txttime(s,x.samples/x.rate);right(228,194,s,accent);
  old_pos=old_play=last_bar=last_sec=~0u;old_track=t;old_mode=mode;old_repeat=repeat;old_qr=0;for(int i=0;i<KEY_COUNT;i++)led_key(i,(uint32_t)i==t%27);
 }
 if(last_bar!=bars){for(unsigned j=0;j<32;j++){if(last_bar!=~0u&&(j<last_bar)==(j<bars))continue;int h=2+x.wave[j]*65/255;rect(18+j*6,89-h/2,4,h,j<bars?accent:0x4249);}last_bar=bars;}
 if(old_pos!=width){old_pos=width;rect(12,185,216,4,0x2945);if(width)rect(12,185,width,4,accent);}
 if(last_sec!=p/x.rate){last_sec=p/x.rate;rect(12,194,72,16,bg);char s[10];txttime(s,last_sec);label(12,194,s,accent);}
 if(old_play!=on){old_play=on;rect(12,220,216,16,bg);center(220,on?"PLAYING":"STOPPED",accent);led_button(BTN_PLAY,on);}
}
void setup(void){ready=0;bg=0x0000;fg=0xffff;accent=0xc7e8;muted=0x9cd3;panel=0x10a2;sp_open(&bank,runtime_bank,senpai_bank_size);mode=mode_req=bank.mode;repeat=repeat_req=0;playing_req=0;show_qr=0;if(bank.count)select_track(0,mode==0);draw();ready=1;}
/* Read-only bank status over USB MIDI CC, channel 16. No transport or flash changes. */
static void bank_status(void){uint8_t s,a,b;for(unsigned i=0;i<16&&midi_read(&s,&a,&b);i++){if(s!=0xbfu||a!=119u)continue;uint32_t crc=bank.error?0:sp_u32(bank.bytes+12);midi_send(0xbf,110,b);midi_send(0xbf,111,bank.error);midi_send(0xbf,112,bank.count&127u);midi_send(0xbf,113,bank.count>>7);for(unsigned j=0;j<5;j++)midi_send(0xbf,114+j,(crc>>(7*j))&127u);midi_send(0xbf,119,b);}}
void loop(void){if(!ready)return;bank_status();uint32_t now=millis();if(ack==command){selected=shown_track;if(ended)playing_req=0;}if(button_pressed(BTN_GLO)){show_qr^=1;old_qr=~0u;}if(button_pressed(BTN_HOME)){if(show_qr){show_qr=0;old_qr=~0u;}else select_track(selected,0);}if(!bank.count){draw();return;}if(show_qr){draw();return;}if(button_pressed(BTN_SEL)){mode^=1;mode_req=mode;select_track(selected,0);}int32_t d=encoder(ENC_SELECT)+encoder(ENC_PRESETS)+encoder(ENC_ALGORITHM);if(button_pressed(BTN_OCT_UP))d++;if(button_pressed(BTN_OCT_DOWN))d--;if(d)move(d);for(int i=0;i<KEY_COUNT;i++)if(key_pressed(i)){uint32_t t=mode?(selected/27u)*27u+(uint32_t)i:(uint32_t)i;if(t<bank.count)select_track(t,mode?1:playing_req);}if(button_pressed(BTN_PLAY)){if(playing_req){playing_req=0;}else if(ended){select_track(selected,1);}else playing_req=1;}if(button_pressed(BTN_REC))select_track(selected,playing_req);if(button_pressed(BTN_SEQ)){repeat=(repeat+1)%3;repeat_req=repeat;}if(now-last_draw>=100){last_draw=now;draw();}}
void audio(int32_t*out,uint32_t frames){if(!ready||!bank.count)return;uint32_t r=command;if(r!=seen){seen=r;begin(r&255u);ack=r;}playing=playing_req;if(ended&&playing){playing=0;}for(uint32_t i=0;i<frames&&playing;i++){int32_t x=a+(b-a)*(int32_t)(phase*256u/SAMPLE_RATE)/256;out[2*i]+=x/2;out[2*i+1]+=x/2;phase+=dec.t.rate;if(phase>=SAMPLE_RATE){phase-=SAMPLE_RATE;pos++;a=b;if(pos+1<dec.t.samples)b=sp_next(&dec);else b=a;if(pos>=dec.t.samples){if(!mode_req&&repeat_req){begin(repeat_req==1?track:(track+1)%bank.count);}else{playing=0;ended=1;}}}}shown_track=track;shown_pos=pos;shown_play=playing;}
