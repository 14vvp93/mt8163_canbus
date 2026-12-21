package n12.mazda.canbus;
import java.util.*;
import java.security.MessageDigest;
import java.io.IOException;
public class N12UpdateTest {
 static byte[] image=new byte[27740];
 static String sha;
 static byte[] reply(byte[] p){byte[] b=N12Update.frame(p);b[1]=0x69;int s=0;for(int i=1;i<b.length-1;i++)s+=b[i]&255;b[b.length-1]=(byte)~s;return b;}
 static class Fake implements N12Update.Wire {
  long time;int baud,offset,mode;boolean started;boolean trace;int nack,ack;ArrayDeque<byte[]> q=new ArrayDeque<>();
  Fake(int mode){this.mode=mode;}
  public long now(){return time;}
  public void baud(int b){baud=b;if(trace)System.out.println("BAUD "+b);}
  public byte[] receive(){time+=50;return q.isEmpty()?new byte[0]:q.remove();}
  void add(byte[] p){byte[] b=reply(p);q.add(Arrays.copyOf(b,2));q.add(Arrays.copyOfRange(b,2,b.length));}
  void request(){if(offset==image.length){add(new byte[]{(byte)0x85});return;}int n=Math.min(64,image.length-offset);add(new byte[]{2,(byte)n,(byte)(offset>>16),(byte)(offset>>8),(byte)offset});}
  public void send(byte[] b)throws IOException{
   if(trace)System.out.println(java.util.HexFormat.of().formatHex(b));
   if(b.length==1){if((b[0]&255)==240)nack++;if((b[0]&255)==255)ack++;return;}if(b[0]!=(byte)0x2e)return;
   int cmd=b[3]&255;
   if(cmd==6&&mode==5){add(new byte[]{1,0x5e,0x6a,(byte)0xea,(byte)0x87});return;}
   if(cmd==6&&mode==8)return;
   if(cmd==6){byte[] id="IAP-RZ-00-0002-N12".getBytes(java.nio.charset.StandardCharsets.US_ASCII);byte[] p=new byte[id.length+1];p[0]=(byte)0x86;System.arraycopy(id,0,p,1,id.length);if(mode==1)p[1]=0;if(mode==6){byte[] bad=reply(p);bad[bad.length-1]^=1;q.add(bad);}add(p);}
   if(cmd==1)add(new byte[]{1,0x5e,0x6a,(byte)0xea,(byte)0x87});
   if(cmd==0x81){started=true;if(mode==2)add(new byte[]{(byte)0x85});else if(mode==3)add(new byte[]{2,65,0,0,0});else if(mode==9)add(new byte[]{2,1,(byte)0xff,(byte)0xff,(byte)0xff});else if(mode!=7)request();}
   if(cmd==0x83){int off=((b[4]&255)<<16)|((b[5]&255)<<8)|(b[6]&255);int n=b.length-8;if(off!=offset||!Arrays.equals(Arrays.copyOfRange(b,7,7+n),Arrays.copyOfRange(image,off,off+n)))throw new AssertionError("data");offset+=n;if(mode==10&&offset==64)add(new byte[]{(byte)0x84});else request();}
  }
 }
 public static void main(String[] args)throws Exception{
  if(args.length==1&&args[0].equals("frames")){
   for(int n=1;n<=200;n++)for(int seed=0;seed<4;seed++){
    byte[] p=new byte[n];for(int i=0;i<n;i++)p[i]=(byte)(i*37+seed*83+n);
    System.out.println(java.util.HexFormat.of().formatHex(N12Update.frame(p)));
   }return;
  }
  if(args.length>=1&&args[0].equals("session")){
   if(args.length>1)image=new byte[Integer.parseInt(args[1])];
   boolean resume=args.length>2;
   for(int i=0;i<image.length;i++)image[i]=(byte)(i*37);
   String digest=java.util.HexFormat.of().formatHex(MessageDigest.getInstance("SHA-256").digest(image));
   Fake f=new Fake(resume?5:0);f.trace=true;new N12Update(f).run(image,digest,image.length,resume,(stage,n,total)->{});return;
  }
  new Random(12).nextBytes(image);StringBuilder s=new StringBuilder();for(byte b:MessageDigest.getInstance("SHA-256").digest(image))s.append(String.format("%02x",b&255));sha=s.toString();
  for(int mode=0;mode<11;mode++){Fake f=new Fake(mode);boolean ok=false;try{new N12Update(f).run(image,mode==4?"bad":sha,image.length,mode==5,(stage,n,total)->{});ok=true;}catch(IOException expected){if(mode==0||mode==5||mode==6)throw expected;}
   boolean success=mode==0||mode==5||mode==6;
   if(ok!=success||success&&f.offset!=image.length||mode==4&&f.baud!=0||mode==1&&f.started)throw new AssertionError("mode "+mode);if(mode==6&&f.nack==0)throw new AssertionError("missing NACK");if(mode==8&&f.started)throw new AssertionError("started without identity");
  }System.out.println("N12 updater regression passed");
 }
}
