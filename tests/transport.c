#include <assert.h>
#include <stdio.h>
#include <string.h>
#ifdef SP_PATCH_TEST
#include "main.c"
#else
#define SP_TEST_BANK "testbank.h"
#include "../src/main.c"
#endif
#include <stdlib.h>
static int btn=-1,key=-1,enc[7];static uint32_t tm;static uint16_t framebuf[240][240];
uint32_t millis(void){return tm+=10;}int32_t encoder(int n){int x=enc[n];enc[n]=0;return x;}int button_pressed(int n){if(n==btn){btn=-1;return 1;}return 0;}int key_pressed(int n){if(n==key){key=-1;return 1;}return 0;}void clear(uint16_t c){for(int y=0;y<240;y++)for(int x=0;x<240;x++)framebuf[y][x]=c;}void rect(int a,int b,int c,int d,uint16_t e){for(int y=b;y<b+d;y++)for(int x=a;x<a+c;x++)if(x>=0&&x<240&&y>=0&&y<240)framebuf[y][x]=e;}int text(int x,int y,const char*s,uint16_t c,int f){(void)y;(void)c;(void)f;return x+8*strlen(s);}void led_key(int a,int b){(void)a;(void)b;}void led_button(int a,int b){(void)a;(void)b;}
static SavedTrack flash_selection;static int has_selection,save_calls,fail_save;
int settings_load(void*p,uint32_t n){if(!has_selection||n!=sizeof flash_selection)return -1;memcpy(p,&flash_selection,n);return 0;}
int settings_save(const void*p,uint32_t n){assert(!shown_play&&n==sizeof flash_selection);save_calls++;if(fail_save)return -1;memcpy(&flash_selection,p,n);has_selection=1;return 0;}
static int query=-1,reply[10],replies;
int midi_read(uint8_t*s,uint8_t*a,uint8_t*b){if(query<0)return 0;*s=0xbf;*a=119;*b=query;query=-1;return 1;}
void midi_send(uint8_t s,uint8_t a,uint8_t b){assert(s==0xbf&&a>=110&&a<=119&&replies<10);assert(a==110+replies);reply[replies++]=b;}
static void check_status(void){query=42;replies=0;loop();assert(replies==10&&reply[0]==42&&reply[9]==42&&reply[1]==bank.error&&reply[2]+128*reply[3]==bank.count);uint32_t c=0;for(unsigned j=0;j<5;j++)c|=(uint32_t)reply[4+j]<<(7*j);assert(c==(bank.error?0:sp_u32(bank.bytes+12)));}
static int32_t out[512];static int block(void){memset(out,0,sizeof out);audio(out,256);int nz=0;for(int i=0;i<512;i+=2){assert(out[i]==out[i+1]);nz|=out[i]!=0;}return nz;}
static void press(int b){btn=b;loop();block();if(playing_req&&!mode&&!shown_play&&!ended&&track!=released_track){loop();block();}}static void trigger(int k){key=k;loop();block();}
#ifdef SP_PATCH_TEST
static void save_frame(const char*path){
 FILE*f=fopen(path,"wb");assert(f);fprintf(f,"P6\n240 240\n255\n");
 for(int y=0;y<240;y++)for(int x=0;x<240;x++){uint16_t c=framebuf[y][x];unsigned char rgb[3]={(unsigned char)(((c>>11)&31)*255/31),(unsigned char)(((c>>5)&63)*255/63),(unsigned char)((c&31)*255/31)};assert(fwrite(rgb,1,3,f)==3);}
 assert(fclose(f)==0);
}
#endif
int main(int argc,char**argv){assert(!block());setup();check_status();
#ifdef SP_PATCH_TEST
assert((argc==3||argc==4)&&bank.count==(unsigned)atoi(argv[1])&&bank.error==(unsigned)atoi(argv[2]));
 if(argc==4){assert(bank.count==1&&!bank.error);block();enc[ENC_KNOB1]=58;loop();assert(!block()&&!playing&&pos==58*dec.t.rate);press(BTN_SEQ);press(BTN_SEQ);draw();char path[1024];snprintf(path,sizeof path,"%s-stopped.ppm",argv[3]);save_frame(path);press(BTN_PLAY);draw();assert(playing);snprintf(path,sizeof path,"%s-playing.ppm",argv[3]);save_frame(path);puts("PASS rendered actual firmware framebuffer, stopped and playing");return 0;}if(bank.count!=6){assert(!block());assert(!playing&&pos==0);puts("PASS post-link patched bank boot and MIDI status");return 0;}
#endif
SeekAccel sa={0};assert(seek_accelerated(&sa,1,1000)==1);assert(seek_accelerated(&sa,1,1100)==1);assert(seek_accelerated(&sa,2,1120)==16);assert(seek_accelerated(&sa,30,1160)==240);assert(seek_accelerated(&sa,-1,1170)==-1);assert(bank.count==6);assert(!block()&&!playing&&track==0&&pos==0);assert(framebuf[0][0]==0&&framebuf[45][14]==0x18c3);assert(save_calls==0);assert(framebuf[92][20]==0x530d&&framebuf[92][215]==0x530d);assert(marquee(200,4000)==0&&marquee(400,1040)==1&&marquee(400,1000+436*40)==0);if(bank.bitmap==2){SPTrack x;assert(sp_track(&bank,0,&x)&&x.bitmap_width==400);assert(framebuf[143][14]==blend(bg,fg,5));unsigned prev=last_title;tm+=1200;draw();assert(last_title>prev);assert(framebuf[143][14]!=blend(bg,fg,5));}enc[ENC_KNOB1]=1;loop();assert(!block()&&!playing&&pos==dec.t.rate);enc[ENC_KNOB1]=-1;loop();assert(!block()&&pos==0);press(BTN_PLAY);assert(playing&&pos>0);enc[ENC_KNOB1]=1;loop();block();assert(playing&&pos>=dec.t.rate);press(BTN_HOME);assert(!playing&&pos==0&&!block());press(BTN_OCT_UP);assert(!playing&&track==1&&pos==0&&!block());assert(save_calls==0);tm+=300;loop();assert(save_calls==1&&flash_selection.track==1);press(BTN_PLAY);assert(playing&&pos>0);press(BTN_OCT_UP);assert(playing&&track==2&&flash_selection.track==2&&save_calls==2);press(BTN_PLAY);assert(!playing);unsigned hold=pos;assert(!block()&&pos==hold);press(BTN_PLAY);assert(playing&&pos>hold);press(BTN_SEL);assert(mode==1&&!playing);trigger(4);assert(track==4&&playing);for(int i=0;i<20;i++)block();unsigned p=pos;trigger(4);assert(playing&&pos<p);for(int i=0;i<500&&playing;i++)block();assert(!playing&&ended);loop();assert(!playing_req);press(BTN_PLAY);assert(playing);press(BTN_HOME);assert(!playing&&!block());press(BTN_GLO);assert(show_qr);press(BTN_GLO);assert(!show_qr);tm+=300;loop();assert(has_selection&&flash_selection.track==4);
 int writes=save_calls;setup();assert(!block()&&!playing&&track==4&&pos==0&&save_calls==writes);
 press(BTN_SEQ);press(BTN_SEQ);press(BTN_PLAY);assert(playing);
 begin_at(track,dec.t.samples-1);phase=SAMPLE_RATE-dec.t.rate;block();
 assert(!playing&&track==5&&save_calls==writes);loop();block();assert(playing&&track==5&&flash_selection.track==5&&save_calls==writes+1);
 press(BTN_PLAY);assert(!playing);enc[ENC_KNOB1]=1;loop();block();tm+=300;loop();assert(save_calls==writes+1);
 flash_selection.crc^=1;setup();assert(!block()&&!playing&&track==0&&pos==0);
 fail_save=1;press(BTN_OCT_UP);press(BTN_PLAY);assert(playing&&track==1);writes=save_calls;
 for(int i=0;i<20;i++){loop();block();}assert(save_calls==writes);
 /* Short titles must not repeat in the trailing area. */
 uint8_t short_bitmap[14]={1,0,15};SPTrack title={0};title.bitmap=short_bitmap;title.bitmap_width=1;unsigned old_bitmap=bank.bitmap;bank.bitmap=3;bitmap(&title,0);assert(framebuf[143][14]==fg);for(int x=15;x<224;x++)assert(framebuf[143][x]==bg);bank.bitmap=old_bitmap;
 puts("PASS transport: silent boot, LCD colors, short title, seek, selection persistence, bank mismatch, repeat-all boundary, flash failure, soundboard, QR");}
