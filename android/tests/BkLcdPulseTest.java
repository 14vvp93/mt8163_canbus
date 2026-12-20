import n12.mazda.canbus.*;
import java.util.Arrays;
public class BkLcdPulseTest {
 public static void main(String[] args){
  BkLcdPulse p=new BkLcdPulse();
  byte[] radio=BkLcd.body("RADIO"),music=BkLcd.body("MUSIC");
  final byte[][] sent={null};
  BkLcdPulse.Writer w=b->{sent[0]=b.clone();return true;};
  if(p.show("TEST",w)!=-1||sent[0]!=null)throw new AssertionError("no original");
  p.stockWritten(radio,14,false);
  if(p.show("TEST",w)!=-1)throw new AssertionError("failed stock write captured");
  p.stockWritten(radio,14,true);
  if(p.show("TEST",b->false)!=-1)throw new AssertionError("failed custom write");
  long a=p.show("FIRST",w),b=p.show("SECOND",w);
  if(a<0||b<=a||!Arrays.equals(sent[0],BkLcd.body("SECOND")))throw new AssertionError();
  p.expire(a,w);if(!Arrays.equals(sent[0],BkLcd.body("SECOND")))throw new AssertionError("stale timer");
  if(p.expire(b,x->false))throw new AssertionError("restore failure");
  if(!p.restore(w)||!Arrays.equals(sent[0],radio))throw new AssertionError("restore");
  a=p.show("TEST",w);p.stockWritten(music,14,true);sent[0]=null;p.expire(a,w);
  if(sent[0]!=null)throw new AssertionError("stock update must win");
  a=p.show("TEST",w);p.stockWritten(new byte[]{1,7},2,true);sent[0]=null;p.expire(a,w);
  if(sent[0]!=null||p.show("TEST",w)!=-1)throw new AssertionError("unknown source write");
  p.stockWritten(radio,14,true);a=p.show("TEST",w);p.reset();sent[0]=null;p.expire(a,w);
  if(sent[0]!=null)throw new AssertionError("reset");
  System.out.println("LCD pulse PASS");
 }
}
