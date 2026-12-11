import {encodeFrame, parseFrame} from "./raise_uart.mjs";
import {RaiseEmulator} from "./raise_emulator.mjs";

function runTests(){
 let n=0;
 const eq=(a,b)=>{if(JSON.stringify(a)!==JSON.stringify(b))throw Error(JSON.stringify({actual:a,expected:b}));n++;};
 const fails=fn=>{let ok=false;try{fn()}catch{ok=true}eq(ok,true)};
 const cmd=(id,p)=>encodeFrame(253,id,p);
 for(const profile of ["old","mixed"]){
  const e=new RaiseEmulator(profile);
  eq(e.state.infoMode,0);
  for(let i=1;i<=10;i++){
   eq(e.receive(cmd(6,[0,128])).status,"ok");
   eq(e.state.infoMode,i%5);
   for(let j=0;j<4;j++){e.receive(cmd(6,[0,128]));eq(e.state.infoMode,i%5);}
   e.receive(cmd(6,[0,0]));eq(e.state.infoPressed,false);
  }
  for(let i=0;i<256;i++){e.state.doors=i;const frame=parseFrame(e.telemetry()[0],profile);eq(frame.id,0x40);eq(frame.payload[0],profile==="old"?i:i&240);}
  e.receive(cmd(0x85,[0x8A,17]));eq([e.state.hour,e.state.minute],[10,17]);
  e.receive(cmd(0x85,[24,60]));eq([e.state.hour,e.state.minute],[10,17]);
  e.receive(cmd(0x85,[23,59]));eq([e.state.hour,e.state.minute],[23,59]);
  e.receive(cmd(0xE2,[1]));eq(e.state.model,1);
  eq(e.receive(cmd(0x90,[0x16])).status,"unsupported");
  eq(e.receive(cmd(0x97,[0])).status,"unsupported");
  eq(e.receive(cmd(0xE0,[1,1])).status,"unsupported");
  eq(e.receive(cmd(6,[128])).status,"unsupported");
  const bad=cmd(6,[0,128]);bad[5]^=1;
  const before=JSON.stringify(e.state);fails(()=>e.receive(bad));eq(JSON.stringify(e.state),before);
  eq(parseFrame(e.key(17),profile).payload,[17]);
  eq(parseFrame(e.key(0),profile).payload,[0]);
  eq(e.modeBridge(0),[]);
  eq(e.modeBridge(17),[cmd(6,[0,128])]);
  eq(e.modeBridge(17),[]);
  eq(e.modeBridge(18),[]);
  eq(e.modeBridge(0),[cmd(6,[0,0])]);
  eq(e.modeBridge(0),[]);
  for(let i=0;i<8;i++){for(const k of [17,17,17,0,0])for(const f of e.modeBridge(k))e.receive(f);eq(e.state.infoMode,(i+1)%5);}
  if(profile==="old"){
   eq(parseFrame(e.receive(cmd(0x90,[0x31])).frames[0]).payload,e.state.eq);
   for(let i=0;i<256;i++){e.state.outdoorRaw=i;eq(parseFrame(e.telemetry()[1]).payload,[i]);}
   eq(parseFrame(e.telemetry()[2]).payload,e.state.climate);
  } else {
   e.state.trip=[1,50,0,75,0,65,1,244];e.state.doors=128;
   eq(parseFrame(e.telemetry()[0],profile).payload,[129,50,0,75,0,65,1,244]);
  }
 }
 fails(()=>new RaiseEmulator("unknown"));
 return n;
}
console.log(`${runTests()} assertions passed`);
