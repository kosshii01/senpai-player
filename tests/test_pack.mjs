import fs from 'node:fs';import assert from 'node:assert/strict';import S from '../docs/codec.js';import {assemble,unpack} from '../docs/pack.mjs';
const [dir,target]=process.argv.slice(2),raw=new Uint8Array(fs.readFileSync(target+'/template.bin')),m=JSON.parse(fs.readFileSync(target+'/manifest.json','utf8'));
for(const name of ['empty','fixture','bitmap','scroll','aa','vbr','exact']){let b=new Uint8Array(fs.readFileSync(dir+'/'+name+'.spb')),p=await assemble(raw,m,b,S);assert.equal(p.product,'FM-1_114514');assert.equal(unpack(p.fw).product,p.product);fs.writeFileSync(dir+'/'+name+'.fwsc',p.fw);}
let bad=raw.slice();bad[1000]^=1;await assert.rejects(assemble(bad,m,new Uint8Array(fs.readFileSync(dir+'/empty.spb')),S));
await assert.rejects(assemble(raw,m,new Uint8Array(fs.readFileSync(dir+'/bad-rank.spb')),S));
console.log('PASS browser FWSC: empty and mixed-quality bank, corrupted template rejected');
