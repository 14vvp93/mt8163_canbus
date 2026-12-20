package n12.mazda.canbus;
import java.util.Arrays;
/** Strict boundary between full BK wire frames and AutoCan's stock packer. */
public final class BkBridge {
 private BkBridge(){}
 public static byte[] controlBody(byte[] frame){
  if(frame==null||frame.length!=8)return null;
  int op=frame[6]&255;
  if(op<1||op>3||!Arrays.equals(frame,BkProtocol.control(op)))return null;
  return Arrays.copyOfRange(frame,1,7);
 }
 public static byte[] report(byte[] frame,int length){
  if(frame==null||length!=17||frame.length<length)return null;
  byte[] copy=Arrays.copyOf(frame,length);
  try{BkProtocol.decode(copy);return copy;}catch(IllegalArgumentException e){return null;}
 }
}
