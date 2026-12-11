// Offline model of selected Raise behavior; no CAN or serial I/O.
import {encodeFrame, parseFrame} from "./raise_uart.mjs";

export class RaiseEmulator {
  constructor(profile="old") {
    if (!["old","mixed"].includes(profile)) throw new Error("Unknown profile");
    this.profile=profile;
    this.state={infoMode:0,infoPressed:false,model:0,hour:0,minute:0,doors:0,outdoorRaw:120,climate:[0,0,0,14,255,0,0,0,255],trip:[0,0,0,0,0,0,0,0],eq:[16,8,10,10,0,0]};
  }
  // Android -> adapter always uses length-prefixed FD, including mixed profile.
  receive(bytes) {
    const {id,payload:p}=parseFrame(bytes,"old");
    const s=this.state;
    switch(id) {
      case 0x06: {
        if(p.length!==2) return {status:"unsupported",frames:[]};
        const pressed=Boolean(p[1]&0x80);
        if(pressed&&!s.infoPressed) s.infoMode=(s.infoMode+1)%5;
        s.infoPressed=pressed;
        break;
      }
      case 0x85:
        if(p.length!==2) throw new Error("Invalid clock payload");
        if((p[0]&127)<24) s.hour=p[0]&127;
        if(p[1]<60) s.minute=p[1];
        break;
      case 0xE2:
        if(p.length!==1) throw new Error("Invalid model payload");
        s.model=p[0];break;
      case 0x90:
        if(this.profile==="old"&&p.length===1&&p[0]===0x31) return {status:"ok",frames:[this.emit(0x31,s.eq)]};
        return {status:"unsupported",frames:[]};
      default:return {status:"unsupported",frames:[]};
    }
    return {status:"ok",frames:[]};
  }
  emit(id,payload) {
    // Mixed decoder's EQ arrives in FD fixed format, not as a normal FC 0x31.
    // Keep unverified mixed EQ response out of the simulation.
    if(this.profile==="mixed"&&id!==0x12&&id!==0x40) throw new Error("Unverified mixed message");
    return encodeFrame(this.profile==="old"?0xFD:0xFC,id,payload);
  }
  key(code){return this.emit(0x12,[code]);}
  telemetry(){
    const s=this.state;
    if(this.profile==="old")return [this.emit(0x40,[s.doors]),this.emit(0x27,[s.outdoorRaw]),this.emit(0x21,s.climate)];
    return [this.emit(0x40,[(s.doors&0xF0)|(s.trip[0]&1),...s.trip.slice(1)])];
  }
  // Scenario model, NOT an implementation of Android's LSPosed hook.
  // Simulates an external bridge sending INFO only on a MODE rising edge.
  modeBridge(code){
    if(code===0x11&&!this.modeHeld){this.modeHeld=true;return [encodeFrame(0xFD,6,[0,128])];}
    if(code===0&&this.modeHeld){this.modeHeld=false;return [encodeFrame(0xFD,6,[0,0])];}
    return [];
  }
}
