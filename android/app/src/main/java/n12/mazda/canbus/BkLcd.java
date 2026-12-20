package n12.mazda.canbus;
import java.util.Arrays;
/** Stock Raise source text command body, without FD header or checksum. */
public final class BkLcd {
 public static final String SET="BK_LCD_SET:", RESTORE="BK_LCD_RESTORE";
 private BkLcd(){}
 public static byte[] body(String text){
  if(text==null||text.length()>12)throw new IllegalArgumentException("LCD length");
  byte[] b=new byte[14];b[0]=15;b[1]=7;Arrays.fill(b,2,14,(byte)32);
  for(int i=0;i<text.length();i++){
   char c=text.charAt(i);
   if(c<32||c>126)throw new IllegalArgumentException("LCD ASCII");
   b[i+2]=(byte)c;
  }
  return b;
 }
 public static boolean valid(byte[] b,int len){
  if(b==null||len!=14||b.length<14||b[0]!=15||b[1]!=7)return false;
  for(int i=2;i<14;i++)if(b[i]<32||b[i]>126)return false;
  return true;
 }
}
