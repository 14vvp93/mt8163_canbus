// Read-only analysis of the pinned third-party N12 IAP and archived original UPG.
// No image generation, serial access, hardware commands or deployment approval.
import { createHash } from "node:crypto";
import { readFileSync } from "node:fs";
import { pathToFileURL } from "node:url";
import { fromLog } from "./recover.mjs";

export const hashes = Object.freeze({
  loader: "8857c668574ec68f1119850e5e3514eb5727a54f7f114fb7793fa81abf52dd50",
  application: "3d6d2f68e81bf8030ec029109cd9898067788e464104fdc34c8c4ca9ca8b0101",
  full: "7bcba9bae9c3d0adfd806d4c6a104c510f9179e56b891ad8d7e08fcd4e92bc0a",
  upg: "263067f88b0d664c29e0dad2bf800a490ae7a124b64681f91180122512e99074"
});
const sha = bytes => createHash("sha256").update(bytes).digest("hex");
const pop = n => n.toString(2).replace(/0/g, "").length;
const sum = bytes => bytes.reduce((s, b) => (s + b) >>> 0, 0);
const equal = (a, b) => Buffer.from(a).equals(Buffer.from(b));
const be32 = (a, i) => Buffer.from(a.subarray(i, i + 4)).readUInt32BE();
const le32 = (a, i) => Buffer.from(a.subarray(i, i + 4)).readUInt32LE();

// Direct transcription of IAP offsets 0C90..0D30 (readonly, independent of LUT).
export function decodeIapBlock(raw) {
  if (!raw.length || raw.length > 128) throw Error("Invalid IAP block length");
  const norm = Uint8Array.from(raw, b => (23 - b) & 255);
  const count = norm.reduce((s, b) => (s + pop(b)) & 255, 0);
  const positions = [7, 6, 5, 4, 3, 2, 1, 0];
  for (let i = 0; i < 8; i++) {
    if (count & (1 << i)) [positions[i], positions[7]] = [positions[7], positions[i]];
  }
  const table = Array(8);
  positions.forEach((p, i) => { table[p] = 1 << i; });
  return Uint8Array.from(norm, b => table.reduce((v, mask, i) => v | ((b & mask) ? 128 >> i : 0), 0));
}

// 1D88..1E58: header integrity precedes subtraction and identity comparison.
export function inspectDecodedHeader(decoded, loaderIdentity) {
  if (decoded.length !== 128 || loaderIdentity.length !== 64) throw Error("Invalid header/identity length");
  const key = decoded[40], storedChecksum = decoded[41];
  const calculatedChecksum = (sum(decoded) - storedChecksum) & 255;
  const plain = Uint8Array.from(decoded, b => (b - key) & 255);
  const identity = plain.subarray(64);
  const required = [], mismatches = [];
  for (let i = 0; i < 64; i++) {
    if ((identity[56 + (i >> 3)] | loaderIdentity[56 + (i >> 3)]) & (128 >> (i & 7))) {
      required.push(i);
      if (identity[i] !== loaderIdentity[i]) mismatches.push(i);
    }
  }
  return { key, storedChecksum, calculatedChecksum,
    checksumMatches: storedChecksum === calculatedChecksum,
    payloadLength: be32(plain, 32), payloadSum: be32(plain, 36),
    requiredIdentityBytes: required.length, mismatches,
    identityMatches: mismatches.length === 0 };
}

export function inspectOriginal(raw, identity) {
  if (sha(raw) !== hashes.upg) throw Error("Expected exact archived original UPG");
  const header = inspectDecodedHeader(decodeIapBlock(raw.subarray(0, 128)), identity);
  const app = new Uint8Array(raw.length - 128);
  for (let i = 128; i < raw.length; i += 64) app.set(decodeIapBlock(raw.subarray(i, i + 64)), i - 128);
  return { header, payloadBytes: app.length, payloadSha256: sha(app), payloadSum: sum(app),
    payloadLengthMatches: header.payloadLength === app.length,
    payloadSumMatches: header.payloadSum === sum(app), matchesExternalApplication: sha(app) === hashes.application,
    applicationLimitBytes: 0x0801f800 - 0x08002800,
    alignment4: (app.length & 3) === 0, deploymentApproved: false };
}

export function inspectBackup(raw, loader, app, full) {
  for (const [name, bytes, size] of [["loader", loader, 10240], ["application", app, 21788], ["full", full, 131072]]) {
    if (bytes.length !== size || sha(bytes) !== hashes[name]) throw Error("Unexpected pinned " + name);
  }
  const report = inspectOriginal(raw, loader.subarray(0x1020, 0x1060));
  return { ...report, loaderVersion: Buffer.from(loader.subarray(0x1001, 0x1001 + loader[0x1000])).toString("latin1").replace(/\0+$/, ""),
    loaderSp: le32(loader, 0), loaderReset: le32(loader, 4),
    popcountTableMatches: loader.subarray(0x2314, 0x2414).every((b, i) => b === pop(i)),
    loaderMatchesFull: equal(loader, full.subarray(0, loader.length)),
    applicationMatchesFull: equal(app, full.subarray(loader.length, loader.length + app.length)),
    remainderAllFF: full.subarray(loader.length + app.length).every(b => b === 255),
    bootMarker: le32(full, 0x1f800) };
}

if (process.argv[1] && import.meta.url === pathToFileURL(process.argv[1]).href) {
  try {
    if (process.argv.length !== 5) throw Error("Usage: node inspect_stock_iap.mjs loader.bin application.bin full.bin");
    const raw = Uint8Array.from(fromLog(readFileSync(new URL("./evidence/n12-original-dump.txt", import.meta.url), "utf8")));
    const report = inspectBackup(raw, ...process.argv.slice(2).map(p => readFileSync(p)));
    console.log(JSON.stringify(report, null, 2));
    if (!report.header.checksumMatches || !report.header.identityMatches || !report.payloadLengthMatches ||
        !report.payloadSumMatches || !report.matchesExternalApplication || !report.popcountTableMatches ||
        !report.loaderMatchesFull || !report.applicationMatchesFull || !report.remainderAllFF || !report.alignment4) process.exitCode = 1;
  } catch (err) { console.error(err.message); process.exitCode = 1; }
}
