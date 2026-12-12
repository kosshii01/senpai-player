#!/usr/bin/env python3
"""Build a fixed-size empty bank slot and publish a checked, audio-free template."""
import argparse, hashlib, json, struct, pathlib
CAP=480*1024
SLOT=0x8DFBC
PRODUCT='FM-1_114514'
def sha(b):return hashlib.sha256(b).hexdigest()
def placeholder():
    p=bytearray((i*73+(i>>8)*31+19)&255 for i in range(CAP))
    p[:32]=bytes(32);struct.pack_into('<4sHHII',p,0,b'SPB1',1,0,32,0)
    return bytes(p)
def main():
    a=argparse.ArgumentParser();a.add_argument('phase',choices=['prepare','publish']);a.add_argument('foma',type=pathlib.Path);a.add_argument('out',type=pathlib.Path);v=a.parse_args();p=placeholder()
    if v.phase=='prepare':
        (v.foma/'src/bank_slot.h').write_text('#pragma once\n#include <stdint.h>\nextern const uint8_t senpai_bank[];\n#define senpai_bank_size '+str(CAP)+'u\n')
        (v.foma/'src/bank_slot.c').write_text('#include <stdint.h>\n__attribute__((used,aligned(4))) const uint8_t senpai_bank[]={\n'+''.join(','.join(map(str,p[i:i+32]))+',\n' for i in range(0,len(p),32))+'};\n')
    else:
        b=(v.foma/'build/fm1/firmware.bin').read_bytes();fw=(v.foma/'build/web/firmware.fwsc').read_bytes();status=json.loads((v.foma/'build/web/build.json').read_text())
        assert status['fwsc'] and len(b)<=SLOT and b.count(p)==1
        ident=''.join(chr((fw[i*48+47]-i-1)&255) for i in range(20) if fw[i*48+47]!=0x7d)
        assert ident==PRODUCT,ident
        v.out.mkdir(parents=True,exist_ok=True)
        (v.out/'template.bin').write_bytes(fw)
        (v.out/'manifest.json').write_text(json.dumps(dict(version='1.1.4',product=PRODUCT,capacity=CAP,slot=SLOT,offset=b.index(p),app_bytes=len(b),app_sha256=sha(b),placeholder_sha256=sha(p),template_sha256=sha(fw)),indent=2))
        print((v.out/'manifest.json').read_text())
if __name__=='__main__':main()
