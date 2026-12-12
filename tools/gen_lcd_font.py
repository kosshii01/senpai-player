"""Generate small antialiased proportional UI font from local DejaVu Sans.
No font binaries distributed. Requires Pillow and local DejaVu Sans.
"""
from PIL import Image,ImageDraw,ImageFont
import pathlib,sys
chars=" 0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZkz:/.·+-?"
out=pathlib.Path(sys.argv[1])
regular="DejaVuSans.ttf";bold="DejaVuSans-Bold.ttf"
lines=["#pragma once","#include <stdint.h>","/* Generated 2-bit coverage, 16x16 glyph cells. DejaVu Sans. */","typedef struct {uint8_t adv; uint8_t data[64];} LCDGlyph;"]
for name,face,size in [("small",regular,11),("brand",bold,12),("state",bold,13)]:
 font=ImageFont.truetype(face,size)
 lines.append("static const LCDGlyph lcd_"+name+"[]={")
 for ch in chars:
  im=Image.new("L",(16,16));d=ImageDraw.Draw(im);d.text((1,13),ch,font=font,fill=255,anchor="ls")
  a=list(im.getdata());bits=[sum(round(a[i+j]*3/255)<<(j*2) for j in range(4)) for i in range(0,256,4)]
  lines.append("{"+str(max(1,round(font.getlength(ch))))+",{"+",".join(map(str,bits))+"}},")
 lines.append("};")
lines.append("static const char lcd_chars[]=\""+chars.replace("·","\\267")+"\";")
out.write_text("\n".join(lines)+"\n")
