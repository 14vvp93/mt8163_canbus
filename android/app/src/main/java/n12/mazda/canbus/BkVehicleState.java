package n12.mazda.canbus;
/** Single worker owner. Raw candidates only; no unverified physical units. */
public final class BkVehicleState {
 private static final int[] IDS={0x201,0x420,0x265,0x433,0x285,0x400,0x460,0x2a0,0x295};
 private final BkProtocol.Report[] data=new BkProtocol.Report[9];
 public static String id(int slot){return Integer.toHexString(IDS[slot]).toUpperCase(java.util.Locale.ROOT);}
 private final long[] times=new long[9];
 private final long[] limits={500,2500,2000,2000,2000,2000,2000,2000,2000};
 private int sequence=-1;
 private long valid,invalid,duplicates,gaps,stale;
 public boolean accept(byte[] frame,long now){
  BkProtocol.Report r;
  try{r=BkProtocol.decode(frame);}catch(IllegalArgumentException e){invalid++;return false;}
  return accept(r,now);
 }
 boolean accept(BkProtocol.Report r,long now){
  if(r.slot>=9)return false;
  valid++;
  if(sequence==r.sequence){duplicates++;return false;}
  if(sequence>=0)gaps+=(r.sequence-sequence-1)&255;
  sequence=r.sequence;
  times[r.slot]=now;
  data[r.slot]=r.fresh?new BkProtocol.Report(r.slot,r.sequence,true,r.data.clone()):null;
  if(!r.fresh)stale++;
  return true;
 }
 public BkProtocol.Report report(int slot,long now){
  if(slot<0||slot>=9||data[slot]==null||now<times[slot]||now-times[slot]>=limits[slot])return null;
  BkProtocol.Report r=data[slot];return new BkProtocol.Report(r.slot,r.sequence,true,r.data.clone());
 }
 public byte[] raw(int slot,long now){BkProtocol.Report r=report(slot,now);return r==null?null:r.data;
 }
 public Integer engineWord(long now){byte[] b=raw(0,now);return b==null?null:((b[2]&255)<<8)|(b[3]&255);}
 public Integer coolantRaw(long now){return unsigned(1,0,now);}
 public Integer distanceCandidate(long now){return unsigned(1,1,now);}
 public Integer fuelCounter(long now){return unsigned(1,2,now);}
 public Integer doorMask(long now){Integer b=unsigned(3,0,now);return b==null?null:b&240;}
 private Integer unsigned(int slot,int index,long now){byte[] b=raw(slot,now);return b==null?null:b[index]&255;}
 public String diagnostics(){return "valid="+valid+" invalid="+invalid+" duplicates="+duplicates+" sequenceGaps="+gaps+" stale="+stale;}
 public void disconnect(){java.util.Arrays.fill(data,null);sequence=-1;}
 public void reset(){disconnect();valid=invalid=duplicates=gaps=stale=0;}
}
