import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {pathToFileURL} from "node:url";
import {fromLog,recoverRam} from "./recover.mjs";
import {decodeImage} from "./whole_image_codec.mjs";

// Whole-image, conservative Thumb control-flow inventory; not a disassembler.
export function inventory(image,ram,reviewed=false){
 const base=0x08002780,lo=0x1c8,hi=0x53c8;
 const w=(b,o)=>(b[o]|b[o+1]<<8|b[o+2]<<16|b[o+3]<<24)>>>0;
 const h=o=>image[o]|image[o+1]<<8;
 const signed=(v,n)=>(v<<(32-n))>>(32-n);
 const dataRanges=[[0x1880,0x1900]];
 if(reviewed)dataRanges.push([0x1d4,0x1dc],[0x1f8,0x200],[0x280,0x288],[0xd14,0xd1c],[0x5358,0x53c8]);
 const knownData=o=>dataRanges.some(([a,b])=>o>=a&&o<b);
 const eligible=o=>Number.isInteger(o)&&!(o&1)&&o>=lo&&o<hi&&!knownData(o);
 const codeOffset=v=>v&1?((v&~1)>>>0)-base:null;
 if(image.length!==21916||ram.length!==1524||w(image,0x80)!==0x200026a8)throw Error("Unexpected layout");
 const vectors=[],dispatch=[],seeds=new Map(),scatter=[];
 function seed(o,label){if(!eligible(o))throw Error("Bad seed "+label);if(!seeds.has(o))seeds.set(o,[]);seeds.get(o).push(label)}
 for(let o=0x84;o<lo;o+=4){let v=w(image,o);let target=v?codeOffset(v):null;vectors.push({index:(o-0x80)/4,target});if(v)seed(target,"vector"+(o-0x80)/4)}
 for(const [kind,start,n] of [["uart",0x50c,12],["can",0x574,15]])for(let j=0;j<n;j++){let p=start+j*8,id=w(ram,p),target=codeOffset(w(ram,p+4));dispatch.push({kind,id,ramOffset:p,target});seed(target,kind+":"+id.toString(16))}
 for(let o=0x53c8;o<0x53e8;o+=16){const entry={source:w(image,o),destination:w(image,o+4),size:w(image,o+8),target:(w(image,o+12)&~1)-base};scatter.push(entry);seed(entry.target,"scatter")}
 // Original-only reviewed edges, checked against exact instruction/table bytes.
 const resolved=new Map();
 if(reviewed){
  const check=(o,words)=>{if(words.some((v,j)=>h(o+j*2)!==v))throw Error("Reviewed opcode mismatch at "+o.toString(16));};
  check(0x1d0,[0x4800,0x4700]);
  check(0x1dc,[0x4806,0x4780,0x4806,0x4700]);
  check(0x26a,[0x68e0,0xf040,0x0301,0xe894,0x0007,0x4798,0x3410,0x42ac,0xd3f6]);
  check(0xd0c,[0x2808,0xd245,0xe8df,0xf000,0x0744,0x4444,0x170e,0x341f]);
  resolved.set(0x1d2,{kind:"reviewed-bx-literal",targets:[codeOffset(w(image,0x1d4))]});
  resolved.set(0x1de,{kind:"reviewed-blx-literal",targets:[codeOffset(w(image,0x1f8))]});
  resolved.set(0x1e2,{kind:"reviewed-bx-literal",targets:[codeOffset(w(image,0x1fc))]});
  resolved.set(0x274,{kind:"reviewed-scatter-call",targets:scatter.map(x=>x.target)});
  resolved.set(0xd10,{kind:"reviewed-tbb",targets:[...new Set(image.slice(0xd14,0xd1c).map(x=>0xd14+2*x))]});
  for(const v of resolved.values())if(v.targets.some(t=>!eligible(t)))throw Error("Reviewed target outside code");
 }
 const pending=[...seeds.keys()],starts=new Map(),owners=new Map(),edges=[],literals=[],stops=[],conflicts=[];
 function enqueue(from,to,kind){edges.push({from,to,kind});if(eligible(to))pending.push(to);else stops.push({from,kind:"outside-code-candidate",target:to})}
 for(let q=0;q<pending.length;q++){
  let o=pending[q];
  while(eligible(o)&&!starts.has(o)){
   if(owners.has(o)){conflicts.push({at:o,owner:owners.get(o)});break}
   const a=h(o),wide=(a&0xf800)>=0xe800,len=wide?4:2,b=wide?h(o+2):0;
   if(o+len>hi||knownData(o+len-1)){stops.push({from:o,kind:"boundary"});break}
   if(wide&&owners.has(o+2)){conflicts.push({at:o+2,owner:owners.get(o+2)});break}
   starts.set(o,len);for(let j=0;j<len;j+=2)owners.set(o+j,o);
   const next=o+len,pc=o+4;
   let literal=null;
   if(!wide&&(a&0xf800)===0x4800)literal=(pc&~3)+(a&255)*4;
   if(wide&&(a===0xf8df||a===0xf85f))literal=(pc&~3)+(a===0xf8df?1:-1)*(b&4095);
   if(literal!==null&&literal>=0&&literal+4<=image.length){
    const value=w(image,literal);literals.push({from:o,at:literal,value});
    if(wide&&(b>>>12)===15){const target=codeOffset(value);if(target!==null)enqueue(o,target,"literal-pc");else stops.push({from:o,kind:"literal-pc-nonthumb"});break}
   }
   const reviewedEdge=resolved.get(o);
   if(reviewedEdge){
    for(const target of reviewedEdge.targets)enqueue(o,target,reviewedEdge.kind);
    if(!["reviewed-blx-literal","reviewed-scatter-call"].includes(reviewedEdge.kind))break;
   }else if(wide&&(a&0xf800)===0xf000&&((b&0xd000)===0xd000||(b&0xd000)===0x9000)){
    const S=(a>>10)&1,J1=(b>>13)&1,J2=(b>>11)&1;
    const disp=signed((S<<24)|((1^(J1^S))<<23)|((1^(J2^S))<<22)|((a&1023)<<12)|((b&2047)<<1),25);
    const call=(b&0xd000)===0xd000;
    enqueue(o,pc+disp,call?"bl":"b.w");if(!call)break;
   }else if(wide&&(a&0xf800)===0xf000&&(b&0xd000)===0x8000&&((a>>6)&15)<14){
    const disp=signed(((a&1024)<<10)|((b&2048)<<8)|((b&8192)<<5)|((a&63)<<12)|((b&2047)<<1),21);
    enqueue(o,pc+disp,"b.cond.w");
   }else if(!wide&&(a&0xf800)===0xe000){enqueue(o,pc+signed(a&2047,11)*2,"b");break}
   else if(!wide&&(a&0xf000)===0xd000&&((a>>8)&15)<14)enqueue(o,pc+signed(a&255,8)*2,"b.cond");
   else if(!wide&&(a&0xf500)===0xb100)enqueue(o,pc+((a&512)>>3)+((a&248)>>2),"cb");
   else if(!wide&&(a&0xff07)===0x4700){
    const reg=(a>>3)&15,call=!!(a&128);stops.push({from:o,kind:call?"blx-reg":reg===14?"bx-lr":"bx-reg",reg});if(!call)break;
   }else if(!wide&&(a&0xff00)===0xbd00){stops.push({from:o,kind:"pop-pc"});break}
   else if(!wide&&(a&0xfc00)===0x4400&&[0,2].includes((a>>8)&3)&&((a&7)|((a>>4)&8))===15){stops.push({from:o,kind:"high-reg-pc"});break}
   else if(wide&&(a&0xfff0)===0xe8d0&&(b&0xffe0)===0xf000){stops.push({from:o,kind:"table-branch"});break}
   else if(wide&&((a&0xffd0)===0xe890||(a&0xffd0)===0xe910)&&(b&0x8000)){stops.push({from:o,kind:"ldm-pc"});break}
   else if(wide&&((a&0xfff0)===0xf8d0||(a&0xfff0)===0xf850)&&(b>>>12)===15){stops.push({from:o,kind:"ldr-pc"});break}
   else if(!wide&&((a&0xff00)===0xde00||(a&0xff00)===0xbe00)){stops.push({from:o,kind:"trap-or-data"});break}
   o=next;
  }
 }
 const sort=(a,b)=>(a.from??a.at)-(b.from??b.at);
 edges.sort(sort);literals.sort(sort);stops.sort(sort);conflicts.sort(sort);
 const literalBytes=new Set();for(const l of literals)for(let j=0;j<4;j++)literalBytes.add(l.at+j);
 const regions=[["container",0,0x80],["vectors",0x80,lo],["startup-and-queues",lo,0x800],["runtime-uart",0x800,0x12ac],["display-a",0x12ac,0x1880],["identity-data",0x1880,0x1900],["display-b",0x1900,0x1e60],["can-and-queues",0x1e60,0x2e0c],["uart-handlers",0x2e0c,0x3634],["storage-peripheral",0x3634,0x41a4],["drivers-timers",0x41a4,0x4e90],["scheduler-service",0x4e90,hi],["scatter",hi,0x53e8],["compressed-ram",0x53e8,image.length]];
 const ranges=[];for(const [name,begin,end] of regions){let visited=0,literal=0,overlap=0,classifiedData=0,dataOverlap=0;for(let o=begin;o<end;o++){const c=owners.has(o&~1),l=literalBytes.has(o);visited+=+c;literal+=+l;overlap+=+(c&&l);classifiedData+=+knownData(o);dataOverlap+=+((c||l)&&knownData(o))}ranges.push({name,begin,end,bytes:end-begin,visited,literal,overlap,classifiedData,dataOverlap,unclassified:eligible(begin)?end-begin-visited-literal+overlap-classifiedData+dataOverlap:0})}
 const callTargets=[...new Set(edges.filter(e=>e.kind==="bl"&&eligible(e.to)).map(e=>e.to))].sort((a,b)=>a-b);
 const indirect=stops.filter(e=>["blx-reg","bx-reg","high-reg-pc","table-branch","ldr-pc"].includes(e.kind));
 const pointerCandidates=[];for(const l of literals){const t=codeOffset(l.value);if(eligible(t))pointerCandidates.push({from:l.from,at:l.at,target:t})}
 const allBranches=[];for(let o=lo;o+4<=hi;o+=2){if(knownData(o))continue;const a=h(o),b=h(o+2);if((a&0xf800)!==0xf000||![0x9000,0xd000].includes(b&0xd000))continue;const S=(a>>10)&1,J1=(b>>13)&1,J2=(b>>11)&1;let to=o+4+signed((S<<24)|((1^(J1^S))<<23)|((1^(J2^S))<<22)|((a&1023)<<12)|((b&2047)<<1),25);if(eligible(to))allBranches.push({from:o,to,kind:(b&0xd000)===0xd000?"bl":"b.w",walked:starts.has(o)})}
 return {format:2,reviewedEdges:[...resolved].map(([from,v])=>({from,...v})),dataRanges,flashBase:base,sourceBytes:image.length,stack:w(image,0x80),vectors,dispatch,scatter,initial:{aux:ram.slice(8,11),climateA1:ram[0x3fd],infoGate:ram[0x3cf],mode:ram[0xec]},seeds:[...seeds].map(([offset,labels])=>({offset,labels})),ranges,summary:{instructions:starts.size,visitedBytes:owners.size*2,seedCount:seeds.size,directCallTargets:callTargets.length,edges:edges.length,indirectSites:indirect.length,conflicts:conflicts.length,linearBranchCandidates:allBranches.length,walkedLinearBranches:allBranches.filter(e=>e.walked).length},callTargets,edges,literals,indirect,stops,conflicts,pointerCandidates,linearBranchCandidates:allBranches,limitations:["Thumb width/control-flow pattern walk, not a full ISA decoder","Reachability is provisional: indirect control flow, switch tables, invalid opcodes and literal/data ambiguities remain","Code region partitions are work bins, not confirmed function boundaries","No semantic completeness or deployment approval"]};
}

export function inventoryOriginal(raw){
 const sha256=createHash("sha256").update(Uint8Array.from(raw)).digest("hex");
 if(sha256!=="263067f88b0d664c29e0dad2bf800a490ae7a124b64681f91180122512e99074")throw Error("Original Mazda SHA256 mismatch");
 const result=inventory(Array.from(decodeImage(raw)),recoverRam(Array.from(raw)),true);
 result.sha256=sha256;return result;
}
if(process.argv[1]&&import.meta.url===pathToFileURL(process.argv[1]).href){
 if(process.argv.length!==3)throw Error("Usage: node inventory_image.mjs original.upg|dump.log");
 const f=process.argv[2];
 const raw=f.endsWith(".log")?fromLog(readFileSync(f,"utf8")):readFileSync(f);
 console.log(JSON.stringify(inventoryOriginal(raw),null,2));
}
