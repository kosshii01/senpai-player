// SPDX-License-Identifier: GPL-3.0-only
// Counts unique bytes served for flash.bin; retries and other reads do not inflate progress.
export class TransferProgress{
 constructor(offset,size){if(!Number.isInteger(offset)||!Number.isInteger(size)||offset<0||size<=0)throw Error('Invalid transfer range');this.offset=offset;this.size=size;this.seen=new Uint8Array(size);this.done=0;}
 add(addr,len){if(!Number.isInteger(addr)||!Number.isInteger(len)||len<0)return this.done;let a=Math.max(0,addr-this.offset),b=Math.min(this.size,addr+len-this.offset);for(let i=a;i<b;i++)if(!this.seen[i]){this.seen[i]=1;this.done++;}return this.done;}
 get percent(){return this.done/this.size*100;}
}
