#include <assert.h>
#include <stdio.h>
#include <string.h>
#define SP_TEST_BANK "testbank.h"
#include "../src/main.c"
static int btn=-1,key=-1,enc[7];static uint32_t tm;
uint32_t millis(void){return tm+=10;}int32_t encoder(int n){int x=enc[n];enc[n]=0;return x;}int button_pressed(int n){if(n==btn){btn=-1;return 1;}return 0;}int key_pressed(int n){if(n==key){key=-1;return 1;}return 0;}void clear(uint16_t c){(void)c;}void rect(int a,int b,int c,int d,uint16_t e){(void)a;(void)b;(void)c;(void)d;(void)e;}int text(int x,int y,const char*s,uint16_t c,int f){(void)y;(void)c;(void)f;return x+8*strlen(s);}void led_key(int a,int b){(void)a;(void)b;}void led_button(int a,int b){(void)a;(void)b;}
static int32_t out[512];static int block(void){memset(out,0,sizeof out);audio(out,256);int nz=0;for(int i=0;i<512;i+=2){assert(out[i]==out[i+1]);nz|=out[i]!=0;}return nz;}
static void press(int b){btn=b;loop();block();}static void trigger(int k){key=k;loop();block();}
int main(void){assert(!block());setup();assert(bank.count==5);block();assert(playing&&track==0);press(BTN_HOME);assert(!playing&&pos==0&&!block());press(BTN_OCT_UP);assert(!playing&&track==1&&pos==0&&!block());press(BTN_PLAY);assert(playing&&pos>0);press(BTN_OCT_UP);assert(playing&&track==2);press(BTN_PLAY);assert(!playing);unsigned hold=pos;assert(!block()&&pos==hold);press(BTN_PLAY);assert(playing&&pos>hold);press(BTN_SEL);assert(mode==1&&!playing);trigger(4);assert(track==4&&playing);for(int i=0;i<20;i++)block();unsigned p=pos;trigger(4);assert(playing&&pos<p);for(int i=0;i<500&&playing;i++)block();assert(!playing&&ended);loop();assert(!playing_req);press(BTN_PLAY);assert(playing);press(BTN_HOME);assert(!playing&&!block());press(BTN_GLO);assert(show_qr);press(BTN_GLO);assert(!show_qr);puts("PASS transport: boot autoplay, stopped selection, playing selection, pause/resume, soundboard retrigger, natural end, stop, QR");}
