// Proposed gesture policy only. Inputs are normalized events, not decoded CAN.
import assert from "node:assert/strict";
export class Buttons {
 constructor(){this.active=false;this.down=null;this.last=-Infinity;}
 cancel(){this.active=false;this.down=null;}
 event(key,pressed,now){
  if(!Number.isFinite(now)||now<this.last){this.cancel();return null;}
  this.last=now;
  if(!["MODE","PREV","NEXT"].includes(key))return null;
  if(pressed){
   if(!this.down)this.down={key,now};
   return null;
  }
  if(!this.down||this.down.key!==key)return null;
  const long=now-this.down.now>=1000;
  this.down=null;
  if(key==="MODE"&&long){this.active=!this.active;return this.active?"ENTER":"EXIT";}
  if(!this.active)return null;
  if(key==="NEXT")return long?"RESET":"INFO";
  if(key==="PREV"&&!long)return "PREV_UNRESOLVED";
  return null;
 }
}
const b=new Buttons();
const tap=(k,t,d)=>{assert.equal(b.event(k,true,t),null);return b.event(k,false,t+d);};
assert.equal(tap("NEXT",0,100),null);
assert.equal(tap("MODE",200,999),null);
assert.equal(tap("MODE",1300,1000),"ENTER");
assert.equal(tap("NEXT",2400,100),"INFO");
assert.equal(tap("NEXT",2600,1000),"RESET");
assert.equal(tap("PREV",3700,100),"PREV_UNRESOLVED");
assert.equal(tap("MODE",3900,1000),"EXIT");
assert.equal(tap("NEXT",5000,100),null);
b.event("MODE",true,5200);b.cancel();
assert.equal(b.event("MODE",false,6500),null);
console.log("Steering gesture policy assertions passed");
