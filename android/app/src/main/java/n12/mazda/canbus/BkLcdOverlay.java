package n12.mazda.canbus;
import java.util.Arrays;
/** Single-owner LCD state. Commit overlay only after successful stock UART write. */
public final class BkLcdOverlay {
 private byte[] original,overlay;
 public void observe(byte[] body,int len){
  if(BkLcd.valid(body,len))original=Arrays.copyOf(body,14);
 }
 public byte[] replacement(byte[] body,int len){
  observe(body,len);
  return overlay!=null&&BkLcd.valid(body,len)?overlay.clone():null;
 }
 public byte[] prepare(String text){return original==null?null:BkLcd.body(text);}
 public void applied(byte[] body){
  if(original==null||!BkLcd.valid(body,14))throw new IllegalArgumentException();
  overlay=body.clone();
 }
 public byte[] restore(){return overlay==null||original==null?null:original.clone();}
 public void restored(){overlay=null;}
 public void reset(){original=null;overlay=null;}
}
