import {readFileSync} from "node:fs";
import {pathToFileURL} from "node:url";
// Evidence bookkeeping only. No hardware access or authorization decision.
export const required=Object.freeze(["identity","electrical","isolation","backup","restoration","clock","can","uart","timer","irq","adc_spi","stack_latency"]);
export function auditBench(record){
 if(!record||record.schema!==1||!Array.isArray(record.entries))throw Error("Invalid bench record");
 const seen=new Map(),boards=new Set();
 for(const e of record.entries){
  if(!e||!required.includes(e.id)||seen.has(e.id))throw Error("Unknown or duplicate entry");
  if(!["PASS","FAIL","NOT_TESTED"].includes(e.verdict))throw Error("Invalid verdict");
  if(e.verdict!=="NOT_TESTED"){
   for(const k of ["utc","operator","board","instrument","observation","criterion","source"])
    if(typeof e[k]!=="string"||!e[k].trim())throw Error("Missing evidence field: "+k);
   if(!/^\d{4}-\d{2}-\d{2}T\d{2}:\d{2}:\d{2}(?:\.\d+)?Z$/.test(e.utc)||!Number.isFinite(Date.parse(e.utc)))throw Error("Invalid UTC");
   if(!/^[0-9a-f]{64}$/.test(e.sha256??""))throw Error("Missing capture digest");
   boards.add(e.board.trim());
  }
  seen.set(e.id,e.verdict);
 }
 const missing=required.filter(id=>!seen.has(id)||seen.get(id)==="NOT_TESTED");
 const failed=required.filter(id=>seen.get(id)==="FAIL");
 const boardLabels=[...boards].sort();
 const boardConflict=boardLabels.length>1;
 return {missing,failed,boardLabels,boardConflict,allReportedPass:!missing.length&&!failed.length&&!boardConflict,physicalEvidenceVerified:false,writeAuthorized:false};
}
if(process.argv[1]&&import.meta.url===pathToFileURL(process.argv[1]).href){
 if(process.argv.length!==3)throw Error("Usage: node audit_bench.mjs record.json");
 const result=auditBench(JSON.parse(readFileSync(process.argv[2],"utf8")));
 console.log(JSON.stringify(result,null,2));
 if(!result.allReportedPass)process.exitCode=1;
}
