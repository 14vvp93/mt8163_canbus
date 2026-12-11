import {parseFrame} from "./raise_uart.mjs";

// Chunk parser for adapter -> Android. Call gap() at a known idle boundary.
export class RaiseStream {
  constructor(profile="old") {
    if(!["old","mixed"].includes(profile)) throw Error("Unknown profile");
    this.profile=profile;
    this.buffer=[];
    this.discarded=0;
  }
  isHeader(b) { return b===0xFD || (this.profile==="mixed" && b===0xFC); }
  drain(gap=false) {
    const out=[];
    while(this.buffer.length) {
      const b=this.buffer;
      if(!this.isHeader(b[0])) { b.shift(); this.discarded++; continue; }
      if(b.length<2) { if(!gap)break; b.shift();this.discarded++;continue; }
      const fixed=this.profile==="mixed"&&b[0]===0xFD;
      const size=fixed?6:b[1]+1;
      if(!fixed&&(size<5||size>255)) { b.shift();this.discarded++;continue; }
      if(b.length<size) { if(!gap)break; b.shift();this.discarded++;continue; }
      let frame;
      try { frame=parseFrame(b.slice(0,size),this.profile); }
      catch { b.shift();this.discarded++;continue; }
      b.splice(0,size);
      out.push(frame);
    }
    return out;
  }
  feed(bytes) {
    if(!Array.isArray(bytes)&&!(bytes instanceof Uint8Array))throw Error("Invalid chunk");
    for(const b of bytes)if(!Number.isInteger(b)||b<0||b>255)throw Error("Invalid byte");
    const out=[];
    for(const b of bytes) {
      this.buffer.push(b);
      out.push(...this.drain());
    }
    return out;
  }
  gap() { return this.drain(true); }
  reset() { this.buffer=[]; this.discarded=0; }
}
