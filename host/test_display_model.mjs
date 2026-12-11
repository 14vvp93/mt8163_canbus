import assert from "node:assert/strict";
import {displayText,infoState} from "./display_model.mjs";
const a=Uint8Array.of(0xc0,1,2,3,4,5,6,7);
const b=Uint8Array.of(0x87,8,9,10,11,12,13,14);
const spi=Uint8Array.from({length:14},(_,i)=>i+128);
const original=[...a,...b,...spi];
for(let len=0;len<=12;len++){
 const text="MAZDA 3 BK!!".slice(0,len);
 const r=displayText(text,a,b,spi);
 assert.equal(r.first[0],0xc0);
 assert.equal(r.second[0],0x87);
 assert.equal(Buffer.from([...r.first.slice(1),...r.second.slice(1)]).toString("ascii"),text.padEnd(14));
 assert.equal(Buffer.from(r.spi.slice(0,12)).toString("ascii"),text.padEnd(12));
 assert.deepEqual(r.spi.slice(12),spi.slice(12));
}
assert.deepEqual([...a,...b,...spi],original);
for(const text of ["1234567890123","Мазда","A\0B","A\nB"])assert.throws(()=>displayText(text,a,b,spi),RangeError);
for(let v=0;v<256;v++){
 const f=Uint8Array.of(1,2,3,4,v,6,7,8);
 for(const gate of [false,true])for(const pressed of [false,true]){
  const expected=f.slice();
  if(gate)expected[4]=pressed?v|8:v&~8;
  assert.deepEqual(infoState(f,pressed,gate),expected);
  assert.equal(f[4],v);
 }
}
console.log("LCD: 13 text lengths, invalid input, immutable templates; INFO: 1024 bit cases");
