import n12.mazda.canbus.*;
import java.util.Arrays;
public class BkLcdOverlayTest {
 public static void main(String[] args){
  BkLcdOverlay o=new BkLcdOverlay();
  if(o.prepare("Custom")!=null)throw new AssertionError();
  byte[] radio=BkLcd.body("Radio"),music=BkLcd.body("Music");
  if(o.replacement(radio,14)!=null)throw new AssertionError();
  byte[] custom=o.prepare("Custom");o.applied(custom);
  if(!Arrays.equals(o.replacement(music,14),custom))throw new AssertionError();
  if(!Arrays.equals(o.restore(),music))throw new AssertionError();
  o.restored();if(o.restore()!=null||o.replacement(radio,14)!=null)throw new AssertionError();
  o.reset();if(o.prepare("Custom")!=null)throw new AssertionError();
  System.out.println("LCD overlay PASS");
 }
}
