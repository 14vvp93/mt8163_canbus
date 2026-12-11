import assert from "node:assert/strict";
// Android interpretation of validated UART command 0x12, not CAN IDs.
export class KeyEdges {
 constructor(profile){
  if(!["standard","mixed"].includes(profile))throw new RangeError("profile");
  this.profile=profile;this.held=0;
 }
 feed(raw){
  if(!Number.isInteger(raw)||raw<0||raw>255)throw new RangeError("key");
  if(raw===this.held)return [];
  const out=[];
  const name=v=>v===17?"MODE":v===18?(this.profile==="standard"?"PREV":"NEXT"):v===19?(this.profile==="standard"?"NEXT":"PREV"):null;
  if(this.held)out.push({raw:this.held,key:name(this.held),pressed:false});
  this.held=raw;
  if(raw)out.push({raw,key:name(raw),pressed:true});
  return out;
 }
 cancel(){this.held=0;}
}
for(const profile of ["standard","mixed"]){
 const k=new KeyEdges(profile);
 for(let raw=1;raw<256;raw++){
  const down=k.feed(raw);
  assert.equal(down.length,1);assert.equal(down[0].pressed,true);
  assert.equal(down[0].key,raw===17?"MODE":raw===18?(profile==="standard"?"PREV":"NEXT"):raw===19?(profile==="standard"?"NEXT":"PREV"):null);
  assert.deepEqual(k.feed(raw),[]);
  assert.deepEqual(k.feed(0),[{...down[0],pressed:false}]);
 }
 k.feed(17);assert.equal(k.feed(18).length,2);
 k.cancel();assert.deepEqual(k.feed(0),[]);
}
console.log("Raise key edges: both profiles, all nonzero byte values");
