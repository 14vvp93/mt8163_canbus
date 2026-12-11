// Read-only verification of existing Raise headers; no modified image output.
import { LUT } from "./recover.mjs";
import { decodeImage } from "./whole_image_codec.mjs";
const pop = Array.from({length:256}, (_, n) => n.toString(2).replace(/0/g,"").length);
export function verifyHeader(raw) {
  if (raw.length < 128) throw Error("Truncated header");
  const norm = Array.from(raw.slice(0,128), b => (23-b)&255);
  const mask = norm.reduce((s,b) => s+pop[b],0)&127;
  const table = LUT[mask];
  // Known NUL in the 64-byte identity field.
  const key = table[norm[0x77]];
  const decode = b => (table[(23-b)&255]-key)&255;
  const fields = Array.from(raw.slice(32,42),decode);
  const identity = Array.from(raw.slice(64,128),decode);
  const be = a => a.reduce((s,b) => s*256+b,0);
  const length = be(fields.slice(0,4));
  const checksum = be(fields.slice(4,8));
  const tag = be(fields.slice(8));
  const actualLength = raw.length-128;
  const actualChecksum = decodeImage(raw).slice(128).reduce((s,b)=>(s+b)>>>0,0);
  const inv = Array(256);
  table.forEach((b,i)=>{inv[b]=i;});
  const encode = b => (23-inv[(b+key)&255])&255;
  const rebuilt = Array(128).fill(23);
  fields.forEach((b,i)=>{rebuilt[32+i]=encode(b);});
  identity.forEach((b,i)=>{rebuilt[64+i]=encode(b);});
  return {mask,key,length,checksum,tag,actualLength,actualChecksum,
    validLength:length===actualLength,
    validChecksum:checksum===actualChecksum,
    exactHeader:rebuilt.every((b,i)=>b===raw[i])};
}
