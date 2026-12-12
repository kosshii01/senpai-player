"""Patch the compiled executable, not the C fixture."""
import sys,pathlib,subprocess,shutil,struct,zlib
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
