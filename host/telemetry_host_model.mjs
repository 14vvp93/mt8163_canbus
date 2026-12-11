// Host-only model; synthetic CAN IDs, no device interfaces or wire command.
export function model() {
  const cache = Array(3).fill(null);
  let last = null, seq = 0;
  const age = (now, then) => (now - then) >>> 0;
  return {
    observe(record, now) {
      if (record.length !== 20 || record[8] || record[9] ||
          record[10] < 2 || record[10] > 8) return false;
      const id = (record[0] | record[1]<<8 | record[2]<<16 | record[3]<<24) >>> 0;
      const i = id - 0x700; // synthetic fixture IDs only
      if (i < 0 || i >= cache.length) return false;
      cache[i] = {value: record[11]*256 + record[12], time: now>>>0};
      return true;
    },
    offer(now, queueUsed, stockPending, accept) {
      now >>>= 0;
      // Expire even when congested, so old samples cannot revive after wrap.
      for (let i=0;i<cache.length;i++) {
        if (cache[i] && age(now,cache[i].time)>=1000) cache[i]=null;
      }
      if (last !== null && age(now,last) < 200) return null;
      last = now;
      // Optional packet never waits, and never queues ahead of stock traffic.
      if (queueUsed !== 0 || stockPending) return null;
      const data = [0, seq, 0, 0, 0, 0, 0, 0];
      cache.forEach((s,i) => {
        if (s && age(now,s.time) < 1000) {
          data[0] |= 1<<i;
          data[2+2*i] = s.value>>8;
          data[3+2*i] = s.value&255;
        }
      });
      if (!accept(data.slice(),13)) return null;
      seq = (seq+1)&255;
      return data;
    }
  };
}
export function runTests() {
  let count=0;
  function check(ok,label) { if (!ok) throw Error(label); count++; }
  function frame(id,value=0x1234,dlc=2,ide=0,rtr=0) {
    const r=new Uint8Array(20);
    r[0]=id&255;r[1]=id>>>8&255;r[2]=id>>>16&255;r[3]=id>>>24;
    r[8]=ide;r[9]=rtr;r[10]=dlc;r[11]=value>>>8;r[12]=value&255;
    return r;
  }
  const yes=()=>true;
  let m=model();
  check(m.offer(0,0,false,yes)[0]===0,"initial invalid");
  check(m.observe(frame(0x700,0),1),"valid zero");
  check(m.observe(frame(0x701,65535),2),"valid max");
  check(m.observe(frame(0x702,0x1234),3),"third slot");
  check(!m.observe(frame(0x703),4),"unknown ID");
  check(!m.observe(frame(0x700,1,1),4),"short DLC");
  check(!m.observe(frame(0x700,1,9),4),"oversized DLC");
  check(!m.observe(frame(0x700,1,2,4),4),"extended");
  check(!m.observe(frame(0x700,1,2,0,2),4),"remote");
  check(!m.observe(new Uint8Array(19),4),"bad record");
  check(m.offer(199,0,false,yes)===null,"rate limit");
  check(m.offer(200,0,false,yes).join(",")==="7,1,0,0,255,255,18,52","aggregate");
  check(m.offer(400,1,false,yes)===null,"busy");
  check(m.offer(600,0,true,yes)===null,"stock pending");
  check(m.offer(800,0,false,()=>false)===null,"enqueue reject");
  check(m.offer(999,0,false,yes)===null,"no retry burst");
  check(m.offer(1000,0,false,yes)[1]===2,"sequence only on success");
  check(m.offer(1200,0,false,yes)[0]===0,"stale");
  m=model();
  m.observe(frame(0x700,10),0xffffff80);
  check(m.offer(0xffffff80,0,false,yes)[0]===1,"wrap initial");
  check(m.offer(71,0,false,yes)===null,"wrap rate");
  check(m.offer(72,0,false,yes)[0]===1,"wrap fresh");
  check(m.offer(872,0,false,yes)[0]===0,"wrap stale");
  m=model();
  m.observe(frame(0x700,99),0);
  check(m.offer(0,0,false,yes)[0]===1,"long uptime initial");
  check(m.offer(1000,255,true,yes)===null,"expire during congestion");
  check(m.offer(0x80000000,0,false,yes)[0]===0,"long uptime stale");
  check(m.offer(0xffffff00,0,false,yes)[0]===0,"before full wrap stale");
  check(m.offer(10,0,false,yes)[0]===0,"no stale revival after full wrap");
  for(let used=1;used<=255;used++) {
    m=model();
    check(m.offer(0,used,false,()=>{throw Error("busy enqueue");})===null,"busy "+used);
  }
  m=model();
  for(let i=0;i<300;i++){
    let p=m.offer(i*200,0,false,(data,size)=>data.length===8&&size===13);
    check(p!==null&&p[1]===(i&255),"sequence "+i);
  }
  // Deterministic load model: one opportunity each 200 ms for one hour.
  m=model();let accepted=0,dropped=0;
  for(let i=0;i<18000;i++){
    let busy=i%3===0, stock=i%5===0;
    let p=m.offer(i*200,busy?64:0,stock,yes);
    if(p){accepted++;check(!busy&&!stock,"load priority");}else dropped++;
  }
  check(accepted===9600&&dropped===8400,"load totals");
  return {assertions:count,accepted,dropped,simulatedSeconds:3600,
    bytesOnWireAssumption:accepted*12,queueRecordBytes:13};
}

// Run with: node --input-type=module -e "import {runTests} from './telemetry_host_model.mjs'; console.log(runTests())"
