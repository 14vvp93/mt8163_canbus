// Offline model only. No CAN or UART device access.
// Stock 0x290/291 data[0] is control; SPI text is limited to 12 bytes.
export function displayText(text,first,second,spi){
 if(first.length!==8||second.length!==8||spi.length!==14)throw new RangeError("template");
 if(typeof text!=="string"||text.length>12||/[^\x20-\x7e]/.test(text))throw new RangeError("ASCII text");
 const bytes=Array.from(text.padEnd(14," "),c=>c.charCodeAt(0));
 const a=Uint8Array.from(first),b=Uint8Array.from(second),s=Uint8Array.from(spi);
 a.set(bytes.slice(0,7),1);b.set(bytes.slice(7),1);s.set(bytes.slice(0,12));
 return {first:a,second:b,spi:s};
}
// Gate semantics from 2F24..2F66. No timing or physical transmission.
export function infoState(frame,pressed,gate){
 if(frame.length!==8)throw new RangeError("frame");
 const out=Uint8Array.from(frame);
 if(gate)out[4]=pressed?out[4]|8:out[4]&~8;
 return out;
}
