import assert from "node:assert/strict";
import {auditBench,required} from "./audit_bench.mjs";
import {readFileSync} from "node:fs";
const blank=JSON.parse(readFileSync(new URL("./bench_record.blank.json",import.meta.url),"utf8"));
assert.deepEqual(auditBench(blank).missing,required);
const entry=id=>({id,verdict:"PASS",utc:"2026-01-01T00:00:00Z",operator:"synthetic",board:"mock",instrument:"mock",observation:"synthetic",criterion:"synthetic",source:"synthetic",sha256:"a".repeat(64)});
const full={schema:1,entries:required.map(entry)};
assert.equal(auditBench(full).allReportedPass,true);
assert.deepEqual(auditBench(full).boardLabels,["mock"]);
assert.equal(auditBench(full).boardConflict,false);
assert.deepEqual(auditBench(blank).boardLabels,[]);
assert.equal(auditBench(full).physicalEvidenceVerified,false);
assert.equal(auditBench(full).writeAuthorized,false);
for(const id of required){
 const entries=full.entries.filter(e=>e.id!==id);
 assert.deepEqual(auditBench({schema:1,entries}).missing,[id]);
 assert.deepEqual(auditBench({schema:1,entries:full.entries.map(e=>e.id===id?{...e,verdict:"FAIL"}:e)}).failed,[id]);
}
// A report may not pool successful evidence from different physical units.
for(const id of required){
 const mixed={schema:1,entries:full.entries.map(e=>e.id===id?{...e,board:"other-unit"}:e)};
 const result=auditBench(mixed);
 assert.deepEqual(result.boardLabels,["mock","other-unit"]);
 assert.equal(result.boardConflict,true);
 assert.equal(result.allReportedPass,false);
 assert.equal(result.writeAuthorized,false);
}
const padded={schema:1,entries:full.entries.map(e=>({...e,board:" mock "}))};
assert.equal(auditBench(padded).allReportedPass,true);
for(const k of ["utc","operator","board","instrument","observation","criterion","source","sha256"]){
 const e=entry(required[0]);delete e[k];
 assert.throws(()=>auditBench({schema:1,entries:[e]}));
}
assert.throws(()=>auditBench({schema:1,entries:[entry(required[0]),entry(required[0])]}));
assert.throws(()=>auditBench({schema:1,entries:[entry("unknown")]}));
console.log("Bench record: blank, reported pass, missing/failed evidence, mixed-board and schema checks passed");
