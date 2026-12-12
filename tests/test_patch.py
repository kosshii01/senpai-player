"""Patch the compiled executable, not the C fixture."""
import sys,pathlib,subprocess,shutil,struct,zlib,os
root=pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'tools'))
from make_template import placeholder,CAP
tmp=pathlib.Path(sys.argv[1]);src=tmp/'patchsrc';shutil.copytree(root/'src',src)
holder=placeholder()
shutil.copy2(tmp/'lcd_aa_generated.h',src/'lcd_aa_generated.h')
(src/'bank_slot.h').write_text('#pragma once\n#include <stdint.h>\nextern const uint8_t senpai_bank[];\n#define senpai_bank_size '+str(CAP)+'u\n')
(src/'bank_slot.c').write_text('#include <stdint.h>\nconst uint8_t senpai_bank[]={'+','.join(map(str,holder))+'};\n')
exe=tmp/'patch-probe'
subprocess.run(['cc','-Os','-fno-lto','-DSP_PATCH_TEST','-I'+str(root/'tests'),'-I'+str(src),str(root/'tests/transport.c'),str(src/'bank_slot.c'),'-o',str(exe)],check=True)
raw=exe.read_bytes();assert raw.count(holder)==1
def run(name,bank,count,error):
 patched=tmp/name;patched.write_bytes(raw.replace(holder,bank+b'\xff'*(CAP-len(bank)),1));patched.chmod(0o755)
 subprocess.run([str(patched),str(count),str(error)],check=True)
run('empty-patched',(tmp/'empty.spb').read_bytes(),0,0)
fixture=(tmp/'fixture.spb').read_bytes();run('six-patched',fixture,6,0)
run('bitmap-patched',(tmp/'bitmap.spb').read_bytes(),6,0)
run('scroll-patched',(tmp/'scroll.spb').read_bytes(),6,0)
run('aa-patched',(tmp/'aa.spb').read_bytes(),6,0)
run('bad-scroll-patched',(tmp/'bad-scroll.spb').read_bytes(),0,4)
bad=bytearray(fixture);bad[-1]^=1;run('corrupt-patched',bytes(bad),0,3)
run('rank-patched',(tmp/'bad-rank.spb').read_bytes(),0,4)
entry=bytearray(fixture[32+2*96:32+3*96]);off,size=struct.unpack_from('<II',entry)
stride=23;frames=205*12000//240+1;payload=fixture[off:off+stride]*frames
struct.pack_into('<III',entry,0,128,len(payload),205*12000)
entry[16:64]=bytes(48);title='長い日本語の曲名.mp3'.encode();entry[16:16+len(title)]=title
head=bytearray(32);struct.pack_into('<4sHHII',head,0,b'SPB1',1,1,128+len(payload),zlib.crc32(entry+payload));run('long-music-patched',head+entry+payload,1,0)
print('PASS actual post-link binary bank replacement: empty, five, long Music, CRC failure, invalid rank')

if os.environ.get('SP_SCREENSHOT'):
 from PIL import Image,ImageDraw,ImageFont
 out=pathlib.Path(os.environ['SP_SCREENSHOT']);out.parent.mkdir(parents=True,exist_ok=True)
 font=ImageFont.truetype('DejaVuSans-Bold.ttf',17);name='Demo track.wav'
 w=round(font.getlength(name))+3;im=Image.new('L',(w,24));ImageDraw.Draw(im).text((1,20),name,font=font,fill=255,anchor='ls')
 title=bytearray(struct.pack('<H',w))
 for x in range(w):
  for y in range(0,24,2):title.append(round(im.getpixel((x,y))*15/255)|(round(im.getpixel((x,y+1))*15/255)<<4))
 entry[16:64]=bytes(48);entry[16:16+len(name)]=name.encode()
 # Illustrative envelope for the synthetic sample data; no commercial audio.
 entry[64:96]=bytes([125,170,145,210,190,220,235,181,153,174,215,201,160,130,192,220,231,186,156,223,233,216,172,149,188,208,183,150,117,83,32,5])
 head[17]=3;struct.pack_into('<II',head,8,128+len(payload)+len(title),zlib.crc32(entry+payload+title))
 demo=bytes(head+entry+payload+title);patched=tmp/'readme-demo';patched.write_bytes(raw.replace(holder,demo+b'\xff'*(CAP-len(demo)),1));patched.chmod(0o755)
 prefix=tmp/'readme-lcd';subprocess.run([str(patched),'1','0',str(prefix)],check=True)
 canvas=Image.new('RGB',(496,240),'#14171b')
 for x,state in [(0,'playing'),(256,'stopped')]:
  with Image.open(str(prefix)+'-'+state+'.ppm') as frame:canvas.paste(frame,(x,0))
 canvas.save(out,optimize=True)
 print('PASS README image generated from compiled firmware framebuffer:',out)
