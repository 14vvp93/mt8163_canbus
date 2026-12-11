// Read-only UPG metadata inspection using the known identification template.
import { LUT } from "./recover.mjs";
import { decodeImage } from "./whole_image_codec.mjs";

export function inspectHeader(raw) {
  if (raw.length < 128) throw Error("Truncated header");
  const decoded = decodeImage(raw);
  const template = Uint8Array.from([
    ...Array.from("VWNZ000-XP38400-VW00001-Cust000-Prt0000-171111a-V001111", c => c.charCodeAt(0)),
    0, 255, 255, 255, 255, 255, 255, 255, 0
  ]);
  if (template.length !== 64) throw Error("Bad template");
  const matches = [];
  for (let mask = 0; mask < 128; mask++) {
    const key = LUT[mask][(23 - raw[0x77]) & 255];
    const f = b => (LUT[mask][(23-b)&255] - key)&255;
    if (!template.every((b,i) => f(raw[64+i]) === b)) continue;
    const fields = Array.from(raw.slice(32,42), f);
    const be = a => a.reduce((s,b) => s*256+b, 0);
    const length = be(fields.slice(0,4));
    const checksum = be(fields.slice(4,8));
    const tag = be(fields.slice(8));
    const actualLength = raw.length - 128;
    const actualChecksum = decoded.slice(128).reduce((s,b) => (s+b)>>>0, 0);
    matches.push({ mask, key, length, checksum, tag, actualLength, actualChecksum,
      validLength: length === actualLength, validChecksum: checksum === actualChecksum });
  }
  return matches;
}
