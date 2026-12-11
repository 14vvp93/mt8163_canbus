import {block,word,report,recoverRam,PRIOR} from "./recover.mjs";
const half=(b,i)=>b[i]|b[i+1]<<8;

// Only unconditional B.W and BL T1. Not conditional branches, BLX,
// or a general disassembler. A match is evidence under supplied constraints.
export function decodeBranch(bytes,index,base=0){
  if(index<0||index%2||index+3>=bytes.length)return null;
  const h=half(bytes,index),l=half(bytes,index+2);
  if((h&0xf800)!==0xf000||![0x9000,0xd000].includes(l&0xd000))return null;
  const s=(h>>10)&1,j1=(l>>13)&1,j2=(l>>11)&1;
  let delta=(s<<24)|((1^(j1^s))<<23)|((1^(j2^s))<<22)|((h&1023)<<12)|((l&2047)<<1);
  if(s)delta-=1<<25;
  return {kind:(l&0xd000)===0xd000?"BL":"B.W",target:base+index+4+delta};
}

// Known call-site/target pairs from earlier local disassembly.
// These constrain the source mask; they are not independent proof of the target.
export const EDGES=[[0x600,0x2d6a],[0x612,0x2d7a],[0x61c,0x246c],[0x626,0x874],[0x63a,0x968],[0x2462,0x2d04],[0x884,0x2324],[0x894,0x23c8],[0x8b8,0x4444],[0x21ae,0x21d4],[0x7a4,0x1fa4],[0x7ac,0x1ed8],[0x7d6,0x208c],[0x501c,0x64c],[0x2a0c,0x127c],[0x4896,0x4634],[0x120a,0xdfc],[0x4804,0xdfc],[0x6e4,0x2158]];
export function analyzeBranches(raw){
  const groups=new Map();
  for(const edge of EDGES){
    const off=edge[0]&~63;
    if(!groups.has(off))groups.set(off,[]);
    groups.get(off).push(edge);
  }
  const rows=report(raw);
  return [...groups].map(([offset,edges])=>{
    const original=rows[offset/64],matches=[];
    for(let mask=0;mask<128;mask++){
      const b=block(raw,offset,mask);
      if(edges.every(([at,target])=>decodeBranch(b,at-offset,offset)?.target===target))matches.push(mask);
    }
    const combined=original.anchorMasks.length?matches.filter(k=>original.anchorMasks.includes(k)):matches;
    return {offset,edges,prior:original.prior,branchMasks:matches,combined,
      status:combined.length===1?"unique-under-constraints":combined.length?"ambiguous":"conflict"};
  }).sort((a,b)=>a.offset-b.offset);
}

// Entry shapes are weak heuristics, not proof. Include every matching mask;
// no automatic promotion into a recovered image.
export function handlerCandidates(raw){
  const ram=recoverRam(raw),groups=new Map();
  for(const [start,count,type] of [[0x574,15,"CAN"],[0x50c,12,"UART"]]){
    for(let i=0;i<count;i++){
      const id=word(ram,start+i*8),pointer=word(ram,start+i*8+4),entry=(pointer&~1)-0x08002780;
      if(!(pointer&1)||entry<0||entry>=raw.length)throw Error("Invalid Thumb pointer");
      const offset=entry&~63;
      if(!groups.has(offset))groups.set(offset,[]);
      groups.get(offset).push({type,id,entry});
    }
  }
  return [...groups].filter(([offset])=>PRIOR[offset]===undefined).map(([offset,entries])=>{
    const masks=[];
    for(let mask=0;mask<128;mask++){
      const b=block(raw,offset,mask);
      if(entries.every(({entry})=>{
        const h=half(b,entry-offset);
        return (h&0xfe00)===0xb400||(h&0xff00)===0x4800||(h&0xf800)===0x7800||(h&0xff00)===0x4600||h===0xe92d;
      }))masks.push(mask);
    }
    return {offset,entries,masks,status:"heuristic-only"};
  }).sort((a,b)=>a.offset-b.offset);
}
