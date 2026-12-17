// Original-media layout comparison only. Never creates an update image.
import { readFileSync } from "node:fs";
import { pathToFileURL } from "node:url";
import { auditUpg } from "./audit_upg.mjs";
import { decodeImage } from "./whole_image_codec.mjs";
import { originalRaw } from "./audit_observer_site.mjs";

const base=0x08002780; // file offset 0x80 maps to 0x08002800
const refs={
 "263067f88b0d664c29e0dad2bf800a490ae7a124b64681f91180122512e99074":
  {name:"Mazda N12",scatter:0x53c8,resetTail:0xf70,marker:0xf98,vectorLiteral:0x3d54},
 "dd1622dc1cbaa2acb2b552d3b377ae5a1f88fdfad498b64e764661ba4c8d074d":
  {name:"VW N12",scatter:0x17058,resetTail:0xee88,marker:0xeef0,vectorLiteral:0xeefc}
};
const word=(a,i)=>a.readUInt32LE(i);
const hex=a=>a.toString("hex");

export function readVwLog(log){
 const chunks=[];let offset=0;
 for(const line of log.split(/\r?\n/)){
  const m=line.match(/(?:^| )SAMPLE VW-RZ-08-0040\.212\.04-HSE-N12-Speak\.upg ([0-9a-f]{8}) ([A-Za-z0-9+/=]+)$/);
  if(!m)continue;
  const b=Buffer.from(m[2],"base64");
  if(parseInt(m[1],16)!==offset||b.toString("base64")!==m[2]||
     b.length!==Math.min(384,95996-offset)||!b.length)throw Error("Invalid VW sample sequence");
  chunks.push(b);offset+=b.length;
 }
 if(offset!==95996)throw Error("Incomplete VW sample log");
 return Buffer.concat(chunks);
}
export function auditLayout(raw){
 const a=auditUpg(raw),r=refs[a.sha256];
 if(!r||!a.structurallyConsistent)throw Error("Expected an exact archived original");
 const image=Buffer.from(decodeImage(raw)),end=base+image.length;
 const s=r.scatter;
 const scatter=[0,16].map(i=>({source:word(image,s+i),destination:word(image,s+i+4),
  size:word(image,s+i+8),routine:word(image,s+i+12)}));
 const [init,zero]=scatter;
 if(init.destination!==0x20000000||init.source!==base+s+32||
    zero.source!==end||zero.destination!==init.destination+init.size||
    zero.destination+zero.size!==a.sp||
    ![init,zero].every(e=>e.routine>=0x08002800&&e.routine<end&&(e.routine&1)===0))
  throw Error("Scatter layout mismatch");
 const markerWords=[0,4,8].map(i=>word(image,r.marker+i));
 if(word(image,r.vectorLiteral)!==0x08002800||markerWords[0]!==0x0801f800||markerWords[1]!==0xe000ed08||markerWords[2]!==0x05fa0004)
  throw Error("Reset marker/literal mismatch");
 // Compare the reset tail with literal-load encodings masked out: PC-relative
 // offsets differ. All other instruction bits must match across originals.
 const tail=Buffer.from(image.subarray(r.resetTail,r.resetTail+38));
 // Mask immediate of LDR r1 and LDR r2 only, retaining the opcode/register.
 if(tail[1]!==0x49||tail[19]!==0x4a)throw Error("Unexpected reset-tail literal loads");
 const ldr=(o,imm)=>((o+4)&~3)+4*imm;
 if(ldr(r.resetTail,tail[0])!==r.marker+4||ldr(r.resetTail+18,tail[18])!==r.marker+8)
  throw Error("Reset-tail literal target mismatch");
 tail[0]=0;tail[18]=0;
 const highWords=[];
 for(let i=128;i+4<=image.length;i+=4){
  const v=word(image,i);
  if(v>=end&&v<0x08020000)highWords.push({offset:i,value:v});
 }
 return {name:r.name,sha256:a.sha256,payloadBytes:a.header.length,appBase:0x08002800,
  appEnd:end,reset:a.reset,initialSP:a.sp,scatter,markerWords,normalizedResetTail:hex(tail),
  highWordCandidates:highWords,deploymentApproved:false};
}
export function compareLayouts(mazda,vw){
 const m=auditLayout(mazda),v=auditLayout(vw);
 if(m.name!=="Mazda N12"||v.name!=="VW N12")throw Error("Wrong original order");
 if(m.normalizedResetTail!==v.normalizedResetTail||m.reset!==v.reset)
  throw Error("Shared startup/reset anchor mismatch");
 return {mazda:m,vw:v,extraPayloadBytes:v.payloadBytes-m.payloadBytes,
  extraInitialStackOffset:v.initialSP-m.initialSP,
  sharedAppBase:true,sharedResetEntry:true,sharedResetTail:true,
  sameLoaderVerified:false,extensionApproved:false};
}
if(process.argv[1]&&import.meta.url===pathToFileURL(process.argv[1]).href){
 if(process.argv.length!==3)throw Error("Usage: node audit_n12_layout.mjs archived-vw-job.log");
 console.log(JSON.stringify(compareLayouts(originalRaw(),readVwLog(readFileSync(process.argv[2],"utf8"))),null,2));
}
