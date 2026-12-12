/* SPDX-License-Identifier: GPL-3.0-only */
#include "fm1.h"
#include "bank.h"
#include "qr.h"
#include "lcd_aa_generated.h"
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
static uint16_t bg,fg,accent,muted,panel,orange;
static volatile uint32_t seek_slots[2];
/* Persist track number only, scoped to the exact validated audio bank.
 * Foma settings API owns the flash sector. Do not write from audio(). */
typedef struct {uint32_t magic,crc,count,track;} SavedTrack;
#define SP_SELECTION_MAGIC 0x31544c53u
#define SP_SELECTION_DELAY 250u
static uint32_t saved_track,pending_track,pending_since,save_attempted;
static volatile uint32_t released_track;
static uint32_t restore_track(void){
 SavedTrack s;
 if(bank.count&&settings_load(&s,sizeof s)==0&&s.magic==SP_SELECTION_MAGIC&&
    s.crc==sp_u32(bank.bytes+12)&&s.count==bank.count&&s.track<bank.count)return s.track;
 return 0;
}
static void service_selection(uint32_t now){
 if(!bank.count)return;
 if(selected!=pending_track){pending_track=selected;pending_since=now;save_attempted=0;}
 if(selected==saved_track){released_track=selected;return;}
 /* Music waits at a track boundary until released; soundboard never waits
  * for flash and is persisted only once playback is idle. */
 if(shown_play||(mode&&playing_req)||save_attempted)return;
 if(!playing_req&&now-pending_since<SP_SELECTION_DELAY)return;
 SavedTrack s={SP_SELECTION_MAGIC,sp_u32(bank.bytes+12),bank.count,selected};
 save_attempted=1;
 if(settings_save(&s,sizeof s)==0)saved_track=selected;
 /* A flash error must not prevent playback or cause continuous erase retries. */
 released_track=selected;
}
typedef struct {uint32_t last;int32_t direction;} SeekAccel;
static SeekAccel seek_accel;
/* LOTUS 39 acceleration: normalize elapsed time by accumulated detents.
 * Large first/reversal batches still count in full, never wrap or collapse. */
static int32_t seek_accelerated(SeekAccel*s,int32_t d,uint32_t now){
 if(!d)return 0;d=sp_clamp(d,-1000,1000);int32_t direction=d>0?1:-1;unsigned count=(unsigned)(d>0?d:-d),dt=now-s->last,step=1;
 if(s->direction==direction&&dt<300u){unsigned per=dt/count;step=per<18?8:per<36?4:per<75?2:1;}
 else if(count>1&&s->direction==direction)step=count>=8?8:count>=4?4:2;
 s->last=now;s->direction=direction;return d*(int32_t)step;
}
static unsigned last_bar=~0u,last_sec=~0u,title_epoch,last_title=~0u;
static unsigned slen(const char*s){unsigned n=0;while(s[n])n++;return n;}
static uint16_t blend(uint16_t base,uint16_t color,unsigned a){if(a>=15)return color;if(!a)return base;unsigned r=(((base>>11)&31)*(15-a)+((color>>11)&31)*a+7)/15,g=(((base>>5)&63)*(15-a)+((color>>5)&63)*a+7)/15,b=((base&31)*(15-a)+(color&31)*a+7)/15;return (uint16_t)(r<<11|g<<5|b);}
static const LCDGlyph* glyph(const LCDGlyph *font,unsigned char c){for(unsigned i=0;lcd_chars[i];i++)if((unsigned char)lcd_chars[i]==c)return font+i;return font;}
static unsigned measure(const LCDGlyph *font,const char*s){unsigned n=0;for(;*s;s++)n+=glyph(font,(unsigned char)*s)->adv;return n;}
static unsigned coverage(const LCDGlyph*g,unsigned x,unsigned y){unsigned i=y*g->w+x;return (lcd_pixels[g->off+i/2]>>((i&1)*4))&15u;}
static void label(int x,int baseline,const char*s,uint16_t color,const LCDGlyph *font){for(;*s;s++){const LCDGlyph*g=glyph(font,(unsigned char)*s);for(unsigned y=0;y<g->h;y++){unsigned k=0;while(k<g->w){unsigned a=coverage(g,k,y),start=k++;while(k<g->w&&coverage(g,k,y)==a)k++;if(a)rect(x+g->x+(int)start,baseline+g->y+(int)y,k-start,1,blend(bg,color,a));}}x+=g->adv;}}
static void right(int x,int y,const char*s,uint16_t color,const LCDGlyph*font){label(x-(int)measure(font,s),y,s,color,font);}
static void center(int y,const char*s,uint16_t color,const LCDGlyph*font){label((240-(int)measure(font,s))/2,y,s,color,font);}
static unsigned marquee(unsigned w,uint32_t ms){if(w<=210)return 0;unsigned cycle=w+36,period=1000+cycle*40,t=ms%period;return t<1000?0:(t-1000)/40;}
static unsigned title_alpha(const SPTrack*t,unsigned x,unsigned y){if(x>=t->bitmap_width)return 0;if(bank.bitmap==1){if(y>=20)return 0;return (t->bitmap[y*27+x/8]&(1u<<(x%8)))?15:0;}if(bank.bitmap==3)return (t->bitmap[2+x*12+y/2]>>((y&1)*4))&15u;return 5*((t->bitmap[2+x*6+y/4]>>((y&3)*2))&3u);}
static void bitmap(const SPTrack*t,unsigned off){unsigned w=t->bitmap_width,cycle=w+36;rect(14,143,210,24,bg);for(unsigned y=0;y<24;y++){unsigned x=0;while(x<210){unsigned a=title_alpha(t,w<=210?x:(x+off)%cycle,y),start=x++;while(x<210&&title_alpha(t,w<=210?x:(x+off)%cycle,y)==a)x++;if(a)rect(14+start,143+y,x-start,1,blend(bg,fg,a));}}}
static void request_position(uint32_t t,int start,uint32_t p){if(!bank.count)return;selected=t%bank.count;playing_req=start;seq=(seq+1)&0x00ffffffu;seek_slots[seq&1u]=p;command=(seq<<8)|selected;}
static void select_track(uint32_t t,int start){seek_accel.direction=0;request_position(t,start,0);}
static void seek_by(int32_t d){SPTrack info;if(!d||!sp_track(&bank,selected,&info))return;uint32_t cur=ack==command?shown_pos:seek_slots[(command>>8)&1u];int64_t target=(int64_t)cur+(int64_t)d*info.rate;if(target<0)target=0;if(target>=(int64_t)info.samples)target=info.samples-1;request_position(selected,playing_req,(uint32_t)target);}
static void move(int32_t d){if(!bank.count)return;int32_t t=(int32_t)selected+d%(int32_t)bank.count;if(t<0)t+=(int32_t)bank.count;select_track((uint32_t)t,playing_req!=0);}
static void begin_at(uint32_t t,uint32_t p){SPTrack info;if(!sp_track(&bank,t,&info)){playing=0;return;}track=t;if(p>=info.samples)p=info.samples-1;sp_seek(&dec,&info,p);pos=p;phase=0;a=sp_next(&dec);b=p+1<info.samples?sp_next(&dec):a;shown_track=t;shown_pos=p;ended=0;}
static void begin(uint32_t t){begin_at(t,0);}
static void txttime(char*s,uint32_t n){uint32_t m=n/60;if(m>999)m=999;unsigned k=0;if(m>=100)s[k++]='0'+m/100;if(m>=10)s[k++]='0'+m/10%10;s[k++]='0'+m%10;s[k++]=':';s[k++]='0'+n%60/10;s[k++]='0'+n%10;s[k]=0;}
static void num2(char*s,uint32_t n){unsigned i=0;if(n>=100)s[i++]='0'+n/100;s[i++]='0'+n/10%10;s[i++]='0'+n%10;s[i]=0;}
static void title_ascii(char *s,const uint8_t*p){unsigned n=0,j=0;while(j<47&&p[j]&&n<26){uint8_t c=p[j++];if(c<128){s[n++]=c>=32&&c<=126?(char)c:' ';}else{if((c&0xc0)!=0x80)s[n++]='?';}}s[n]=0;}
static void draw_qr(void){clear(bg);label(14,26,"SENPAI PLAYER",orange,lcd_brand);int scale=4,side=QR_N*scale,x=(240-side)/2,y=32;rect(x,y,side,side,WHITE);for(int j=0;j<QR_N;j++)for(int i=0;i<QR_N;i++)if(sp_qr[j*QR_N+i])rect(x+i*scale,y+j*scale,scale,scale,BLACK);center(201,bank.error?"BANK ERROR":bank.count?"SCAN TO MANAGE":"NO AUDIO LOADED",accent,lcd_state);if(bank.error){char msg[]="ERROR E0 - REINSTALL";msg[7]='0'+bank.error;center(222,msg,muted,lcd_small);}else center(222,bank.count?"HOME / GLO : BACK":"ADD AUDIO VIA WEB",muted,lcd_small);}
static void draw(void){
 uint32_t q=show_qr||!bank.count;if(q){if(old_qr!=q)draw_qr();old_qr=q;return;}
 uint32_t t=ack==command?shown_track:selected,p=ack==command?shown_pos:seek_slots[(command>>8)&1u],on=playing_req&&shown_play;SPTrack x;if(!sp_track(&bank,t,&x))return;
 uint32_t width=(uint32_t)(((uint64_t)p*212)/x.samples),bars=(uint32_t)(((uint64_t)p*32)/x.samples);if(width>212)width=212;if(bars>32)bars=32;
 if(old_qr||old_track!=t||old_mode!=mode||old_repeat!=repeat){
  clear(bg);label(14,26,"SENPAI PLAYER",orange,lcd_brand);char n[12];num2(n,t+1);unsigned k=slen(n);n[k++]='/';num2(n+k,bank.count);right(226,26,n,muted,lcd_small);
  rect(14,45,212,94,panel);if(!x.bitmap){char title[27];title_ascii(title,x.title);label(14,163,title,fg,lcd_brand);}
  char s[40];const char*kind=mode?"SOUNDBOARD":"MUSIC";unsigned z=0;while(*kind)s[z++]=*kind++;s[z++]=' ';s[z++]=(char)0xb7;s[z++]=' ';const char*rate=x.rate==6000?"6 kHz":x.rate==8000?"8 kHz":x.rate==10000?"10 kHz":x.rate==12000?"12 kHz":x.rate==16000?"16 kHz":"22.05 kHz";while(*rate)s[z++]=*rate++;s[z]=0;label(14,181,s,muted,lcd_small);right(226,181,mode?"ONESHOT":repeat==1?"REPEAT":repeat==2?"ALL":"ONCE",muted,lcd_small);
  txttime(s,x.samples/x.rate);right(226,211,s,accent,lcd_small);
  old_pos=old_play=last_bar=last_sec=last_title=~0u;title_epoch=millis();old_track=t;old_mode=mode;old_repeat=repeat;old_qr=0;for(int i=0;i<KEY_COUNT;i++)led_key(i,(uint32_t)i==t%27);
 }
 if(last_bar!=bars){for(unsigned j=0;j<32;j++){if(last_bar!=~0u&&(j<last_bar)==(j<bars))continue;int h=(x.wave[j]*75+127)/255;if(h<3)h=3;rect(20+(j*63+5)/10,92-h/2,4,h,j<bars?accent:0x530d);}last_bar=bars;}
 if(old_pos!=width){old_pos=width;rect(14,196,212,4,0x3a08);if(width)rect(14,196,width,4,accent);}
 if(last_sec!=p/x.rate){last_sec=p/x.rate;rect(14,202,75,12,bg);char s[10];txttime(s,last_sec);label(14,211,s,accent,lcd_small);}
 if(old_play!=on){old_play=on;rect(14,215,212,21,bg);center(232,on?"PLAYING":"STOPPED",on?accent:orange,lcd_state);led_button(BTN_PLAY,on);}
 if(x.bitmap){unsigned off=bank.bitmap>=2?marquee(x.bitmap_width,millis()-title_epoch):0;if(last_title!=off){bitmap(&x,off);last_title=off;}}
}
void setup(void){ready=0;bg=0x0000;fg=0xffff;accent=0x9f20;orange=RGB(255,92,0);muted=0x9d35;panel=0x18c3;sp_open(&bank,runtime_bank,senpai_bank_size);mode=mode_req=bank.mode;repeat=repeat_req=0;playing_req=0;show_qr=0;seq=0;command=ack=0;seen=~0u;shown_track=shown_pos=shown_play=ended=0;
 selected=track=phase=pos=playing=0;old_qr=~0u;last_draw=0;
 saved_track=released_track=pending_track=restore_track();pending_since=millis();save_attempted=0;
 if(bank.count)select_track(saved_track,0);draw();ready=1;}
/* Read-only bank status over USB MIDI CC, channel 16. No transport or flash changes. */
static void bank_status(void){uint8_t s,a,b;for(unsigned i=0;i<16&&midi_read(&s,&a,&b);i++){if(s!=0xbfu||a!=119u)continue;uint32_t crc=bank.error?0:sp_u32(bank.bytes+12);midi_send(0xbf,110,b);midi_send(0xbf,111,bank.error);midi_send(0xbf,112,bank.count&127u);midi_send(0xbf,113,bank.count>>7);for(unsigned j=0;j<5;j++)midi_send(0xbf,114+j,(crc>>(7*j))&127u);midi_send(0xbf,119,b);}}
void loop(void){if(!ready)return;bank_status();uint32_t now=millis();if(ack==command){selected=shown_track;if(ended)playing_req=0;}if(button_pressed(BTN_GLO)){show_qr^=1;old_qr=~0u;}if(button_pressed(BTN_HOME)){if(show_qr){show_qr=0;old_qr=~0u;}else select_track(selected,0);}if(!bank.count){draw();return;}if(show_qr){service_selection(now);draw();return;}if(button_pressed(BTN_SEL)){mode^=1;mode_req=mode;select_track(selected,0);}int32_t d=encoder(ENC_SELECT)+encoder(ENC_PRESETS)+encoder(ENC_ALGORITHM);if(button_pressed(BTN_OCT_UP))d++;if(button_pressed(BTN_OCT_DOWN))d--;if(d)move(d);int32_t seek=encoder(ENC_KNOB1);if(seek&&!mode)seek_by(seek_accelerated(&seek_accel,seek,now));for(int i=0;i<KEY_COUNT;i++)if(key_pressed(i)){uint32_t t=mode?(selected/27u)*27u+(uint32_t)i:(uint32_t)i;if(t<bank.count)select_track(t,mode?1:playing_req);}if(button_pressed(BTN_PLAY)){if(playing_req){playing_req=0;}else if(ended){select_track(selected,1);}else playing_req=1;}if(button_pressed(BTN_REC))select_track(selected,playing_req);if(button_pressed(BTN_SEQ)){repeat=(repeat+1)%3;repeat_req=repeat;}service_selection(now);if(now-last_draw>=40){last_draw=now;draw();}}
void audio(int32_t*out,uint32_t frames){if(!ready||!bank.count)return;uint32_t r=command;if(r!=seen){uint32_t p=seek_slots[(r>>8)&1u];if(r!=command)return;seen=r;begin_at(r&255u,p);ack=r;}playing=playing_req;if((ended&&playing)||(!mode_req&&track!=released_track)){playing=0;}for(uint32_t i=0;i<frames&&playing;i++){int32_t x=a+(b-a)*(int32_t)(phase*256u/SAMPLE_RATE)/256;out[2*i]+=x/2;out[2*i+1]+=x/2;phase+=dec.t.rate;if(phase>=SAMPLE_RATE){phase-=SAMPLE_RATE;pos++;a=b;if(pos+1<dec.t.samples)b=sp_next(&dec);else b=a;if(pos>=dec.t.samples){if(!mode_req&&repeat_req){begin(repeat_req==1?track:(track+1)%bank.count);if(track!=released_track)playing=0;}else{playing=0;ended=1;}}}}shown_track=track;shown_pos=pos;shown_play=playing;}
