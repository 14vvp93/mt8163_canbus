// Read-only interpretation of a future full dump; no serial or flash access.
export function inspectIapVersion(flash){
 if(flash.length!==0x20000)throw Error("Expected exact 128 KiB dump");
 const declared=flash[0x1000],length=Math.min(declared,31);
 const bytes=Array.from(flash.subarray(0x1001,0x1001+length));
 return {declared,length,truncated:declared>31,bytes,text:String.fromCharCode(...bytes),blank:flash.subarray(0x1000,0x1020).every(x=>x===255)||flash.subarray(0x1000,0x1020).every(x=>x===0),compatibilityVerified:false};
}
