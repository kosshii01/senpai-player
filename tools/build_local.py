#!/usr/bin/env python3
"""Build a local bank using pinned Foma; never flash. Requires Git, Python and Docker."""
import argparse, pathlib, subprocess, tempfile, shutil, struct, zlib, json, hashlib, sys
ROOT=pathlib.Path(__file__).resolve().parents[1]
REF='885100f027356014b42a1d9c7d9902eb3ac41801'
IMAGE='konsumer/foma-toolchain@sha256:722764b0fa28f2e19b53a001acc5b9c26af026b53c9b59ec89e4c078780bd42b'
def run(*args,cwd=None):subprocess.run(args,cwd=cwd,check=True)
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('bank',type=pathlib.Path);p.add_argument('output',type=pathlib.Path);p.add_argument('--qr-url',default='https://kosshii01.github.io/senpai-player/');a=p.parse_args();b=a.bank.read_bytes();out=a.output.resolve()
 if out.exists():p.error('output already exists')
 if not 32<=len(b)<=480*1024 or b[:4]!=b'SPB1' or struct.unpack_from('<H',b,4)[0]!=1 or struct.unpack_from('<I',b,8)[0]!=len(b) or zlib.crc32(b[32:])!=struct.unpack_from('<I',b,12)[0]:p.error('invalid bank')
 with tempfile.TemporaryDirectory(prefix='senpai-') as d:
  w=pathlib.Path(d)/'foma';run('git','clone','--no-checkout','https://github.com/konsumer/foma.git',str(w));run('git','checkout','--detach',REF,cwd=w);run(sys.executable,str(ROOT/'tools/patch_foma_identity.py'),str(w))
  if sorted(x.name for x in (w/'src').glob('*.c'))!=['main.c']:raise RuntimeError('Unexpected upstream source layout')
  for x in (ROOT/'src').glob('*'):shutil.copy2(x,w/'src'/x.name)
  run(sys.executable,str(ROOT/'tools/gen_lcd_font.py'),str(w/'src/lcd_aa_generated.h'))
  def array(data):return ''.join(','.join(map(str,data[i:i+32]))+',\n' for i in range(0,len(data),32))
  (w/'src/bank_slot.h').write_text('#pragma once\n#include <stdint.h>\nextern const uint8_t senpai_bank[];\n#define senpai_bank_size '+str(len(b))+'u\n')
  (w/'src/bank_slot.c').write_text('#include <stdint.h>\nconst uint8_t senpai_bank[]={\n'+array(b)+'};\n')
  import qrcode
  q=qrcode.QRCode(error_correction=qrcode.constants.ERROR_CORRECT_M,border=4);q.add_data(a.qr_url);q.make(fit=True);m=q.get_matrix()
  if len(m)>39:raise ValueError('QR URL too long for layout')
  (w/'src/qr.h').write_text('#pragma once\n#define QR_N '+str(len(m))+'\nstatic const uint8_t sp_qr[]={\n'+array([int(x) for row in m for x in row])+'};\n')
  shutil.copy2(ROOT/'firmware.json',w/'firmware.json');run('docker','pull','--platform','linux/amd64',IMAGE)
  run('docker','run','--rm','--init','--platform','linux/amd64','-v',f'{w}:/work','-w','/work',IMAGE,'python3','tools/build.py')
  web=w/'build/web';status=json.loads((web/'build.json').read_text());assert status['fwsc'] and status['wasm']
  app=(w/'build/fm1/firmware.bin').read_bytes();assert len(app)<=581564 and app.count(b)==1,'target capacity or bank mismatch'
  out.mkdir();shutil.copytree(web,out/'emu');fw=out/'emu/firmware.fwsc';fw.rename(out/'UNVERIFIED_DO_NOT_FLASH.fwsc');status['fwsc']=False;status['ok']=False;status['log']='Hardware validation required; no automatic install.';(out/'emu/build.json').write_text(json.dumps(status))
  (out/'build-info.json').write_text(json.dumps({'bank_sha256':hashlib.sha256(b).hexdigest(),'app_bytes':len(app),'foma':REF,'toolchain':IMAGE,'hardware_verified':False},indent=2));print('Build candidate created. NOT hardware verified:',out)
if __name__=='__main__':main()
