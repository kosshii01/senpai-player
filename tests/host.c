#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <string.h>
#include "../src/bank.h"
static unsigned char data[SP_CAP];
int main(int argc,char**argv){assert(argc==2||argc==3);char path[512];snprintf(path,sizeof path,"%s/%s.spb",argv[1],argc==3?argv[2]:"fixture");FILE*f=fopen(path,"rb");assert(f);size_t n=fread(data,1,sizeof data,f);fclose(f);SPBank b;if(argc==3&&(!strcmp(argv[2],"bad-rank")||!strcmp(argv[2],"bad-scroll")||!strcmp(argv[2],"bad-vbr"))){assert(!sp_open(&b,data,n));puts("PASS malformed combinatorial rank with correct outer CRC rejected");return 0;}assert(sp_open(&b,data,n)&&b.count==(argc==3&&!strcmp(argv[2],"legacy")?3:argc==3&&!strcmp(argv[2],"vbr")?2:6));for(unsigned i=0;i<b.count;i++){SPTrack t;SPDecoder d;assert(sp_track(&b,i,&t));sp_start(&d,&t);snprintf(path,sizeof path,"%s/%s.pcm",argv[1],t.title);f=fopen(path,"rb");assert(f);for(unsigned j=0;j<t.samples;j++){int16_t ref;assert(fread(&ref,2,1,f)==1);int32_t v=sp_next(&d);if(v!=ref){fprintf(stderr,"%u/%u: %d != %d\n",i,j,v,ref);return 1;}}assert(sp_next(&d)==0);for(unsigned j=0;j<t.samples;j+=113){sp_seek(&d,&t,j);assert(fseek(f,(long)j*2,SEEK_SET)==0);for(unsigned k=0;k<5&&j+k<t.samples;k++){int16_t v;assert(fread(&v,2,1,f)==1);assert(sp_next(&d)==v);}}fclose(f);}data[n-1]^=1;assert(!sp_open(&b,data,n));puts("PASS: byte-exact browser/C decoded samples; CRC rejection");return 0;}
