import {block,word,PRIOR} from "./recover.mjs";
export const REGISTERS=new Map([
 [0x40006400,"CAN1"],[0x40006600,"CAN1 filters"],[0x40013800,"USART1"],
 [0x40021000,"RCC"],[0x40022000,"FLASH"],[0x40010800,"GPIOA"],
 [0x40010c00,"GPIOB"],[0x40011000,"GPIOC"],[0x40010400,"EXTI"],
 [0x40010000,"AFIO"],[0x40020000,"DMA1"],[0xe000ed00,"SCB"],
 [0xe000e100,"NVIC"],[0xe000e010,"SysTick"]
]);
// Same-block 16-bit LDR literal shapes, not a full instruction decoder.
export function references(bytes,base){
 const refs=[];
 for(let i=0;i+1<bytes.length;i+=2){
   const h=bytes[i]|bytes[i+1]<<8;
   if((h&0xf800)!==0x4800)continue;
   const literal=((base+i+4)&~3)+4*(h&255),j=literal-base;
   if(j<0||j+4>bytes.length)continue;
   const value=word(bytes,j),peripheral=REGISTERS.get(value);
   if(peripheral)refs.push({at:base+i,literal,value,peripheral,register:(h>>8)&7});
 }
 return refs;
}
export function scan(raw){
 const rows=[];
 for(let offset=0x200;offset<0x53c0;offset+=64){
   const options=[];
   for(let mask=0;mask<128;mask++){
     const refs=references(block(raw,offset,mask),offset);
     if(refs.length)options.push({mask,refs});
   }
   if(!options.length)continue;
   const max=Math.max(...options.map(x=>x.refs.length)),prior=PRIOR[offset]??null;
   rows.push({offset,prior,options,bestMasks:options.filter(x=>x.refs.length===max).map(x=>x.mask),
     priorMatched:prior===null?null:options.some(x=>x.mask===prior),status:"heuristic-only"});
 }
 return rows;
}
// Locally inspected byte anchors, not independent proof of encryption keys.
export const LOCAL=[
 [0x900,[[0x1c,0x03],[0x1d,0x48],[0x28,0x00],[0x29,0x0c],[0x2c,0x00],[0x2d,0x10]]],
 [0x940,[[0x1a,0x03],[0x1b,0xf0],[0x1e,0x00],[0x1f,0xf0],[0x22,0x1f],[0x23,0xbd]]],
 [0x36c0,[[0,0x06],[1,0x4a],[6,0x12],[7,0x68],[12,0x14],[13,0x33],[14,0x1b],[15,0x68]]],
 [0x43c0,[[4,0x70],[5,0x47],[14,0xda],[15,0x6a],[30,0xda],[31,0x62]]],
 [0x50c0,[[0,0x08],[1,0x4c],[4,0x20],[5,0x46],[22,0x20],[23,0x46]]]
];
export function localReport(raw,rows=scan(raw)){
 return LOCAL.map(([offset,anchors])=>{
   const row=rows.find(r=>r.offset===offset);
   const masks=(row?.options??[]).map(x=>x.mask).filter(mask=>{
     const b=block(raw,offset,mask);
     return anchors.every(([i,v])=>b[i]===v);
   });
   return {offset,masks,status:masks.length===1?"unique-under-local-constraints":masks.length?"ambiguous":"conflict"};
 });
}
