package n12.mazda.canbus;

import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.security.MessageDigest;
import java.util.Arrays;
import java.util.BitSet;

/** Transport-independent N12 IAP protocol. No Android or root dependency. */
public final class N12Update {
 public interface Wire {
  void baud(int rate) throws IOException;
  void send(byte[] data) throws IOException;
  byte[] receive() throws IOException; // bounded wait, at most 50 ms
  long now(); // monotonic milliseconds
 }
 public interface Progress { void report(String stage,int covered,int total); }
 private static final byte[] MAGIC={0x5e,0x6a,(byte)0xea,(byte)0x87};
 private static final byte[] ID="IAP-RZ-00-0002-N12".getBytes(StandardCharsets.US_ASCII);
 private static int u(byte b){return b&255;}
 public static byte[] frame(byte[] p){
  if(p.length<1||p.length>200)throw new IllegalArgumentException("length");
  byte[] b=new byte[p.length+4];b[0]=0x2e;b[1]=(byte)0xd9;b[2]=(byte)p.length;
  System.arraycopy(p,0,b,3,p.length);int sum=0;
  for(int i=1;i<b.length-1;i++)sum+=u(b[i]);b[b.length-1]=(byte)~sum;return b;
 }
 public static void verify(byte[] image,String sha,int expectedSize) throws Exception {
  if(image.length!=expectedSize||image.length<128+512||image.length>128+0x9800-0x2800||image.length%4!=0)throw new IOException("UPG size");
  StringBuilder s=new StringBuilder();for(byte b:MessageDigest.getInstance("SHA-256").digest(image))s.append(String.format(java.util.Locale.ROOT,"%02x",u(b)));
  if(!s.toString().equalsIgnoreCase(sha))throw new IOException("SHA256 mismatch");
 }
 private final Wire w;
 private byte[] buf=new byte[0];
 private final StringBuilder trace=new StringBuilder();
 private boolean tracing;
 private void log(String label,byte[] data){
  if(!tracing||trace.length()>=4096)return;
  trace.append(w.now()).append(' ').append(label).append(' ');for(int i=0;i<Math.min(data.length,64);i++)trace.append(String.format(java.util.Locale.ROOT,"%02X ",u(data[i])));trace.append('\n');
 }
 private void tx(byte[] data)throws IOException{log("TX",data);w.send(data);}
 public N12Update(Wire wire){w=wire;}
 private void send(int cmd,byte[] data)throws IOException{
  byte[] p=new byte[data.length+1];p[0]=(byte)cmd;System.arraycopy(data,0,p,1,data.length);tx(frame(p));
 }
 private byte[] packet()throws IOException{
  byte[] buffered=parse();if(buffered!=null)return buffered;
  byte[] in=w.receive();if(in.length>0)log("RX",in);if(in.length>4096)throw new IOException("RX overflow");
  int old=buf.length;buf=Arrays.copyOf(buf,old+in.length);System.arraycopy(in,0,buf,old,in.length);return parse();
 }
 private byte[] parse()throws IOException{
  while(buf.length>0){
   if(buf[0]!=0x2e){drop(1);continue;}
   if(buf.length<3)return null;
   int n=u(buf[2]);if(u(buf[1])!=0x69||n<1||n>200){drop(1);continue;}
   if(buf.length<n+4)return null;
   int sum=0;for(int i=1;i<n+4;i++)sum+=u(buf[i]);
   if((sum&255)!=255){tx(new byte[]{(byte)0xf0});drop(1);continue;}
   byte[] p=Arrays.copyOfRange(buf,3,n+3);drop(n+4);tx(new byte[]{(byte)0xff});return p;
  }return null;
 }
 private void drop(int n){buf=Arrays.copyOfRange(buf,n,buf.length);}
 private static boolean magic(byte[] p){return p.length==5&&p[0]==1&&Arrays.equals(Arrays.copyOfRange(p,1,5),MAGIC);}
 private static boolean identity(byte[] p){
  if(u(p[0])!=0x86||p.length<ID.length+1)return false;
  for(int i=0;i<ID.length;i++)if(p[i+1]!=ID[i])return false;
  for(int i=ID.length+1;i<p.length;i++)if(p[i]!=0)return false;return true;
 }
 public void run(byte[] image,String sha,int expectedSize,boolean resume,Progress progress)throws Exception{
  run(image,sha,expectedSize,resume,progress,null,false,()->{});
 }
 public interface Gate {void await() throws Exception;}
 public void run(byte[] image,String sha,int expectedSize,boolean resume,Progress progress,Gate gate,boolean test,Gate beforeWrite)throws Exception{
  trace.setLength(0);tracing=true;if(!test){image=image.clone();verify(image,sha,expectedSize);}buf=new byte[0];long absolute=w.now()+300000;
  if(gate==null&&!resume){w.baud(19200);long end=w.now()+7000;while(w.now()<end)packet();trace.setLength(0);tx(new byte[]{(byte)0xd9,0x46,(byte)0x8c,(byte)0xee});}
  w.baud(38400);if(gate!=null)gate.await();absolute=w.now()+300000;buf=new byte[0];long end=w.now()+15000,next=0;byte[] pending=null;boolean verified=false;
  while(w.now()<end){if(w.now()>=next){send(6,new byte[0]);next=w.now()+(gate==null?1000:50);}byte[] p=packet();if(p!=null&&(identity(p)||(gate==null&&resume&&magic(p)))){verified=true;if(magic(p))pending=p;break;}}
  tracing=false;
  if(!verified)throw new IOException("No verified N12 IAP (38400, 15s)\n"+trace);
  if(test){progress.report("Verified N12 IAP\n"+trace,0,0);return;}
  beforeWrite.await();progress.report("IAP handshake",0,image.length);
  BitSet covered=new BitSet(image.length);boolean ready=false;int last=-1;long advance=w.now();end=w.now()+20000;next=0;
  while(w.now()<end&&w.now()<absolute){
   if(!ready&&w.now()>=next){send(1,MAGIC);next=w.now()+200;}
   byte[] p=pending!=null?pending:packet();pending=null;if(p==null)continue;
   int cmd=u(p[0]);
   if(magic(p)&&!ready){send(0x81,new byte[0]);ready=true;end=w.now()+10000;}
   else if(cmd==2){
    if(!ready||p.length!=5)throw new IOException("Unexpected block");
    int n=u(p[1]),off=(u(p[2])<<16)|(u(p[3])<<8)|u(p[4]);
    if(n<1||n>64||off+n>image.length)throw new IOException("Block range");
    if(off<last)continue;
    if(off>last){last=off;advance=w.now();}
    if(w.now()-advance>15000)throw new IOException("Stalled");
    byte[] data=new byte[n+3];System.arraycopy(p,2,data,0,3);System.arraycopy(image,off,data,3,n);send(0x83,data);
    covered.set(off,off+n);progress.report("Sending",covered.cardinality(),image.length);end=w.now()+10000;
   }else if(cmd==0x82||cmd==0x84)throw new IOException("Loader error "+cmd);
   else if(cmd==0x85){if(!ready||covered.cardinality()!=image.length)throw new IOException("Incomplete coverage");progress.report("Loader success; no readback",image.length,image.length);return;}
  }throw new IOException("Timeout; do not power-cycle or retry blindly");
 }
}
