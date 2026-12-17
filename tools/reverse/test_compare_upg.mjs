import assert from "node:assert/strict";
import {readFileSync} from "node:fs";
import {fromLog} from "./recover.mjs";
import {decodeImage} from "./whole_image_codec.mjs";
import {compareDecoded,compareUpg,referenceRanges} from "./compare_upg.mjs";
const raw=Uint8Array.from(fromLog(readFileSync(new URL("./evidence/n12-original-dump.txt",import.meta.url),"utf8")));
const original=decodeImage(raw),report=compareUpg(raw,raw);
assert(report.isOriginal&&report.passesConservativeComparison&&!report.deploymentApproved);
assert.equal(report.diff.changedPayloadBytes,0);
for(const [name,start,end] of referenceRanges){
 for(const offset of [start,end-1]){
  const altered=original.slice();altered[offset]^=1;
  const d=compareDecoded(original,altered);
  assert(!d.preservesReferenceRegions&&d.changedPayloadBytes===1);
  assert.equal(d.firstChangedOffset,offset);
  assert.equal(d.lastChangedOffset,offset);
  assert(!d.protectedRanges.find(r=>r.name===name).unchanged);
 }
}
const altered=original.slice();altered[0x200]^=1;
assert(compareDecoded(original,altered).preservesReferenceRegions);
assert(!compareDecoded(original,original.slice(0,-1)).preservesReferenceRegions);
assert(!compareDecoded(original,new Uint8Array(original.length+1)).sameLength);
const damaged=raw.slice();damaged[128]^=1;
assert(!compareUpg(raw,damaged).passesConservativeComparison);
const badIdentity=raw.slice();badIdentity[64]^=1;
assert(!compareUpg(raw,badIdentity).passesConservativeComparison);
assert.throws(()=>compareUpg(damaged,raw),/reference/i);
assert.throws(()=>compareUpg(raw,raw.slice(0,128)),/truncated/i);
console.log("UPG comparison: exact reference, five protected ranges, length, corruption, and no approval");
