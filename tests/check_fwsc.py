import sys,struct,json,importlib.util,pathlib
d,t,p=map(pathlib.Path,sys.argv[1:]);spec=importlib.util.spec_from_file_location('upstream',p);m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m);meta=json.loads((t/'manifest.json').read_text())
def extract(raw):
 l=b''.join(raw[i*48:i*48+47] for i in range(20))+raw[960:];h=bytearray(l[:64]);m.enc(h,0,64);assert m.crc16(h[2:])==struct.unpack_from('<H',h)[0];assert m.crc16(l[64:224])==struct.unpack_from('<H',h,2)[0]
 e=bytearray(l[64:144]);m.enc(e,0,80);off,n=struct.unpack_from('<II',e,8);f=l[off:off+n];assert m.crc16(f)==struct.unpack_from('<H',e,4)[0];head=bytearray(f[0x4000:0x4020]);m.sfc(head,0,32,0,m.KEY);n=struct.unpack_from('<I',head,8)[0];a=bytearray(f[0x4000:0x4000+n]);m.sfc(a,0,n,0,m.KEY)
 for at,start,end in [(0,2,32),(2,32,len(a)),(32,34,64),(34,0x120,0x120+m.APP_SLOT)]:assert m.crc16(a[start:end])==struct.unpack_from('<H',a,at)[0]
 return a[0x120:0x120+m.APP_SLOT]
base=extract((t/'template.bin').read_bytes());off=meta['offset'];cap=meta['capacity']
for name in ['empty','fixture','bitmap','scroll','aa','vbr','exact']:
 b=(d/(name+'.spb')).read_bytes();a=extract((d/(name+'.fwsc')).read_bytes());assert a[:off]==base[:off] and a[off+cap:]==base[off+cap:] and a[off:off+cap]==b+b'\xff'*(cap-len(b))
print('PASS independent upstream Python CRC verification; only reserved bank slot changed')
