import n12.mazda.canbus.*;
public class BkVehicleStateTest {
 static byte[] frame(int slot,int seq,boolean fresh,int... values){
  byte[] b=new byte[17];b[0]=(byte)252;b[1]=16;b[2]=(byte)177;b[3]=66;b[4]=75;b[5]=1;b[6]=(byte)(slot|(fresh?128:0));b[7]=(byte)seq;
  for(int i=0;i<values.length;i++)b[8+i]=(byte)values[i];
  for(int i=1;i<16;i++)b[16]+=b[i];return b;
 }
 static void check(boolean ok){if(!ok)throw new AssertionError();}
 public static void main(String[] args){
  BkVehicleState s=new BkVehicleState();
  check(s.accept(frame(0,255,true,0,0,18,52),100));
  check(s.engineWord(100)==4660);check(s.engineWord(600)==null);
  check(s.accept(frame(1,0,true,80,2,255),200));
  check(s.coolantRaw(200)==80&&s.distanceCandidate(200)==2&&s.fuelCounter(200)==255);
  check(s.coolantRaw(2699)==80&&s.coolantRaw(2700)==null);
  check(!s.accept(frame(1,0,true,99),201));check(s.coolantRaw(201)==80);
  check(s.accept(frame(3,2,true,0xab),300));check(s.doorMask(300)==160);
  byte[] copy=s.raw(3,300);copy[0]=0;check(s.doorMask(300)==160);
  check(s.accept(frame(3,3,false),301));check(s.doorMask(301)==null);
  check(!s.accept(new byte[17],302));check(s.diagnostics().equals("valid=5 invalid=1 duplicates=1 sequenceGaps=1 stale=1"));
  s.disconnect();check(s.coolantRaw(302)==null);s.reset();check(s.diagnostics().contains("valid=0"));
  System.out.println("Vehicle state PASS");
 }
}
