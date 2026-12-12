import assert from "node:assert/strict";
import {readFileSync} from "node:fs";
import {fromLog,word} from "./recover.mjs";
import {decodeImage} from "./whole_image_codec.mjs";
import {inventoryOriginal} from "./inventory_image.mjs";
import {inspectIapVersion} from "./iap_version.mjs";
const raw=fromLog(readFileSync(new URL("./evidence/n12-original-dump.txt",import.meta.url),"utf8"));
const inv=inventoryOriginal(raw),image=decodeImage(raw);
assert.equal(word(image,0xa2c),0x08001000);
assert.deepEqual(Array.from(image.slice(0x45bc,0x45ce)),[0x10,0xb5,0x04,0x46,0xff,0xf7,0xc0,0xfa,0x24,0x68,0xff,0xf7,0x3f,0xfa,0x20,0x46,0x10,0xbd]);
for(const [from,to] of [[0x9c8,0x45bc],[0x9de,0x45bc],[0xa20,0xdfc]])assert(inv.edges.some(e=>e.from===from&&e.to===to&&e.kind==="bl"));
const f=Buffer.alloc(0x20000,255);
assert(inspectIapVersion(f).blank);
for(let n=0;n<256;n++){
 f[0x1000]=n;
 for(let j=0;j<31;j++)f[0x1001+j]=65+j%26;
 const v=inspectIapVersion(f);
 assert.equal(v.length,Math.min(n,31));assert.equal(v.bytes.length,v.length);assert.equal(v.truncated,n>31);assert(!v.compatibilityVerified);
}
assert.throws(()=>inspectIapVersion(f.subarray(1)),/128 KiB/);
console.log("IAP metadata: original read helper and 256 declared lengths verified");
