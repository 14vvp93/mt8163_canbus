import assert from "node:assert/strict";
import {inspectBackup,inspectJournal,verifyBackup} from "./verify_backup.mjs";
const ref=Buffer.alloc(0x551c,0x42),a=Buffer.alloc(0x20000,255);
a[0]=1;ref.copy(a,0x2800);
const p=a.subarray(0x1f000+32*64,0x1f000+33*64);
p.fill(0);p.writeUInt32LE(0x5a5a5a5a,0);p[4]=32;p.writeUInt32LE(0xa5a5a5a5,44);
p.writeUInt32LE(p.subarray(0,48).reduce((x,y)=>x+y,0),48);
let b=Buffer.from(a),r=inspectBackup(a,b,ref);
assert(r.candidate&&r.identical&&r.applicationMatch&&!r.restorationVerified);
assert.equal(r.journal.highestValid,32);
assert.equal(r.regions.reduce((n,x)=>n+x.bytes,0),0x20000);
for(const offset of [0,0x2800,0x7d1c,0x1f000]){
 b=Buffer.from(a);b[offset]^=1;r=inspectBackup(a,b,ref);assert(!r.candidate&&!r.identical);
 assert.equal(r.regions.filter(x=>!x.identical).length,1);
}
b=Buffer.from(a);b[0x2800]^=1;assert(!inspectBackup(b,b,ref).applicationMatch);
b=Buffer.from(a);b.fill(255,0,0x2800);assert(!inspectBackup(b,b,ref).candidate);
p[5]^=1;assert.equal(inspectJournal(a.subarray(0x1f000)).validCount,0);
assert.throws(()=>inspectBackup(a.subarray(1),a,ref),/128 KiB/);
assert.throws(()=>inspectBackup(a,a,ref.subarray(1)),/length/);
assert.throws(()=>verifyBackup(a,a,Buffer.alloc(21916)),/SHA256/);
console.log("Backup audit: size, reference, region mismatch, journal and SHA gates passed");
