import {block,word,PRIOR} from "./recover.mjs";
const FLASH=0x08002780, DEFAULT=0x08002977;
const masks=Array.from({length:128},(_,i)=>i);
function entry(raw,at,mask){
  const b=block(raw,at&~63,mask),i=at&63;
  return b[i+1]===0xb5||(b[i]===0x70&&b[i+1]===0x47)||(b[i]===0x2d&&b[i+1]===0xe9);
}
// Entry shapes are heuristics; preserve all structural alternatives.
export function vectorReport(raw){
  const valid=v=>v===0||((v&1)&&v>=FLASH&&v<FLASH+raw.length);
  return [0xc0,0x100,0x140,0x180,0x1c0].map(offset=>{
    const options=[];
    for(const mask of masks){
      const b=block(raw,offset,mask);
      const v=Array.from({length:offset===0x1c0?2:16},(_,i)=>word(b,i*4));
      if(!v.every(valid)||v.filter(x=>x===DEFAULT).length<(offset===0x1c0?2:8))continue;
      const targets=v.flatMap((pointer,i)=>{
        if(pointer===0||pointer===DEFAULT)return [];
        const at=(pointer&~1)-FLASH,prior=PRIOR[at&~63];
        return [{vector:(offset-0x80)/4+i,offset:at,prior:prior??null,
          priorEntry:prior===undefined?null:entry(raw,at,prior),
          entryMasks:masks.filter(k=>entry(raw,at,k))}];
      });
      let resetStackMatches=null;
      if(offset===0x1c0&&b[8]===0xdf&&b[9]===0xf8&&(b[11]&0xf0)===0xd0){
        const address=0x1cc+((b[11]&15)<<8)+b[10];
        resetStackMatches=address%4===0&&address>=offset&&address+4<=offset+64&&word(b,address-offset)===0x200026a8;
      }
      options.push({mask,targets,resetStackMatches});
    }
    return {offset,options,structuralMasks:options.map(x=>x.mask),
      preferredByEntryShape:options.filter(x=>x.targets.every(t=>t.entryMasks.length>0&&t.priorEntry!==false)&&x.resetStackMatches!==false).map(x=>x.mask)};
  });
}
export function uartCandidate(raw){
  const targetMasks=masks.filter(k=>{
    const b=block(raw,0x4c80,k);
    return word(b,4)===0x40013800&&b[8]===0x70&&b[9]===0x47&&b[11]===0xb5;
  });
  const sourceMasks=masks.filter(k=>{
    const b=block(raw,0x4c40,k);
    return b[16]===0x10&&b[17]===0xb5&&b[18]===0x0c&&b[19]===0x4c&&b[24]===0x20&&b[25]===0x46;
  });
  // Additional local instruction-shape evidence, not independent key recovery.
  const preferredSourceMasks=sourceMasks.filter(k=>{
    const b=block(raw,0x4c40,k);
    return b[26]===0&&b[27]===0xf0&&(b[29]&0xd0)===0xd0;
  });
  return {sourceMasks,preferredSourceMasks,targetMasks,peripheral:0x40013800,entry:0x4c50,adjacentStub:0x4c88};
}
