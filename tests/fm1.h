#pragma once
#include <stdint.h>
#define SAMPLE_RATE 44100u
#define KEY_COUNT 27
#define WHITE 65535u
#define BLACK 0u
#define RGB(r,g,b) ((uint16_t)(((r)>>3)<<11|((g)>>2)<<5|((b)>>3)))
enum{BTN_OCT_DOWN,BTN_OCT_UP,BTN_FX,BTN_SEL,BTN_ENV,BTN_LFO,BTN_EDIT,BTN_GLO,BTN_HOME,BTN_SAVE,BTN_ARP,BTN_SEQ,BTN_PLAY,BTN_REC};enum{ENC_SELECT,ENC_ALGORITHM,ENC_KNOB1,ENC_KNOB2,ENC_KNOB3,ENC_KNOB4,ENC_PRESETS};enum{FONT_SMALL,FONT_BIG};
uint32_t millis(void);int32_t encoder(int);int button_pressed(int);int key_pressed(int);void clear(uint16_t);void rect(int,int,int,int,uint16_t);int text(int,int,const char*,uint16_t,int);void led_key(int,int);void led_button(int,int);
int midi_read(uint8_t*,uint8_t*,uint8_t*);void midi_send(uint8_t,uint8_t,uint8_t);

int settings_load(void*,uint32_t);int settings_save(const void*,uint32_t);
