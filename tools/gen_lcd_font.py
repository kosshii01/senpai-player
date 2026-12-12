"""Generate compact antialiased proportional UI glyphs with 16 coverage levels."""
from PIL import Image,ImageDraw,ImageFont
import pathlib,sys
chars=" 0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZkz:/.·+-?"
out=pathlib.Path(sys.argv[1]);pixels=bytearray();defs=[]
for name,face,size in [("small","DejaVuSans.ttf",11),("brand","DejaVuSans-Bold.ttf",18),("state","DejaVuSans-Bold.ttf",14)]:
 font=ImageFont.truetype(face,size);rows=[]
 for ch in chars:
  im=Image.new("L",(40,40));ImageDraw.Draw(im).text((8,28),ch,font=font,fill=255,anchor="ls")
  box=im.getbbox();adv=max(1,round(font.getlength(ch)))
  if box:
   x,y,r,b=box;w,h=r-x,b-y;alpha=[round(v*15/255) for v in im.crop(box).getdata()];off=len(pixels)
   if len(alpha)&1:alpha.append(0)
   pixels.extend(alpha[i]|alpha[i+1]<<4 for i in range(0,len(alpha),2))
   rows.append("{%d,%d,%d,%d,%d,%d},"%(adv,w,h,x-8,y-28,off))
  else:rows.append("{%d,0,0,0,0,0},"%adv)
 defs.append("static const LCDGlyph lcd_"+name+"[]={\n"+"\n".join(rows)+"\n};")
assert len(pixels)<65536
out.write_text("#pragma once\n#include <stdint.h>\n/* DejaVu Sans, cropped 4-bit alpha glyphs. */\ntypedef struct {uint8_t adv,w,h;int8_t x,y;uint16_t off;} LCDGlyph;\nstatic const uint8_t lcd_pixels[]={\n"+",\n".join(",".join(map(str,pixels[i:i+32])) for i in range(0,len(pixels),32))+"\n};\n"+"\n".join(defs)+"\nstatic const char lcd_chars[]=\""+chars.replace("·","\\267")+"\";\n")
