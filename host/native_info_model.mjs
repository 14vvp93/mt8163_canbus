// Offline timing policy, not measured stock timing. No device I/O.
import assert from "node:assert/strict";
export class InfoPulse {
 constructor(){this.until=null;this.last=null;}
 start(now,reset=false){
  if(!Number.isFinite(now)||this.until!==null|| (this.last!==null&&now<this.last))return false;
  this.last=now;this.until=now+(reset?1500:200);return true;
 }
 step(now,gate){
  if(!Number.isFinite(now)||!gate||(this.last!==null&&now<this.last)){this.cancel();return false;}
  this.last=now;
  if(this.until===null)return false;
  if(now>=this.until){this.cancel();return false;}
  return true;
 }
 cancel(){this.until=null;}
}
const p=new InfoPulse();
assert.equal(p.start(0),true);
assert.equal(p.step(0,true),true);
assert.equal(p.start(100),false);
assert.equal(p.step(199,true),true);
assert.equal(p.step(200,true),false);
assert.equal(p.start(300,true),true);
assert.equal(p.step(1799,true),true);
assert.equal(p.step(1800,true),false);
assert.equal(p.start(1900),true);
assert.equal(p.step(1950,false),false);
assert.equal(p.step(1960,true),false);
assert.equal(p.start(2000),true);
assert.equal(p.step(1999,true),false);
assert.equal(p.start(2100),true);
p.cancel();
assert.equal(p.step(2101,true),false);
console.log("INFO pulse lifecycle: 15 assertions passed");
