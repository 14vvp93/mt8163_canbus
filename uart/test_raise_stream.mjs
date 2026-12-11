import {encodeFrame,parseFrame} from "./raise_uart.mjs";
import {RaiseStream} from "./raise_stream.mjs";

let n=0;
const eq=(a,b)=>{if(JSON.stringify(a)!==JSON.stringify(b))throw Error(JSON.stringify({a,b}));n++;};
for(const profile of ["old","mixed"]){
  const h=profile==="old"?253:252;
  const samples=[encodeFrame(h,0x12,[17]),encodeFrame(h,0x40,[0xFD,0xFC,0,75,0,65,1,244]),encodeFrame(h,0x77,Array(251).fill(0x55))];
  if(profile==="mixed")samples.push([253,254,1,2,3,4]);
  for(const f of samples){
    const expected=parseFrame(f,profile);
    for(let i=0;i<=f.length;i++){
      const s=new RaiseStream(profile);
      eq([...s.feed(f.slice(0,i)),...s.feed(f.slice(i))],[expected]);
      eq(s.buffer.length,0);
    }
    const s=new RaiseStream(profile);
    eq(f.flatMap(b=>s.feed([b])),[expected]);
    eq(s.discarded,0);
  }
  const stream=samples.flat(), expected=samples.map(f=>parseFrame(f,profile));
  for(let width=1;width<=32;width++){
    const s=new RaiseStream(profile);let out=[];
    for(let i=0;i<stream.length;i+=width)out.push(...s.feed(stream.slice(i,i+width)));
    eq(out,expected);
  }
  const s=new RaiseStream(profile);
  eq(s.feed([0,1,2,3,...samples[0]]),[expected[0]]);
  eq(s.discarded,4);
  const bad=samples[0].slice();bad[bad.length-1]^=1;
  eq(s.feed([...bad,...samples[0]]),[expected[0]]);
  s.reset();
  eq(s.feed([h,254,0,0,...samples[0]]),[]);
  eq(s.gap(),[expected[0]]);
  eq(s.buffer.length,0);
  s.feed([h]);eq(s.gap(),[]);eq(s.buffer.length,0);
  s.reset();eq(s.discarded,0);
  eq(s.feed(Uint8Array.from(samples[0])),[expected[0]]);
  let badChunk=false;try{s.feed([h,-1])}catch{badChunk=true;}eq(badChunk,true);eq(s.buffer.length,0);
  for(let i=0;i<1000;i++){s.feed([0]);if(s.buffer.length>254)throw Error("Buffer bound");}
  eq(s.buffer.length,0);
}
console.log(`${n} assertions passed`);
