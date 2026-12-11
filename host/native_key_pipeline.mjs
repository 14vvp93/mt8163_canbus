import assert from "node:assert/strict";
import {parser} from "./raise_uart_host_parser.mjs";
import {decode} from "./raise_stock_host_decoder.mjs";
import {KeyEdges} from "./native_key_edges.mjs";
import {InfoController} from "../uart/info_controller.mjs";
// Offline bridge. Explicit profile; semantic intents only.
export class KeyPipeline {
 constructor(profile,options){this.profile=profile;this.parser=parser(profile);this.edges=new KeyEdges(profile);this.gesture=new InfoController(options);this.waitRelease=false;}
 feed(bytes,now){
  this.gesture.clock(now);
  const out=[];
  for(const f of this.parser.feed(bytes))for(const e of decode(this.profile,f)){
   if(e.type!=="key")continue;
   if(this.waitRelease){if(e.raw===0)this.waitRelease=false;continue;}
   // A changed nonzero code is not an observed release.
   if(e.raw&&this.edges.held&&e.raw!==this.edges.held){
    out.push(...this.gesture.abortHold(now));
    const edges=this.edges.feed(e.raw);
    for(const k of edges)if(k.pressed||k.key===null)out.push(...this.gesture.event(k.key??("RAW_"+k.raw),k.pressed,now));
   }else for(const k of this.edges.feed(e.raw))out.push(...this.gesture.event(k.key??("RAW_"+k.raw),k.pressed,now));
  }
  return out;
 }
 advance(now){return this.gesture.advance(now);}
 setInfoGate(now,gate){return this.gesture.setInfoGate(now,gate);}
 cancel(now){const out=this.gesture.cancel(now);this.waitRelease=this.waitRelease||this.edges.held!==0;this.edges.cancel();this.parser=parser(this.profile);return out;}
}
for(const profile of ["standard","mixed"]){
 const p=new KeyPipeline(profile);
 const send=(raw,t)=>p.feed([profile==="standard"?253:252,4,18,raw,(22+raw)&255],t);
 assert.deepEqual(send(17,0),[]);
 assert.deepEqual(send(0,100),[{type:"mediaModeTap"}]);
 assert.deepEqual(send(17,200),[]);
 assert.deepEqual(p.advance(1400),[{type:"enterInfo"}]);
 assert.deepEqual(send(0,1500),[]);
 assert.deepEqual(send(profile==="standard"?19:18,1600),[]);
 assert.deepEqual(send(0,1700),[{type:"nextCandidate"}]);
 assert.deepEqual(send(profile==="standard"?18:19,1800),[]);
 assert.deepEqual(send(0,1900),[{type:"prevUnresolved"}]);
 assert.deepEqual(p.cancel(2000),[{type:"exitInfo",reason:"cancel"}]);
 assert.deepEqual(send(0,2100),[]);
}
console.log("Stock UART gesture pipeline passed both profiles");
