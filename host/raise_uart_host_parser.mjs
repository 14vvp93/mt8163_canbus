// Host-only Raise UART receive parser. No serial access or transmission.
// Profiles must be selected explicitly: mixed FC + fixed FD, or standard FD.
export function parser(profile) {
  if (profile !== "mixed" && profile !== "standard") throw Error("Unknown profile");
  const pending = [];
  const header = b => b === 0xfd || (profile === "mixed" && b === 0xfc);
  return {
    reset() { pending.length = 0; },
    get buffered() { return pending.length; },
    feed(bytes) {
      const frames = [];
      for (const b of bytes) {
        if (!Number.isInteger(b) || b < 0 || b > 255) throw Error("Invalid byte");
        pending.push(b);
        while (pending.length) {
          if (!header(pending[0])) { pending.shift(); continue; }
          if (pending.length < 2) break;
          const fixed = profile === "mixed" && pending[0] === 0xfd;
          const size = fixed ? 6 : pending[1] + 1;
          // Stock TX consumer has a 64-byte local frame buffer.
          if (size < 4 || size > 64) { pending.shift(); continue; }
          if (pending.length < size) break;
          const raw = pending.slice(0,size);
          const sum = raw.slice(1,-1).reduce((s,x)=>(s+x)&255,0);
          if (sum !== raw[size-1]) {
            // Reconsider the buffered suffix only after a failed candidate.
            pending.shift();
            continue;
          }
          pending.splice(0,size);
          frames.push({kind:fixed?"fixed":"standard",header:raw[0],
            command:fixed?null:raw[2],data:raw.slice(fixed?1:3,-1),raw});
        }
      }
      return frames;
    }
  };
}

// Synthetic fixtures only, not a device transmitter.
export function runTests() {
  let checks=0;
  const check=(ok,label)=>{if(!ok)throw Error(label);checks++;};
  const equal=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
  const fixture=(head,cmd,payload,fixed=false)=>{
    const body=fixed?payload:[payload.length+3,cmd,...payload];
    return [head,...body,body.reduce((s,b)=>(s+b)&255,0)];
  };
  for(const profile of ["mixed","standard"]) {
    const head=profile==="mixed"?0xfc:0xfd;
    for(let n=0;n<=60;n++){
      const data=Array.from({length:n},(_,i)=>(i*37+n)&255);
      const raw=fixture(head,0x40,data);
      for(let split=0;split<=raw.length;split++){
        const p=parser(profile);
        const frames=p.feed(raw.slice(0,split)).concat(p.feed(raw.slice(split)));
        check(frames.length===1&&equal(frames[0].raw,raw),"split "+profile+" "+n+" "+split);
        check(frames[0].command===0x40&&equal(frames[0].data,data)&&p.buffered===0,"payload");
      }
      const p=parser(profile);
      check(p.feed([0,1,2,...raw,...raw]).length===2,"noise + consecutive");
    }
    const good=fixture(head,0x12,[1,2,3]);
    const bad=good.slice();bad[bad.length-1]^=1;
    let p=parser(profile);
    check(p.feed([...bad,...good]).length===1,"bad checksum recovery");
    p=parser(profile);
    check(p.feed([head,255,0,head,0,0,...good]).length===1,"invalid lengths");
    p=parser(profile);
    check(p.feed(good.slice(0,3)).length===0,"incomplete");
    p.reset();
    check(p.buffered===0&&p.feed(good).length===1,"gap reset");
    const nested=fixture(head,0x40,[head,3,0x12,0x15,0xfd,0xfc]);
    check(equal(parser(profile).feed(nested)[0].raw,nested),"headers in valid payload");
    p=parser(profile);
    for(let i=0;i<10000;i++){
      p.feed([(i*73+19)&255]);
      check(p.buffered<=63,"bounded buffer");
    }
  }
  const fixed=fixture(0xfd,0,[0xfc,0xfd,0,0x80],true);
  for(let split=0;split<=fixed.length;split++){
    let p=parser("mixed");
    const f=p.feed(fixed.slice(0,split)).concat(p.feed(fixed.slice(split)));
    check(f.length===1&&f[0].command===null&&equal(f[0].data,fixed.slice(1,-1)),"fixed FD");
  }
  let p=parser("mixed"),a=fixture(0xfc,0x40,[1,2,3,4,5,6,7,8]);
  check(p.feed([...fixed,...a,...fixed]).length===3,"mixed concatenation");
  check(parser("standard").feed(a).length===0,"profile isolation");
  return {checks,failures:0,maxFrameBytes:64};
}

// Node: import {runTests} from './raise_uart_host_parser.mjs'; console.log(runTests());
