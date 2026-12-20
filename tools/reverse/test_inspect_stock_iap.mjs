import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import { fromLog, LUT } from "./recover.mjs";
import { decodeIapBlock, inspectDecodedHeader, inspectOriginal, inspectBackup, hashes } from "./inspect_stock_iap.mjs";

// Metadata bytes from pinned IAP at 0x1020..0x105F (not executable code).
const identity = Buffer.from("56574e5a3030302d585033383430302d565730303030312d437573743030302d507274303030302d313731313131612d5630303131313100ffffffffffffff00", "hex");
const raw = Uint8Array.from(fromLog(readFileSync(new URL("./evidence/n12-original-dump.txt", import.meta.url), "utf8")));
const report = inspectOriginal(raw, identity);
assert.deepEqual(report.header, { key: 180, storedChecksum: 119, calculatedChecksum: 119, checksumMatches: true,
  payloadLength: 21788, payloadSum: 2108935, requiredIdentityBytes: 56, mismatches: [], identityMatches: true });
assert.equal(report.payloadSha256, hashes.application);
assert.equal(report.applicationLimitBytes, 118784);
assert.equal(report.payloadLengthMatches && report.payloadSumMatches && report.matchesExternalApplication && report.alignment4, true);
assert.equal(report.deploymentApproved, false);

// Exhaustive bit-permutation cross-check for every possible population-count mask;
// use a 128-byte synthetic vector, never a firmware file.
let permutations = 0;
for (let n = 0; n < 128; n++) {
  for (let value = 0; value < 256; value++) {
    const bits = value.toString(2).replace(/0/g, "").length;
    const vector = new Uint8Array(128);
    vector[0] = value;
    let left = (n - bits + 128) & 127;
    for (let i = 1; left; i++) { const k = Math.min(left, 8); vector[i] = (1 << k) - 1; left -= k; }
    const input = Uint8Array.from(vector, b => (23 - b) & 255);
    assert.equal(decodeIapBlock(input)[0], LUT[n][value]);
    permutations++;
  }
}

const h = decodeIapBlock(raw.subarray(0, 128));
for (let i = 0; i < h.length; i++) {
  const changed = h.slice(); changed[i] ^= 1;
  assert.equal(inspectDecodedHeader(changed, identity).checksumMatches, false, "single bit at " + i);
}
// Loader ORs the two selection bitmaps, not AND. No on-disk modified headers.
for (let i = 0; i < 64; i++) {
  const other = Buffer.from(identity); other[i] ^= 1;
  const r = inspectDecodedHeader(h, other);
  if (i < 56) assert(r.mismatches.includes(i));
}
const wrong = h.slice(); wrong[64] ^= 1;
assert.deepEqual(inspectDecodedHeader(wrong, identity).mismatches, [0]);
const minimal = new Uint8Array(128), a = new Uint8Array(64);
minimal[64] = 1; minimal[120] = 128;
assert.deepEqual(inspectDecodedHeader(minimal, a).mismatches, [0]);
minimal[120] = 0; a[56] = 128;
assert.deepEqual(inspectDecodedHeader(minimal, a).mismatches, [0]);
a[56] = 0;
assert.equal(inspectDecodedHeader(minimal, a).identityMatches, true);
assert.throws(() => inspectOriginal(raw.subarray(1), identity), /exact archived/);
assert.throws(() => inspectBackup(raw, new Uint8Array(10240), new Uint8Array(21788), new Uint8Array(131072)), /pinned loader/);
assert.throws(() => decodeIapBlock(new Uint8Array(0)), /length/);
assert.throws(() => decodeIapBlock(new Uint8Array(129)), /length/);
console.log("Stock IAP header, payload and " + permutations + " bit-permutation cases passed");

// Full reference offsets 0x4001 and 0x7b74, relative to app base 0x2800.
// The second string is not NUL-terminated. Compare exact bytes only.
const appBytes = Buffer.alloc(report.payloadBytes);
for (let i = 128; i < raw.length; i += 64)
  appBytes.set(decodeIapBlock(raw.subarray(i, i + 64)), i - 128);
const versionTags = [...appBytes.toString("latin1").matchAll(/MZD-RZ-05-[0-9]{4}-N12/g)]
  .map(m => [m.index, m[0]]);
assert.deepEqual(versionTags, [[0x1801, "MZD-RZ-05-0113-N12"], [0x5374, "MZD-RZ-05-0113-N12"]]);
console.log("Archived application version tags:", JSON.stringify(versionTags));

// Version fragment only, from the target log. Ignore the byte after NUL.
const versionWords = [0x2d445a4d, 0x302d5a52, 0x31302d35, 0x4e2d3231, 0x003231];
const targetBytes = Buffer.alloc(versionWords.length * 4);
versionWords.forEach((word, i) => targetBytes.writeUInt32LE(word, i * 4));
assert.equal(targetBytes.indexOf(0), 18);
const targetTag = targetBytes.toString("latin1", 0, targetBytes.indexOf(0));
assert.equal(targetTag, "MZD-RZ-05-0112-N12");
assert.ok(versionTags.every(([, tag]) => tag !== targetTag));
console.log("Target runtime tag differs from archived application:", targetTag);
