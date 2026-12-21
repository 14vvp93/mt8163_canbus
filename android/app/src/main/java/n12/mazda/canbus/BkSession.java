package n12.mazda.canbus;
/** Single-thread owner; transport must be explicitly authorized by caller. */
public final class BkSession {
 public interface Transport { boolean send(byte[] frame); }
 private final Transport transport;
 private final BkStream stream=new BkStream();
 private final BkVehicleState state=new BkVehicleState();
 private final String[] keyDiag=new String[6];
 public String diagnostics(){return state.diagnostics()+" rejectedFrames="+stream.rejected()+"\nINFO counters: "+java.util.Arrays.toString(keyDiag);}
 private void diag(BkProtocol.Report r){
  if(r.slot>=13){
   StringBuilder hex=new StringBuilder(r.slot==13?"28F low=":"28F high=");
   for(byte v:r.data)hex.append(String.format(java.util.Locale.ROOT,"%02X ",v&255));
   keyDiag[r.slot-9]=hex.toString();return;
  }
  String[] names={"MODE/PREV","NEXT/blocked","hook/attempt","accepted/rejected"};
  java.nio.ByteBuffer b=java.nio.ByteBuffer.wrap(r.data).order(java.nio.ByteOrder.LITTLE_ENDIAN);
  keyDiag[r.slot-9]=names[r.slot-9]+"="+Integer.toUnsignedString(b.getInt())+"/"+Integer.toUnsignedString(b.getInt());
 }
 private boolean active,receivedReport;
 private long lastContact,lastRx;
 public boolean isActive(){return active;}
 public boolean hasContact(long now){return active&&receivedReport&&now>=lastRx&&now-lastRx<3000;}
 public BkSession(Transport transport){this.transport=transport;}
 public boolean start(long now){
  if(active)return true;
  clear();state.reset();stream.clearDiagnostics();
  active=transport.send(BkProtocol.control(1));lastContact=lastRx=now;return active;
 }
 public void tick(long now){
  if(!active)return;
  long elapsed=now-lastContact;
  if(elapsed<0||elapsed>=3000||now-lastRx<0||now-lastRx>=3000){disconnect();return;}
  if(elapsed>=1000){
   if(!transport.send(BkProtocol.control(2))){disconnect();return;}
   lastContact=now;
  }
 }
 public void accept(byte[] bytes,long now){
  if(active)stream.accept(bytes,r->{if(r.slot>=9){diag(r);return;}if(state.accept(r,now)){lastRx=now;receivedReport=true;}});
 }
 public BkProtocol.Report get(int slot,long now){
  if(!active||slot<0||slot>=9)return null;
  return state.report(slot,now);
 }
 public void stop(){try{if(active)transport.send(BkProtocol.control(3));}finally{disconnect();}}
 public void disconnect(){active=false;clear();}
 private void clear(){receivedReport=false;java.util.Arrays.fill(keyDiag,null);state.disconnect();stream.reset();}
}
