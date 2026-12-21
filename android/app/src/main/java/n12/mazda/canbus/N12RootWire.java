package n12.mazda.canbus;
import java.io.*;
import android.os.SystemClock;

/** Root helper transport. Helper must own and restore the tty for its entire lifetime. */
final class N12RootWire implements N12Update.Wire, Closeable {
 private final Process process;
 private final java.util.concurrent.ExecutorService rpc=java.util.concurrent.Executors.newSingleThreadExecutor();
 private boolean failed;
 private final DataInputStream in;
 private final DataOutputStream out;
 N12RootWire(String helper) throws IOException {
  if(!helper.matches("/[a-zA-Z0-9_./-]+"))throw new IOException("Invalid helper path");
  process=new ProcessBuilder("su","-c","exec "+helper).redirectErrorStream(false).start();
  in=new DataInputStream(process.getInputStream());out=new DataOutputStream(process.getOutputStream());
 }
 private synchronized byte[] command(int op,byte[] data)throws IOException{
  if(failed||rpc.isShutdown())throw new IOException("Transport closed");
  if(data.length>4096)throw new IOException("RPC request size");
  java.util.concurrent.Future<byte[]> task=rpc.submit(()->exchange(op,data));
  try{return task.get(op==4?30:5,java.util.concurrent.TimeUnit.SECONDS);}catch(Exception e){failed=true;task.cancel(true);process.destroy();throw new IOException("UART RPC failed: "+e,e);}
 }
 private byte[] exchange(int op,byte[] data)throws IOException{
  out.writeByte(op);out.writeShort(data.length);out.write(data);out.flush();
  int status=in.readUnsignedByte(),n=in.readUnsignedShort();
  if(n>4096)throw new IOException("Helper response size");
  byte[] b=new byte[n];in.readFully(b);
  if(status!=0)throw new IOException(new String(b,java.nio.charset.StandardCharsets.UTF_8));return b;
 }
 void probe()throws IOException{command(4,new byte[0]);}
 public void baud(int rate)throws IOException{if(rate!=19200&&rate!=38400)throw new IOException("Baud");command(1,new byte[]{(byte)(rate>>8),(byte)rate});}
 public void send(byte[] data)throws IOException{command(2,data);}
 public byte[] receive()throws IOException{return command(3,new byte[0]);}
 public long now(){return SystemClock.elapsedRealtime();}
 public void close()throws IOException{rpc.shutdownNow();if(failed){process.destroy();return;}try{out.close();if(!process.waitFor(3,java.util.concurrent.TimeUnit.SECONDS)){process.destroy();throw new IOException("Helper exit timeout");}if(process.exitValue()!=0)throw new IOException("Helper exit "+process.exitValue());}catch(InterruptedException e){Thread.currentThread().interrupt();process.destroy();throw new IOException(e);}finally{in.close();}}
}
