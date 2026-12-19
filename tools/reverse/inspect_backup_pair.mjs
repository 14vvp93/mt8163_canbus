import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {pathToFileURL} from "node:url";
const SIZE=131072;
const hash=b=>createHash("sha256").update(b).digest("hex");
const uniform=b=>b.every(x=>x===b[0]);
export function inspectPair(a,b){
 a=Buffer.from(a); b=Buffer.from(b);
 if(a.length!==SIZE||b.length!==SIZE)throw Error("Expected two exact 128 KiB files");
 const identical=a.equals(b);
 const regions=[["pre_application",0,0x2800],["remaining_flash",0x2800,SIZE]].map(([name,start,end])=>{
  const x=a.subarray(start,end),y=b.subarray(start,end);
  return {name,start,endExclusive:end,sha256:[hash(x),hash(y)],identical:x.equals(y),uniform:[uniform(x),uniform(y)]};
 });
 return {bytes:SIZE,identical,sha256:[hash(a),hash(b)],regions,
  consistentNonuniformPair:identical&&!uniform(a)&&!regions[0].uniform[0],
  referenceMatch:null,provenanceVerified:false,restorationVerified:false,
  limitations:["Region boundary is the N12 reference layout, not verified target geometry","Matching files do not prove independent acquisition or correct address mapping","No revision or bootloader authenticity established"]};
}
if(process.argv[1]&&import.meta.url===pathToFileURL(process.argv[1]).href){
 if(process.argv.length!==4)throw Error("Usage: node inspect_backup_pair.mjs read1.bin read2.bin");
 const result=inspectPair(...process.argv.slice(2).map(p=>readFileSync(p)));
 console.log(JSON.stringify(result,null,2));
 if(!result.consistentNonuniformPair)process.exitCode=1;
}
