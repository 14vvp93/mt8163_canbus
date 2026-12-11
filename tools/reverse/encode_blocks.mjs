// Offline reversible block codec. No flash/update operations.
// A roundtrip cannot establish the original mask or bootloader acceptance.
import { LUT, block, fromLog } from "./recover.mjs";

const inverse = LUT.map(t => {
  const a = Array(256);
  t.forEach((v, i) => { a[v] = i; });
  return a;
});

export function encode(bytes, mask) {
  if (!inverse[mask] || !Number.isInteger(mask) || bytes.length > 64 ||
      Array.from(bytes).some(v => !Number.isInteger(v) || v < 0 || v > 255))
    throw Error("Invalid block");
  return Array.from(bytes, v => (23 - inverse[mask][v]) & 255);
}

// Tests are in-memory only. The input is never modified.
export function verify(log) {
  const raw = fromLog(log);
  let bytePairs = 0, blockPairs = 0, isolatedEdits = 0;
  for (let m = 0; m < 128; m++) {
    for (let x = 0; x < 256; x++) {
      if (encode([LUT[m][(23-x)&255]], m)[0] !== x)
        throw Error("Byte roundtrip");
      bytePairs++;
    }
    for (let o = 0; o < raw.length; o += 64) {
      const decoded = block(raw, o, m);
      const encoded = encode(decoded, m);
      if (encoded.some((v,i) => v !== raw[o+i]))
        throw Error("Block roundtrip");
      blockPairs++;
      // Synthetic single-byte edit on a temporary array, never an update image.
      const i = decoded.length - 1;
      decoded[i] ^= 1;
      const edited = encode(decoded,m);
      if (edited.filter((v,j) => v !== encoded[j]).length !== 1 ||
          LUT[m][(23-edited[i])&255] !== decoded[i])
        throw Error("Edit isolation");
      isolatedEdits++;
    }
  }
  return { bytePairs, blockPairs, isolatedEdits, bytes: raw.length };
}
