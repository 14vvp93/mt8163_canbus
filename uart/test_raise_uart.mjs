import {encodeFrame, parseFrame, decodeFrame} from "./raise_uart.mjs";

function runTests() {
  let count = 0;
  const eq = (a,b) => { if (JSON.stringify(a)!==JSON.stringify(b)) throw new Error(JSON.stringify({actual:a,expected:b})); count++; };
  const fails = fn => { let failed=false; try { fn(); } catch(e){failed=true;} eq(failed,true); };
  const decode=(h,id,p,profile="old")=>decodeFrame(parseFrame(encodeFrame(h,id,p),profile));
  eq(encodeFrame(0xFD,6,[0,128]),[253,5,6,0,128,139]);
  eq(encodeFrame(0xFD,6,[0,0]),[253,5,6,0,0,11]);
  eq(encodeFrame(0xFD,0x85,[10,17]),[253,5,133,10,17,165]);
  eq(encodeFrame(0xFD,0x90,[0x31]),[253,4,144,49,197]);
  eq(decode(253,0x12,[17]),{keyCode:17,released:false,mode:true});
  eq(decode(253,0x12,[0]),{keyCode:0,released:true,mode:false});
  for (let n=0;n<256;n++) {
    const d=decode(253,0x40,[n]).doors;
    eq(Object.values(d),[7,6,5,4,3,2].map(b=>Boolean(n&(1<<b))));
    eq(decode(253,0x27,[n]).outdoorC,n/2-40);
  }
  const trip = decode(252,0x40,[0x81,50,0,75,0,65,1,244],"mixed");
  eq(trip,{doors:{frontLeft:true,frontRight:false,rearLeft:false,rearRight:false},averageSpeed:50,speedUnit:"mph",currentConsumption:7.5,averageConsumption:6.5,rangeKm:500});
  eq(decode(252,0x40,[0,30,0,12,0,34,0,56],"mixed").speedUnit,"km/h");
  const climate=decode(253,0x21,[0xCB,1,4,14,255,0,0,0,20]);
  eq([climate.power,climate.ac,climate.auto,climate.rearDefog,climate.frontDefog,climate.leftSetpoint,climate.rightSetpoint,climate.rearSetpoint],[true,true,true,true,true,22,null,25]);
  eq(decode(253,0x21,[0,0,0,12,13,0,128,0,14]).leftSetpoint,72);
  eq(parseFrame([253,0xFE,1,2,3,4],"mixed"),{header:253,id:null,payload:[254,1,2,3],profile:"mixed"});
  eq(decode(253,0x77,[0xAA]),{raw:[170]});
  fails(()=>parseFrame([253,5,6,0,128,138]));
  fails(()=>parseFrame([253,5,6,0,128]));
  fails(()=>parseFrame([252,4,0x12,17,39],"old"));
  fails(()=>parseFrame([253,3,6,9]));
  fails(()=>parseFrame([253,4,6,0,10],"mixed"));
  fails(()=>parseFrame([253,4,6,-1,9]));
  fails(()=>decode(252,0x40,[0],"mixed"));
  fails(()=>decode(253,0x21,[0]));
  fails(()=>encodeFrame(253,6,[]));
  fails(()=>encodeFrame(253,256,[0]));
  fails(()=>parseFrame([253,4,6,0,10],"unknown"));
  consoleLog(count);
  return count;
}
function consoleLog(n) { console.log(`${n} assertions passed`); }
runTests();
