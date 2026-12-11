// Platform-neutral reference for the Android receiver. No serial access.
export function crc16(bytes) {
  let crc = 0xffff;
  for (const b of bytes) {
    crc ^= b << 8;
    for (let i = 0; i < 8; i++) crc = ((crc << 1) ^ (crc & 0x8000 ? 0x1021 : 0)) & 0xffff;
  }
  return crc;
}
export function encode(type, seq, payload = []) {
  if (payload.length > 48) throw new RangeError("payload");
  const raw = Uint8Array.from([1, type, seq & 255, seq >>> 8, payload.length, ...payload]);
  const crc = crc16(raw);
  const out = [0];
  let code = 0;
  for (const b of [...raw, crc & 255, crc >>> 8]) {
    if (b) out.push(b);
    else { out[code] = out.length - code; code = out.length; out.push(0); }
  }
  out[code] = out.length - code;
  out.push(0);
  return Uint8Array.from(out);
}
export class NativeParser {
  constructor() { this.buf = new Uint8Array(56); this.len = 0; this.discard = false; this.rejected = 0; }
  push(b) {
    if (b) {
      if (!this.discard) {
        if (this.len === 56) this.discard = true;
        else this.buf[this.len++] = b;
      }
      return null;
    }
    const n = this.len;
    this.len = 0;
    if (this.discard) { this.discard = false; this.rejected++; return null; }
    if (!n) return null;
    const raw = [];
    for (let i = 0; i < n;) {
      const code = this.buf[i++];
      if (!code || code - 1 > n - i) { this.rejected++; return null; }
      for (let j = 1; j < code; j++) raw.push(this.buf[i++]);
      if (code !== 255 && i < n) raw.push(0);
    }
    if (raw.length < 7 || raw[0] !== 1 || raw[4] > 48 || raw.length !== raw[4] + 7 ||
        crc16(raw.slice(0, -2)) !== (raw.at(-2) | raw.at(-1) << 8)) {
      this.rejected++; return null;
    }
    return {type: raw[1], seq: raw[2] | raw[3] << 8, payload: Uint8Array.from(raw.slice(5, -2))};
  }
}
