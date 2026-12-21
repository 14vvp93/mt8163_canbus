package n12.mazda.canbus;
public final class BkDecodedTest {
 private static void check(boolean ok){if(!ok)throw new AssertionError();}
 public static void main(String[] args){
  check(BkDecoded.describe(1,null).equals("Unavailable"));
  check(BkDecoded.describe(1,new byte[7]).equals("Unavailable"));
  byte[] b=new byte[8];b[0]=(byte)130;check(BkDecoded.describe(1,b).contains("90 °C"));
  b[0]=(byte)255;check(BkDecoded.describe(1,b).contains("— °C"));
  b[0]=(byte)168;check(BkDecoded.describe(1,b).contains("— °C"));
  for(int x=0;x<256;x++){b[1]=(byte)x;String s=BkDecoded.describe(6,b);
   check(s.contains("Driver belt candidate* "+((x>>5)&1)));
   check(s.contains("Passenger belt candidate* "+((x>>6)&1)));
  }
  b[1]=1;b[2]=25;b[5]=0;b[6]=42;
  check(BkDecoded.describe(3,b).contains("25/1 and 42/0"));
  check(BkDecoded.describe(4,new byte[]{0,0,0}).contains("ACC candidate OFF"));
  check(BkDecoded.describe(4,new byte[]{1,0,0}).contains("ACC candidate ON"));
  System.out.println("BK PJCAN passive decoder tests PASS");
 }
}
