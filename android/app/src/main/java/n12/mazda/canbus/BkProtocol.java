package n12.mazda.canbus;
import java.util.Arrays;
public final class BkProtocol {
 private static final int[] LENGTHS={8,8,2,8,3,8,8,4,7};
 public static byte[] control(int op) {
  if(op<1||op>3) throw new IllegalArgumentException();
  byte[] b={(byte)0xfd,7,(byte)0xb0,0x42,0x4b,1,(byte)op,0};
  b[7]=(byte)sum(b,7); return b;
 }
 private static int sum(byte[] b,int end){int s=0;for(int i=1;i<end;i++)s+=b[i]&255;return s&255;}
 public static Report decode(byte[] b){
  if(b==null||b.length!=17||(b[0]&255)!=252||b[1]!=16||(b[2]&255)!=177||b[3]!=66||b[4]!=75||b[5]!=1||sum(b,16)!=(b[16]&255))throw new IllegalArgumentException();
  int slot=b[6]&127; boolean fresh=(b[6]&128)!=0;
  if(slot>=9){if(slot>=13||!fresh)throw new IllegalArgumentException();return new Report(slot,b[7]&255,true,Arrays.copyOfRange(b,8,16));}
  for(int i=8;i<16;i++)if((!fresh||i>=8+LENGTHS[slot])&&b[i]!=0)throw new IllegalArgumentException();
  return new Report(slot,b[7]&255,fresh,Arrays.copyOfRange(b,8,8+LENGTHS[slot]));
 }
 public static final class Report {
  public final int slot,sequence; public final boolean fresh; public final byte[] data;
  Report(int slot,int sequence,boolean fresh,byte[] data){this.slot=slot;this.sequence=sequence;this.fresh=fresh;this.data=data;}
 }
}
