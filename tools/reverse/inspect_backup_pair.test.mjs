import assert from "node:assert/strict";
import {inspectPair} from "./inspect_backup_pair.mjs";
const a=Buffer.alloc(131072,255);
a[0]=1; a[0x2800]=2;
const good=inspectPair(a,Buffer.from(a));
assert.equal(good.consistentNonuniformPair,true);
assert.equal(good.referenceMatch,null);
assert.equal(good.restorationVerified,false);
assert.equal(good.provenanceVerified,false);
const b=Buffer.from(a); b[0x2800]=3;
assert.equal(inspectPair(a,b).consistentNonuniformPair,false);
assert.equal(inspectPair(a,b).regions[1].identical,false);
for(const v of [0,255,42]){
 const blank=Buffer.alloc(131072,v);
 assert.equal(inspectPair(blank,blank).consistentNonuniformPair,false);
}
const noBoot=Buffer.alloc(131072,255); noBoot[0x2800]=2;
assert.equal(inspectPair(noBoot,noBoot).consistentNonuniformPair,false);
assert.throws(()=>inspectPair(a,a.subarray(1)));
console.log("backup pair synthetic regression passed");
