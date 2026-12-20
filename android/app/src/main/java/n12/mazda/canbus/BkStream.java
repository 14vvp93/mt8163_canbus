package n12.mazda.canbus;
import java.util.function.Consumer;
/** Bounded incremental decoder. Accepts arbitrary UART chunk boundaries. */
public final class BkStream {
 private final byte[] frame=new byte[17];
 private int used;
 private long rejected;
 public long rejected(){return rejected;}
 public void clearDiagnostics(){rejected=0;}
 public void reset(){used=0;}
 public void accept(byte[] bytes,Consumer<BkProtocol.Report> sink){
  for(byte b:bytes){
   if(used==0 && (b&255)!=252)continue;
   frame[used++]=b;
   if(used==2 && frame[1]!=16){rejected++;used=0;if((b&255)==252)frame[used++]=b;continue;}
   if(used==17){
    BkProtocol.Report report=null;
    try{report=BkProtocol.decode(frame);}catch(IllegalArgumentException ignored){}
    if(report!=null){used=0;sink.accept(report);}
    else {
     rejected++;
     int next=1;while(next<17&&(frame[next]&255)!=252)next++;
     used=17-next;System.arraycopy(frame,next,frame,0,used);
     while(used>=2&&frame[1]!=16){
      next=1;while(next<used&&(frame[next]&255)!=252)next++;
      used-=next;System.arraycopy(frame,next,frame,0,used);
     }
    }
   }
  }
 }
}
