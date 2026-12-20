import n12.mazda.canbus.BkLcd;
public class BkLcdTest {
 public static void main(String[] args){
  byte[] b=BkLcd.body("Mazda");
  if(!BkLcd.valid(b,14)||b[2]!=77||b[6]!=97||b[7]!=32||b[13]!=32)throw new AssertionError();
  for(String s:new String[]{"1234567890123","\n","Мазда"}){
   try{BkLcd.body(s);throw new AssertionError();}catch(IllegalArgumentException expected){}
  }
  if(!BkLcd.valid(BkLcd.body(""),14)||!BkLcd.valid(BkLcd.body("123456789012"),14))throw new AssertionError();
  b[1]=8;if(BkLcd.valid(b,14))throw new AssertionError();
  System.out.println("LCD body PASS");
 }
}
