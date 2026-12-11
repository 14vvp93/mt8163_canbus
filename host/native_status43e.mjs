import assert from "node:assert/strict";
// RAISE_CAN_433_43E_445.md, file offsets 2860..28E8.
// Raw status only: physical door identities are not established.
export function status43e(data,previous=0){
 if(data.length<6||data.length>8)throw new RangeError("CAN payload");
 const b=data[4],c=data[5];
 return (previous&3)|((b&16)<<3)|((b&32)<<1)|((b&4)<<3)|((b&8)<<1)|(((b&1)||(c&128))?8:0)|((b&2)<<1);
}
for(let b=0;b<256;b++)for(let c=0;c<256;c++)for(let low=0;low<4;low++){
 const d=[0,0,0,0,b,c,0,0];
 let expected=low;
 for(const [src,dst] of [[4,7],[5,6],[2,5],[3,4],[1,2]])if(b&(1<<src))expected|=1<<dst;
 if((b&1)||(c&128))expected|=8;
 assert.equal(status43e(d,252|low),expected);
}
assert.throws(()=>status43e([0,0,0,0,0]),RangeError);
console.log("43E: 262144 mapping cases passed");
