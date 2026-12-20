package n12.mazda.canbus;
/** Temporary source text. Stock writes always win; all calls have one serialized owner. */
public final class BkLcdPulse {
 public interface Writer { boolean write(byte[] body); }
 private final BkLcdOverlay overlay=new BkLcdOverlay();
 private long generation;
 public void stockWritten(byte[] body,int len,boolean success){
  if(body==null||body.length<2||len<2||body[1]!=7)return;
  reset();
  if(success)overlay.observe(body,len);
 }
 public long show(String text,Writer writer){
  byte[] body=overlay.prepare(text);
  if(body==null||!writer.write(body))return -1;
  overlay.applied(body);
  return ++generation;
 }
 public boolean restore(Writer writer){
  byte[] body=overlay.restore();
  if(body==null)return true;
  if(!writer.write(body))return false;
  overlay.restored();generation++;
  return true;
 }
 public boolean expire(long token,Writer writer){
  return token!=generation||restore(writer);
 }
 public void reset(){overlay.reset();generation++;}
}
