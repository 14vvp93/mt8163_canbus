import n12.mazda.canbus.BkInfoTrace;
public class BkInfoTraceTest {
 private static void check(boolean b){if(!b)throw new AssertionError();}
 public static void main(String[] args){
  BkInfoTrace t=new BkInfoTrace(100);
  t.record(110,115,new byte[]{5,6,0,(byte)128},4,true,true);
  t.record(120,121,new byte[]{4,6,4},3,true,false);
  t.record(130,132,new byte[]{5,7,0,65},4,true,false);
  t.record(140,140,new byte[]{4,6,0},3,true,false);
  t.record(315,318,new byte[]{5,6,0,0},4,true,true);
  t.record(320,321,new byte[]{5,0x26,0,0},4,false,false);
  t.record(322,323,new byte[]{4,6,0},3,true,false);
  String s=t.result();
  check(s.contains("+10ms TEST CMD=06 LEN=4 P0=00 P1=80 write=OK elapsed=5ms"));
  check(s.contains("P1=absent priorTail=80 from 06"));
  check(s.contains("P1=absent priorTail=41 from 07"));
  check(s.contains("+215ms TEST CMD=06 LEN=4 P0=00 P1=00"));
  check(s.contains("CMD=26 LEN=4 P0=00 P1=00 write=FAIL"));
  check(s.contains("priorTail=unknown"));
  check(s.contains("CAN/LCD unverified"));
  check(s.contains("dropped=0"));
  BkInfoTrace cap=new BkInfoTrace(0);
  cap.record(1,1,new byte[]{0,6},2,true,false);
  for(int i=0;i<70;i++)cap.note(i,"x");
  check(cap.result().contains("dropped=6"));
  check(cap.result().length()<16000);
  System.out.println("INFO trace regression OK");
 }
}
