/* SPDX-License-Identifier: GPL-3.0-only */
#include "fm1.h"
#include "bank.h"
#include "qr.h"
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
static void select_track(uint32_t t,int start){if(!bank.count)return;selected=t%bank.count;playing_req=start;seq=(seq+1)&0x00ffffffu;command=(seq<<8)|selected;}
static void move(int32_t d){if(!bank.count)return;int32_t t=(int32_t)selected+d%(int32_t)bank.count;if(t<0)t+=(int32_t)bank.count;select_track((uint32_t)t,playing_req!=0);}
static void begin(uint32_t t){SPTrack info;if(!sp_track(&bank,t,&info)){playing=0;return;}track=t;sp_start(&dec,&info);pos=phase=0;a=sp_next(&dec);b=info.samples>1?sp_next(&dec):a;shown_track=t;shown_pos=0;ended=0;}
static void txttime(char*s,uint32_t n){uint32_t m=n/60;if(m>999)m=999;unsigned k=0;if(m>=100)s[k++]='0'+m/100;if(m>=10)s[k++]='0'+m/10%10;s[k++]='0'+m%10;s[k++]=':';s[k++]='0'+n%60/10;s[k++]='0'+n%10;s[k]=0;}
static void num2(char*s,uint32_t n){unsigned i=0;if(n>=100)s[i++]='0'+n/100;s[i++]='0'+n/10%10;s[i++]='0'+n%10;s[i]=0;}
static void title_ascii(char *s,const uint8_t*p){unsigned n=0,j=0;while(j<47&&p[j]&&n<26){uint8_t c=p[j++];if(c<128){s[n++]=c>=32&&c<=126?(char)c:' ';}else{if((c&0xc0)!=0x80)s[n++]='?';}}s[n]=0;}
static void draw_qr(void){clear(bg);text(12,8,"SENPAI PLAYER",accent,FONT_SMALL);int scale=4,side=QR_N*scale,x=(240-side)/2,y=30;rect(x,y,side,side,WHITE);for(int j=0;j<QR_N;j++)for(int i=0;i<QR_N;i++)if(sp_qr[j*QR_N+i])rect(x+i*scale,y+j*scale,scale,scale,BLACK);text(12,190,bank.error?"BANK ERROR":bank.count?"SCAN TO MANAGE":"NO AUDIO LOADED",fg,FONT_SMALL);if(bank.error){char msg[]="ERROR E0 - REINSTALL";msg[7]='0'+bank.error;text(12,215,msg,muted,FONT_SMALL);}else text(12,215,bank.count?"HOME / GLO : BACK":"ADD AUDIO VIA WEB",muted,FONT_SMALL);}
static void draw(void){uint32_t q=show_qr||!bank.count;if(q){if(old_qr!=q)draw_qr();old_qr=q;return;}uint32_t t=ack==command?shown_track:selected,p=ack==command?shown_pos:0,on=playing_req&&shown_play;SPTrack x;if(!sp_track(&bank,t,&x))return;uint32_t den=x.samples>10000000u?(x.samples>>4):x.samples;uint32_t num=x.samples>10000000u?(p>>4):p;uint32_t width=p>=x.samples?212u:num*212u/den;
 if(old_qr||old_track!=t||old_mode!=mode||old_repeat!=repeat){clear(bg);text(12,8,"SENPAI PLAYER",accent,FONT_SMALL);char n[5];num2(n,t+1);text(172,8,n,fg,FONT_SMALL);text(12,30,mode?"SOUNDBOARD":"MUSIC",muted,FONT_SMALL);text(145,30,repeat==1?"REPEAT":repeat==2?"ALL":"ONCE",muted,FONT_SMALL);rect(14,51,212,76,panel);for(unsigned j=0;j<32;j++){int h=2+x.wave[j]*64/255;rect(19+j*6,89-h/2,4,h,accent);}char title[27];title_ascii(title,x.title);text(14,139,title,fg,FONT_SMALL);old_pos=~0u;old_play=~0u;old_track=t;old_mode=mode;old_repeat=repeat;old_qr=0;for(int i=0;i<KEY_COUNT;i++)led_key(i,(uint32_t)i==t%27);}
 if(old_pos!=p){old_pos=p;rect(14,169,212,5,panel);rect(14,169,(int)width,5,accent);rect(14,181,212,17,bg);char s[10];txttime(s,p/x.rate);text(14,181,s,muted,FONT_SMALL);txttime(s,x.samples/x.rate);text(178,181,s,muted,FONT_SMALL);}
 if(old_play!=on){old_play=on;rect(14,207,212,25,bg);text(14,210,on?"PLAYING":"STOPPED",fg,FONT_SMALL);text(132,210,"GLO: QR",muted,FONT_SMALL);led_button(BTN_PLAY,on);}}
void setup(void){ready=0;bg=RGB(20,23,27);fg=RGB(238,242,244);accent=RGB(200,232,142);muted=RGB(154,164,174);panel=RGB(34,39,46);sp_open(&bank,runtime_bank,senpai_bank_size);mode=mode_req=bank.mode;repeat=repeat_req=0;playing_req=0;show_qr=0;if(bank.count)select_track(0,mode==0);draw();ready=1;}
/* Read-only bank status over USB MIDI CC, channel 16. No transport or flash changes. */
static void bank_status(void){uint8_t s,a,b;for(unsigned i=0;i<16&&midi_read(&s,&a,&b);i++){if(s!=0xbfu||a!=119u)continue;uint32_t crc=bank.error?0:sp_u32(bank.bytes+12);midi_send(0xbf,110,b);midi_send(0xbf,111,bank.error);midi_send(0xbf,112,bank.count&127u);midi_send(0xbf,113,bank.count>>7);for(unsigned j=0;j<5;j++)midi_send(0xbf,114+j,(crc>>(7*j))&127u);midi_send(0xbf,119,b);}}
void loop(void){if(!ready)return;bank_status();uint32_t now=millis();if(ack==command){selected=shown_track;if(ended)playing_req=0;}if(button_pressed(BTN_GLO)){show_qr^=1;old_qr=~0u;}if(button_pressed(BTN_HOME)){if(show_qr){show_qr=0;old_qr=~0u;}else select_track(selected,0);}if(!bank.count){draw();return;}if(show_qr){draw();return;}if(button_pressed(BTN_SEL)){mode^=1;mode_req=mode;select_track(selected,0);}int32_t d=encoder(ENC_SELECT)+encoder(ENC_PRESETS)+encoder(ENC_ALGORITHM);if(button_pressed(BTN_OCT_UP))d++;if(button_pressed(BTN_OCT_DOWN))d--;if(d)move(d);for(int i=0;i<KEY_COUNT;i++)if(key_pressed(i)){uint32_t t=mode?(selected/27u)*27u+(uint32_t)i:(uint32_t)i;if(t<bank.count)select_track(t,mode?1:playing_req);}if(button_pressed(BTN_PLAY)){if(playing_req){playing_req=0;}else if(ended){select_track(selected,1);}else playing_req=1;}if(button_pressed(BTN_REC))select_track(selected,playing_req);if(button_pressed(BTN_SEQ)){repeat=(repeat+1)%3;repeat_req=repeat;}if(now-last_draw>=100){last_draw=now;draw();}}
void audio(int32_t*out,uint32_t frames){if(!ready||!bank.count)return;uint32_t r=command;if(r!=seen){seen=r;begin(r&255u);ack=r;}playing=playing_req;if(ended&&playing){playing=0;}for(uint32_t i=0;i<frames&&playing;i++){int32_t x=a+(b-a)*(int32_t)(phase*256u/SAMPLE_RATE)/256;out[2*i]+=x/2;out[2*i+1]+=x/2;phase+=dec.t.rate;if(phase>=SAMPLE_RATE){phase-=SAMPLE_RATE;pos++;a=b;if(pos+1<dec.t.samples)b=sp_next(&dec);else b=a;if(pos>=dec.t.samples){if(!mode_req&&repeat_req){begin(repeat_req==1?track:(track+1)%bank.count);}else{playing=0;ended=1;}}}}shown_track=track;shown_pos=pos;shown_play=playing;}
