import {readFileSync} from "node:fs";
import assert from "node:assert/strict";
import {createHash} from "node:crypto";
import {fromLog,LUT} from "./recover.mjs";
import {decodeImage} from "./whole_image_codec.mjs";
import {verifyHeader} from "./verify_header.mjs";
const raw=Uint8Array.from(fromLog(readFileSync(new URL("./evidence/n12-original-dump.txt",import.meta.url),"utf8")));
assert.equal(createHash("sha256").update(raw).digest("hex"),"263067f88b0d664c29e0dad2bf800a490ae7a124b64681f91180122512e99074");
const h=verifyHeader(raw);
assert.deepEqual([h.mask,h.key,h.length,h.checksum,h.tag],[39,180,21788,2108935,195]);
assert(h.validLength&&h.validChecksum&&h.exactHeader);
const decoded=decodeImage(raw),norm=Array.from(raw.slice(0,128),x=>(23-x)&255);
const identity=Uint8Array.from(norm.slice(64),x=>(LUT[h.mask][x]-h.key)&255);
assert.deepEqual(identity,decoded.slice(0x18a0,0x18e0));
// Independently enumerate header candidates without assuming a known NUL.
const expected=[h.length>>>24,(h.length>>>16)&255,(h.length>>>8)&255,h.length&255,h.checksum>>>24,(h.checksum>>>16)&255,(h.checksum>>>8)&255,h.checksum&255];
const candidates=[];
for(let m=0;m<128;m++){
 const k=(LUT[m][norm[32]]-expected[0])&255;
 if(expected.every((x,i)=>((LUT[m][norm[32+i]]-k)&255)===x))candidates.push([m,k]);
}
assert.deepEqual(candidates,[[39,180]]);
// Corruption diagnostics: changing raw payload alone cannot preserve the
// decoded additive sum for this chosen one-byte mutation.
const damaged=raw.slice();damaged[128]^=1;
assert(!verifyHeader(damaged).validChecksum);
assert(!verifyHeader(raw.slice(0,-1)).validLength);
console.log("Original UPG metadata: SHA, template, independent length/sum candidate and corruption checks passed");
