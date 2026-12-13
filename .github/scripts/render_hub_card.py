"""Reproduce the owner-approved 960px Hub card without changing firmware."""
import hashlib
import pathlib
import sys
from PIL import Image, ImageDraw, ImageFont
import numpy as np

S = 4
src = Image.open(sys.argv[1]).convert("RGB")
assert src.size == (240,240)
assert hashlib.sha256(src.tobytes()).hexdigest() == "56a30cb4aab6d7753b0ab8e44535ee3e1e9d4059b212e30271a543a5f7581cab", "Original card pixels differ"
arr = np.asarray(src)
img = Image.new("RGB",(240*S,240*S),(0,0,0))
d = ImageDraw.Draw(img)
def rect(x,y,w,h,c):
    d.rectangle((x*S,y*S,(x+w)*S-1,(y+h)*S-1),fill=c)
panel=tuple(arr[45,14]); active=(156,230,0); inactive=(82,97,106)
rect(14,45,212,94,panel)
for j in range(32):
    x=20+(j*63+5)//10
    ys=np.flatnonzero(np.any(arr[45:139,x]!=panel,axis=1))
    assert len(ys) and np.all(np.diff(ys)==1)
    y=45+int(ys[0]); h=len(ys)
    c=tuple(arr[y,x]); assert c in (active,inactive)
    rect(x,y,4,h,c)
rect(14,196,212,4,tuple(arr[196,225]))
w=int(np.sum(np.all(arr[196,14:226]==active,axis=1)))
rect(14,196,w,4,active)
muted=(156,165,172); orange=(255,161,65); white=(255,255,255)
labels=[('SENPAI PLAYER','DejaVuSans-Bold.ttf',18,orange,(0,0,185,40)),
('08/10','DejaVuSans.ttf',11,muted,(185,0,240,40)),
('ISLANDERS.wav','DejaVuSans-Bold.ttf',17,white,(0,140,240,168)),
('MUSIC · 12 kHz','DejaVuSans.ttf',11,muted,(0,168,160,190)),
('ALL','DejaVuSans.ttf',11,muted,(160,168,240,190)),
('1:14','DejaVuSans.ttf',11,active,(0,201,100,215)),
('5:14','DejaVuSans.ttf',11,active,(150,201,240,215)),
('PLAYING','DejaVuSans-Bold.ttf',14,active,(0,215,240,240))]
for text,face,size,color,(x,y,r,b) in labels:
    yy,xx=np.where(arr[y:b,x:r].max(axis=2)>0)
    left,top,right,bottom=x+int(xx.min()),y+int(yy.min()),x+int(xx.max())+1,y+int(yy.max())+1
    font=ImageFont.truetype(face,size*S*2)
    mask=Image.new('L',(240*S*2,40*S*2))
    ImageDraw.Draw(mask).text((0,0),text,font=font,fill=255)
    mask=mask.crop(mask.getbbox()).resize(((right-left)*S,(bottom-top)*S),Image.Resampling.LANCZOS)
    img.paste(color,(left*S,top*S),mask)
for box in [(14,45,226,139),(14,196,226,200)]:
    assert img.crop(tuple(v*S for v in box)).tobytes()==src.crop(box).resize(((box[2]-box[0])*S,(box[3]-box[1])*S),Image.Resampling.NEAREST).tobytes()
expected="31d37250737ca277dccdb7bde2264f399b137fd510fac03c114e75f7e9d0e826"
actual=hashlib.sha256(img.tobytes()).hexdigest()
assert actual==expected, f"Approved image pixel hash mismatch: {actual}"
img.save(sys.argv[2],optimize=True)
print("Approved 960x960 RGB pixels verified:",actual)
print("PNG SHA-256:",hashlib.sha256(pathlib.Path(sys.argv[2]).read_bytes()).hexdigest())
