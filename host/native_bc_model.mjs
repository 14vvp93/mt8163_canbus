import {Buttons} from "./native_buttons_model.mjs";
import {InfoPulse} from "./native_info_model.mjs";
import {infoState} from "./display_model.mjs";
import assert from "node:assert/strict";
// No CAN TX. Caller supplies fresh gate and monotonic time.
export class BcModel {
 constructor(){this.buttons=new Buttons();this.pulse=new InfoPulse();}
 cancel(){this.buttons.cancel();this.pulse.cancel();}
 event(key,pressed,now,gate){
  if(!gate){this.cancel();return null;}
  const action=this.buttons.event(key,pressed,now);
  if(!this.buttons.active)this.pulse.cancel();
  if(action==="INFO"||action==="RESET")return this.pulse.start(now,action==="RESET")?action:"BUSY";
  return action;
 }
 frame(template,now,gate){
  if(!gate){this.cancel();return Uint8Array.from(template);}
  return infoState(template,this.pulse.step(now,gate),gate);
 }
}
const b=new BcModel(),f=Uint8Array.of(1,2,3,4,0x80,6,7,8);
const tap=(key,t,d)=>{b.event(key,true,t,true);return b.event(key,false,t+d,true);};
assert.equal(tap("MODE",0,1000),"ENTER");
assert.equal(tap("NEXT",1100,100),"INFO");
assert.equal(b.frame(f,1200,true)[4],0x88);
assert.equal(b.frame(f,1400,true)[4],0x80);
assert.equal(tap("PREV",1500,100),"PREV_UNRESOLVED");
assert.equal(tap("NEXT",1700,1000),"RESET");
assert.equal(b.frame(f,2700,true)[4],0x88);
assert.deepEqual(b.frame(f,2800,false),f);
assert.equal(b.frame(f,2900,true)[4],0x80);
assert.equal(tap("NEXT",3000,100),null);
console.log("BC integration assertions passed");
