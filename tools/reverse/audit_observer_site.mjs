// Reference-only audit. Does not emit patch bytes or authorize memory placement.
import { readFileSync } from "node:fs";
import { pathToFileURL } from "node:url";
import { fromLog, recoverRam } from "./recover.mjs";
import { decodeImage } from "./whole_image_codec.mjs";
import { inventoryOriginal } from "./inventory_image.mjs";

export function originalRaw() {
 return Uint8Array.from(fromLog(readFileSync(new URL("./evidence/n12-original-dump.txt",import.meta.url),"utf8")));
}
const hex = a => Buffer.from(a).toString("hex");
const word = (a,i) => (a[i]|a[i+1]<<8|a[i+2]<<16|a[i+3]<<24)>>>0;
const DISPATCH = "30b40b4a017a09b1436809e0036807e0994204d1817a526830bc0b301047083211680029f4d15468002cf1d130bc7047";
const CONSUMER = "10b586b014216846fff763fe104802f0fcfb002819d10f4800248df81440017841f02001017005aa6946094802f0f5fb9df80a00694603e00a18401cd472c0b20828f9d30846fff7c1ff06b010bd";
export function auditSite(raw) {
 const inv=inventoryOriginal(raw);
 const image=decodeImage(raw), ram=Uint8Array.from(recoverRam(Array.from(raw)));
 if(hex(image.slice(0x52c,0x55c))!==DISPATCH ||
    hex(image.slice(0x560,0x5ae))!==CONSUMER ||
    word(image,0x55c)!==0x20000574) throw Error("Observer ABI anchor mismatch");
 const callers=t=>inv.edges.filter(e=>e.to===t);
 const table=inv.dispatch.filter(e=>e.kind==="can");
 if(table.length!==15||word(ram,0x5ec)||word(ram,0x5f0))throw Error("CAN table terminator mismatch");
 const fill=[];
 // Uniform zero or FF bytes are merely candidates, not executable space.
 // Restrict to code interval; include embedded literals/data rather than silently excluding them.
 for(let i=0x1c8;i<0x53c8;){
  let j=i+1;while(j<0x53c8&&image[j]===image[i])j++;
  if((image[i]===0||image[i]===255)&&j-i>=4)
   fill.push({start:i,end:j,bytes:j-i,value:image[i],
    knownData:inv.dataRanges.some(([a,b])=>a<j&&b>i),
    referencedLiteral:inv.literals.some(l=>l.at<j&&l.at+4>i)});
  i=j;
 }
 const appEnd=inv.flashBase+image.length;
 const scatterEnd=inv.scatter[1].destination+inv.scatter[1].size;
 if(callers(0x52c).length!==1||callers(0x52c)[0].from!==0x5a6||
    callers(0x560).length!==1||callers(0x560)[0].from!==0x4f90||
    inv.edges.some(e=>e.to>=0x5a6&&e.to<0x5aa)||
    inv.literals.some(l=>l.at<0x5aa&&l.at+4>0x5a6)||scatterEnd!==inv.stack) throw Error("Observer topology mismatch");
 return {sha256:inv.sha256,dispatchCallers:callers(0x52c),consumerCallers:callers(0x560),
  dispatcher:{fileOffset:0x52c,flashAddress:inv.flashBase+0x52c,tableAddress:0x20000574,
   entries:table.map(({id,target})=>({id,callback:(inv.flashBase+target)|1})),
   terminator:0x200005ec},
  observer:{callOffset:0x5a6,callAddress:inv.flashBase+0x5a6,returnAddress:inv.flashBase+0x5aa,
   stockConsumerStackBytes:32,recordBytes:20,previousWrapperTextBytes:24},
  placement:{appEnd,scatterEnd,initialSP:inv.stack,fill,
   largestUniformRun:Math.max(0,...fill.map(f=>f.bytes)),
   qualifyingUniformRuns:fill.filter(f=>f.bytes>=24).length,approvedFlashRanges:[],approvedRamRanges:[]},
  deploymentApproved:false};
}

// Instruction-specific execution of the pinned 52C..55A leaf dispatcher.
// Only dispatch entry to callback boundary is modeled, not the callback,
// actual CPU, consumer, IRQs, memory writes or timing. Read-only record/table.
export function dispatchBoundary(report,record) {
 if(record.length!==20)throw Error("Expected 20-byte stock RX record");
 const entries=report.dispatcher.entries;
 let pc=0x52c,r0=0,r1=0,r2=0,r3=0,r4=0,z=false,steps=0;
 const entry=()=>entries[r2/8]??{id:0,callback:0};
 while(++steps<=200) {
  switch(pc) {
   case 0x52c:break; // push r4,r5
   case 0x52e:r2=0;break; // literal table base (represented as offset)
   case 0x530:r1=record[8];break;
   case 0x532:if(!r1){pc=0x538;continue}break;
   case 0x534:r3=word(record,4);break;
   case 0x536:pc=0x54c;continue;
   case 0x538:r3=word(record,0);break;
   case 0x53a:pc=0x54c;continue;
   case 0x53c:z=r1===r3;break;
   case 0x53e:if(!z){pc=0x54a;continue}break;
   case 0x540:r1=record[10];break;
   case 0x542:r2=entry().callback;break;
   case 0x544:break; // restore r4,r5
   case 0x546:r0+=11;break;
   case 0x548:return {callback:r2,dataOffset:r0,dlc:r1};
   case 0x54a:r2+=8;break;
   case 0x54c:r1=entry().id;break;
   case 0x54e:z=r1===0;break;
   case 0x550:if(!z){pc=0x53c;continue}break;
   case 0x552:r4=entry().callback;break;
   case 0x554:z=r4===0;break;
   case 0x556:if(!z){pc=0x53c;continue}break;
   case 0x558:break; // restore r4,r5
   case 0x55a:return null;
   default:throw Error("Unexpected dispatcher PC");
  }
  pc+=2;
 }
 throw Error("Dispatcher step limit");
}
if(process.argv[1]&&import.meta.url===pathToFileURL(process.argv[1]).href)
 console.log(JSON.stringify(auditSite(originalRaw()),null,2));
