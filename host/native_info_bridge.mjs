import assert from "node:assert/strict";
import {KeyPipeline} from "./native_key_pipeline.mjs";
import {InfoPulse} from "./native_info_model.mjs";
import {infoState} from "./display_model.mjs";
// Offline only. Gate freshness is the caller's responsibility.
export class InfoBridge {
 constructor(profile){this.keys=new KeyPipeline(profile);this.pulse=new InfoPulse();}
 apply(events,now,gate){
  this.pulse.step(now,gate);
  if(!gate){this.pulse.cancel();return events.filter(e=>e.type==="pass"||e.type==="mediaModeTap");}
  return events.map(e=>{
   if(e.type==="exitInfo")this.pulse.cancel();
   if(e.type==="nextCandidate"||e.type==="resetCandidate")
    return {...e,accepted:this.pulse.start(now,e.type==="resetCandidate")};
   return e;
  });
 }
 feed(bytes,now,gate){return this.apply(this.keys.feed(bytes,now),now,gate);}
 advance(now,gate){return this.apply(this.keys.advance(now),now,gate);}
 frame(template,now,gate){return infoState(template,this.pulse.step(now,gate),gate);}
 cancel(now){this.pulse.cancel();return this.keys.cancel(now);}
}
for(const profile of ["standard","mixed"]){
 const b=new InfoBridge(profile),f=Uint8Array.of(0,0,0,0,128,0,0,0);
 const send=(raw,t,gate=true)=>b.feed([profile==="standard"?253:252,4,18,raw,(22+raw)&255],t,gate);
 send(17,0);b.advance(1200,true);send(0,1300);
 send(profile==="standard"?19:18,1400);
 assert.deepEqual(send(0,1500),[{type:"nextCandidate",accepted:true}]);
 assert.equal(b.frame(f,1500,true)[4],136);
 assert.equal(b.frame(f,1700,true)[4],128);
 send(profile==="standard"?19:18,1800);
 assert.deepEqual(b.advance(3000,true),[{type:"resetCandidate",accepted:true}]);
 assert.equal(b.frame(f,3000,true)[4],136);
 assert.equal(b.frame(f,3100,false)[4],128);
 assert.equal(b.frame(f,3200,true)[4],128);
 b.cancel(3300);
}
console.log("Offline INFO bridge: both profiles passed");
