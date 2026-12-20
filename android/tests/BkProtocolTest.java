import n12.mazda.canbus.*;
import java.util.*;
public class BkProtocolTest {
 static void check(boolean v){if(!v)throw new AssertionError();}
 static byte[] frame(int slot,int seq,boolean fresh){
  byte[] b={(byte)252,16,(byte)177,66,75,1,(byte)(slot|(fresh?128:0)),(byte)seq,0,0,0,0,0,0,0,0,0};
  int sum=0;for(int i=1;i<16;i++)sum+=b[i]&255;b[16]=(byte)sum;return b;
 }
 public static void main(String[] args){
  for(int op=1;op<=3;op++){byte[] b=BkProtocol.control(op);check(b.length==8&&(b[7]&255)==((7+176+66+75+1+op)&255));}
  for(int slot=0;slot<9;slot++)for(int split=0;split<=17;split++){
   BkStream s=new BkStream();List<BkProtocol.Report> out=new ArrayList<>();
   byte[] b=frame(slot,255,true);
   s.accept(new byte[]{1,2,(byte)252,3},out::add);
   s.accept(Arrays.copyOfRange(b,0,split),out::add);
   s.accept(Arrays.copyOfRange(b,split,17),out::add);
   check(out.size()==1&&out.get(0).slot==slot&&out.get(0).sequence==255&&out.get(0).fresh);
   b[16]^=1;s.accept(b,out::add);check(out.size()==1);
   s.accept(frame(slot,0,false),out::add);check(out.size()==2&&!out.get(1).fresh);
  }
  System.out.println("BK protocol and stream tests PASS");
 }
}
