// Offline whole-image transform. Header/bootloader validation is NOT established.
import { LUT } from "./recover.mjs";
const pop = Array.from({length:256}, (_, n) => n.toString(2).replace(/0/g, "").length);
const inverse = LUT.map(table => {
  const a = Array(256);
  table.forEach((v,i) => { a[v] = i; });
  return a;
});
export function decodeImage(raw) {
  const out = [];
  for (let o = 0; o < raw.length; o += 64) {
    const b = Array.from(raw.slice(o,o+64), x => (23-x)&255);
    const mask = b.reduce((s,x) => s+pop[x],0)&127;
    out.push(...b.map(x => LUT[mask][x]));
  }
  return Uint8Array.from(out);
}
export function encodeImage(decoded) {
  const out = [];
  for (let o = 0; o < decoded.length; o += 64) {
    const b = Array.from(decoded.slice(o,o+64));
    const mask = b.reduce((s,x) => s+pop[x],0)&127;
    out.push(...b.map(x => (23-inverse[mask][x])&255));
  }
  return Uint8Array.from(out);
}
export function verifyImage(raw) {
  const decoded = decodeImage(raw);
  const encoded = encodeImage(decoded);
  if (encoded.length !== raw.length || encoded.some((x,i) => x !== raw[i]))
    throw Error("Roundtrip mismatch");
  return {bytes:raw.length, blocks:Math.ceil(raw.length/64)};
}
