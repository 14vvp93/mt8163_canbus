import n12.mazda.canbus.*;
import java.util.*;
public class BkSessionTest {
 static void check(boolean b){if(!b)throw new AssertionError();}
 public static void main(String[] args){
  List<Integer> ops=new ArrayList<>();
  BkSession s=new BkSession(b->{ops.add((int)b[6]);return true;});
  check(s.start(0));check(!s.hasContact(0));s.accept(BkProtocolTest.frame(0,1,true),10);
  check(s.get(0,10)!=null);check(s.hasContact(10));check(!s.hasContact(3010));s.tick(999);check(ops.size()==1);
  s.tick(1000);check(ops.equals(Arrays.asList(1,2)));
  s.accept(BkProtocolTest.frame(0,2,false),1100);check(s.get(0,1100)==null);
  s.accept(BkProtocolTest.frame(0,3,true),1200);s.tick(4000);check(s.get(0,4000)==null);
  check(s.start(5000));check(!s.hasContact(5000));s.stop();check(!s.hasContact(5000));check(ops.equals(Arrays.asList(1,2,1,3)));
  BkSession fail=new BkSession(b->false);check(!fail.start(0));
  System.out.println("BK session tests PASS");
 }
}
