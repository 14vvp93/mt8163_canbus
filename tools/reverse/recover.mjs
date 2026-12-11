// Offline recovery of the analyzed MZD-RZ-05-0113-N12.upg only.
// No guessed blocks are silently included in the anchored export.
export function fromLog(log) {
  const alphabet="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  const result=[];
  for(const m of log.matchAll(/FW_DUMP ([0-9a-f]{8}) ([A-Za-z0-9+/=]+)/g)){
    let offset=parseInt(m[1],16), n=0, b=0;
    for(const c of m[2]){
      if(c==="=")break;
      b=b<<6|alphabet.indexOf(c);n+=6;
      if(n>=8){n-=8;const v=(b>>n)&255;
        if(result[offset]!==undefined&&result[offset]!==v)throw Error("Conflicting dump");
        result[offset++]=v;
      }
    }
  }
  if(result.length!==21916)throw Error("Unexpected dump size");
  for(let i=0;i<result.length;i++)if(result[i]===undefined)throw Error("Missing dump byte");
  return result;
}
export const LUT=Array.from({length:128},(_,mask)=>{
  const p=[0,1,2,3,4,5,6,7];
  for(let i=0;i<7;i++)if(mask>>i&1)[p[i],p[7]]=[p[7],p[i]];
  return Array.from({length:256},(_,x)=>p.reduce((v,j,i)=>v|((x>>i&1)<<j),0));
});
export function block(raw,offset,mask){
  if(!Number.isInteger(offset)||offset<0||offset%64||offset>=raw.length||!LUT[mask])throw Error("Invalid block");
  return raw.slice(offset,offset+64).map(x=>LUT[mask][(23-x)&255]);
}
export function candidates(raw,offset,anchors){
  return LUT.flatMap((_,mask)=>{
    const bytes=block(raw,offset,mask);
    return anchors.every(([i,v])=>bytes[i]===v)?[mask]:[];
  });
}
export const word=(b,i)=>(b[i]|b[i+1]<<8|b[i+2]<<16|b[i+3]<<24)>>>0;
export const u32=(i,v)=>Array.from({length:4},(_,j)=>[i+j,(v>>>(8*j))&255]);
// Evidence anchors are local, not a proof that every instruction is correct.
export const ANCHORS={
  0x80:[...u32(0,0x200026a8),...u32(4,0x0800295d)],
  0x540:[...u32(28,0x20000574),[8,0x10],[9,0x47]],
  0x600:[...u32(44,0x2000081c),...u32(48,0x20000c28),...u32(52,0x40006400)],
  0x640:[...u32(8,0x40006400),[12,0x2d],[13,0xe9],[14,0xf0],[15,0x41]],
  0x2140:[...u32(16,0x40006600),...u32(20,0x40006000),[12,0xf0],[13,0xbd]],
  0x21c0:[...u32(4,0x40006400),...u32(8,0x20000c50),[20,0x10],[21,0xb5]],
  0x2440:[...u32(40,0x2000081c),[44,0x10],[45,0xb5]],
  0x2700:[...u32(0,0x20001164),...u32(4,0x200003fc),...u32(40,0x200003b4)],
  0x2cc0:[...u32(28,0x20000404),...u32(32,0x200000ec),...u32(36,0x200000eb)],
  0x4540:[...u32(8,0x40021000),...u32(20,8000000),...u32(28,24000000)],
  0x5000:[...u32(48,0x200003ca),...u32(52,0x20000028),[4,0x10],[5,0xb5]]
};
// Prior local disassembly choices. They remain candidates unless independently anchored.
export const PRIOR={0x1c0:111,0x280:69,0x2c0:68,0x500:54,0x540:65,0x600:43,0x640:64,0x6c0:73,0x700:94,0x740:53,0x780:68,0x7c0:85,0x840:22,0x880:58,0xac0:62,0xb00:91,0xb40:98,0xb80:55,0xbc0:53,0xc80:48,0xcc0:56,0xdc0:49,0xe00:60,0xe40:73,0xe80:93,0xec0:70,0xf00:64,0xf40:94,0x1040:39,0x1080:72,0x10c0:38,0x1100:47,0x1180:65,0x11c0:56,0x1200:77,0x1240:61,0x1280:71,0x1380:51,0x1740:54,0x1840:64,0x1f80:30,0x2000:38,0x2040:45,0x2080:61,0x2140:11,0x2180:80,0x21c0:30,0x2200:106,0x2300:64,0x2340:78,0x2380:75,0x2440:36,0x2480:79,0x2500:26,0x2540:49,0x2640:70,0x2680:70,0x26c0:38,0x2700:30,0x2740:42,0x2780:66,0x27c0:42,0x2940:90,0x29c0:75,0x2a00:53,0x2a40:35,0x2a80:25,0x2c40:28,0x2cc0:112,0x2d40:56,0x2e00:85,0x2e40:64,0x2e80:49,0x2f00:60,0x2f40:62,0x2fc0:69,0x30c0:69,0x3540:42,0x3580:89,0x35c0:22,0x3600:85,0x3640:44,0x4380:63,0x4400:0,0x4440:5,0x4540:56,0x46c0:48,0x4800:43,0x4880:67,0x4a80:25,0x4dc0:40,0x4e80:36,0x4ec0:47,0x5000:13,0x51c0:81,0x5240:81,0x5280:48,0x52c0:30,0x53c0:5,0x5400:82,0x5440:58,0x5480:76,0x54c0:51,0x5500:68,0x5540:45,0x5580:79};
export function report(raw){
  return Array.from({length:Math.ceil(raw.length/64)},(_,i)=>{
    const offset=i*64, anchors=ANCHORS[offset], prior=PRIOR[offset]??null;
    const masks=anchors?candidates(raw,offset,anchors):[];
    const unique=new Set(masks.map(k=>block(raw,offset,k).join(","))).size;
    return {offset,prior,anchorMasks:masks,distinctAnchoredBytes:unique,
      status:anchors?(unique===1?"unique-under-anchors":unique?"ambiguous":"conflict"):prior!==null?"prior-candidate":"unknown"};
  });
}
export function recoverRam(raw){
  const compressed=block(raw,0x53c0,5).slice(40);
  for(let i=0;i<7;i++)compressed.push(...block(raw,0x5400+i*64,[82,58,76,51,68,45,79][i]));
  let p=0;const out=[];
  function read(){if(p>=compressed.length)throw Error("Truncated RAM stream");return compressed[p++];}
  while(out.length<1524){
    const c=read(),l=((c&7)||read())-1,b=(c>>4)||read();
    if(l<0)throw Error("Invalid literal length");
    for(let j=0;j<l;j++)out.push(read());
    if(c&8){const delta=read();if(!delta||delta>out.length)throw Error("Invalid backreference");
      for(let j=0;j<b+2;j++)out.push(out[out.length-delta]);
    }else for(let j=0;j<b;j++)out.push(0);
    if(out.length>1524)throw Error("RAM overflow");
  }
  return out;
}
