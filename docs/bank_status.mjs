// SPDX-License-Identifier: GPL-3.0-only
export function statusReceiver(nonce){
 let a=[];
 return data=>{
  if(!data||data.length!==3||data[0]!==0xbf)return null;
  const cc=data[1],v=data[2];if(cc===110){a=v===nonce?[v]:[];return null;}
  if(!a.length)return null;
  if(cc!==110+a.length||v>127){a=[];return null;}
  a.push(v);if(cc!==119)return null;
  const result=a.length===10&&v===nonce&&a[8]<=15?{error:a[1],count:a[2]+128*a[3],crc:(a[4]|a[5]<<7|a[6]<<14|a[7]<<21|a[8]<<28)>>>0}:null;a=[];return result;
 };
}
export async function readBankStatus(up,product){
 const d=await up.find(id=>id.text===product);if(!d)throw Error('Device identity not found for bank verification.');
 const link=d.link;link.close();
 try{
  for(let attempt=0;attempt<3;attempt++){
   const nonce=crypto.getRandomValues(new Uint8Array(1))[0]&127,receive=statusReceiver(nonce);
   const result=await new Promise(resolve=>{
    const finish=v=>{clearTimeout(timer);link.input.onmidimessage=null;resolve(v);};
    const timer=setTimeout(()=>finish(null),2000);
    link.input.onmidimessage=e=>{const s=receive(e.data);if(s)finish(s);};
    if(!link.send([0xbf,119,nonce]))finish(null);
   });
   if(result)return result;
  }
  throw Error('Device did not report bank status. Check its screen and reconnect.');
 }finally{link.close();}
}
