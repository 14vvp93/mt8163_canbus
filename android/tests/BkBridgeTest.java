import n12.mazda.canbus.*;
import java.util.Arrays;
public class BkBridgeTest {
 public static void main(String[] args){
  for(int op=1;op<=3;op++){
   byte[] b=BkProtocol.control(op);
   if(!Arrays.equals(BkBridge.controlBody(b),Arrays.copyOfRange(b,1,7)))throw new AssertionError();
   for(int i=0;i<8;i++){byte[] bad=b.clone();bad[i]^=0x40;if(BkBridge.controlBody(bad)!=null)throw new AssertionError();}
  }
  for(int slot=0;slot<9;slot++){
   byte[] b=BkProtocolTest.frame(slot,1,true);
   if(!Arrays.equals(b,BkBridge.report(b,17))||BkBridge.report(b,16)!=null)throw new AssertionError();
   b[16]^=1;if(BkBridge.report(b,17)!=null)throw new AssertionError();
  }
  System.out.println("BK bridge boundary PASS");
 }
}
