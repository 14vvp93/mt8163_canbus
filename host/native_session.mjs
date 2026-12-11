import {NativeParser, encode} from "./native_uart.mjs";
const dlcs = new Map([[0x201,8],[0x420,8],[0x265,2],[0x433,8],[0x285,3],[0x400,8],[0x460,8],[0x2a0,4],[0x295,7],[0x43e,8]]);
const u32 = (p,i) => (p[i] | p[i+1]<<8 | p[i+2]<<16 | p[i+3]<<24) >>> 0;
export class NativeSession {
  constructor() { this.requestSeq=0; this.begin(); }
  begin() {
    this.parser=new NativeParser();
    this.ready=false; this.expected=null; this.gaps=0;
    this.samples=new Map(); this.diagnostics=null; this.capabilities=0;
    this.lastReceive=null;
    return encode(1,this.requestSeq++ & 65535);
  }
  feed(bytes,now) {
    for (const b of bytes) {
      const f=this.parser.push(b);
      if (!f) continue;
      const p=f.payload;
      if (f.type===2 && p.length===8 && !this.ready) {
        this.capabilities=u32(p,0);
        if (!(this.capabilities&1)) continue;
        this.ready=true; this.expected=(f.seq+1)&65535;
        this.lastReceive=now; continue;
      }
      if (!this.ready) continue;
      if (f.seq!==this.expected) {
        this.gaps++;
        // A gap invalidates cached state; new valid samples can repopulate it.
        this.samples.clear(); this.diagnostics=null;
      }
      this.expected=(f.seq+1)&65535;
      if (f.type===16 && p.length>=7) {
        const id=p[4]|p[5]<<8, dlc=p[6];
        if (dlcs.get(id)!==dlc || p.length!==7+dlc) continue;
        this.samples.set(id,{tick:u32(p,0),data:p.slice(7),received:now});
        this.lastReceive=now;
      } else if (f.type===17 && p.length===16) {
        this.diagnostics={tick:u32(p,0),canDropped:u32(p,4),uartDropped:u32(p,8),coalesced:u32(p,12)};
        this.lastReceive=now;
      }
    }
  }
  read(id,now,maxAge=2000) {
    const s=this.samples.get(id);
    return this.ready && s && now>=s.received && now-s.received<=maxAge ? {...s,data:s.data.slice()} : null;
  }
  expired(now,timeout=3000) {
    return !this.ready || this.lastReceive===null || now-this.lastReceive>timeout;
  }
}
