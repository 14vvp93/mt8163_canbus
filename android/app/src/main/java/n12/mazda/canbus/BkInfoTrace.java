package n12.mazda.canbus;

/** Bounded host-side trace. A successful write is not a CAN or LCD acknowledgment. */
public final class BkInfoTrace {
 private static final int LIMIT=64;
 private final long start;
 private final StringBuilder log=new StringBuilder();
 private int count,dropped,tail=-1,tailCmd=-1;
 public BkInfoTrace(long start){this.start=start;}
 private static String hex(int b){return String.format(java.util.Locale.ROOT,"%02X",b&255);}
 public void note(long now,String message){
  if(count++>=LIMIT){dropped++;return;}
  log.append('+').append(now-start).append("ms ").append(message).append('\n');
 }
 public void record(long begin,long end,byte[] body,int len,boolean ok,boolean test){
  if(body==null||len<2||len>body.length||(body[0]&255)!=len+1)return;
  int cmd=body[1]&255;
  if(cmd==6||cmd==0x26||cmd==7||cmd==0x85){
   String details="";
   if(cmd==6||cmd==0x26){
    if(len>=3)details+=" P0="+hex(body[2]);
    if(len>=4)details+=" P1="+hex(body[3]);
    else details+=" P1=absent priorTail="+(tail<0?"unknown":hex(tail)+" from "+hex(tailCmd));
   }
   note(begin,(test? "TEST ":"OTHER ")+"CMD="+hex(cmd)+" LEN="+len+details+
    " write="+(ok?"OK":"FAIL")+" elapsed="+(end-begin)+"ms");
  }
  // A host write is only a candidate for the persistent UART receive tail.
  if(!ok){tail=tailCmd=-1;}
  else if(len>=4){tail=body[3]&255;tailCmd=cmd;}
 }
 public String result(){return "INFO UART TRACE (host only; CAN/LCD unverified)\n"+log+"dropped="+dropped;}
}
