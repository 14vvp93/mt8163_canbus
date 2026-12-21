package n12.mazda.canbus;
import java.util.Locale;
/** Passive BK reference decoding; * = not calibrated on this vehicle. */
final class BkDecoded {
 private static final int[] LENGTHS={8,8,2,8,3,8,8,4,7};
 private static int u(byte[] b,int i){return b[i]&255;}
 private static int w(byte[] b,int i){return u(b,i)*256+u(b,i+1);}
 private static String f(double n){return String.format(Locale.ROOT,"%.1f",n);}
 private static String flag(int b,int mask){return (b&mask)!=0?"ON":"OFF";}
 private static String door(int b,int mask){return (b&mask)!=0?"OPEN":"CLOSED";}
 private static String trip(int n,double scale){return n>=65534?"—":f(n/scale);}
 static String describe(int slot,byte[] b){
  if(b==null||slot<0||slot>=9||b.length!=LENGTHS[slot])return "Unavailable";
  switch(slot){
   case 0:return "RPM* "+(w(b,0)==32768?"—":Integer.toString(w(b,0)))+" rpm | Speed* "+(w(b,4)==32768?"—":f(w(b,4)/100.0))+" km/h | Pedal* "+f(u(b,6)/2.0)+"% | W1 "+w(b,2);
   case 1:return "Coolant* "+(u(b,0)>167?"—":Integer.toString(u(b,0)-40))+" °C | Fuel counter "+u(b,2)+" | B1 "+u(b,1);
   case 2:return "Left indicator* "+flag(u(b,0),32)+" | Right indicator* "+flag(u(b,0),64)+" | Hazard phase* "+flag((u(b,0)&96)==96?1:0,1);
   case 3:return "Front left "+door(u(b,0),128)+" | Front right* "+door(u(b,0),64)+"\n  Rear left* "+door(u(b,0),32)+" | Rear right* "+door(u(b,0),16)+" | Hatch* "+door(u(b,0),8)+"\n  Handbrake* "+flag(u(b,3),1)+" | Reverse* "+flag(u(b,3),2)+" | High beam* "+flag(u(b,3),64)+" | A/C* "+flag(u(b,3),8)+" | Outside* "+((((u(b,5)&3)*64+(u(b,6)>>2)+40)&255)-100)+" °C\n  Temp channels (raw)* "+u(b,2)+"/"+(u(b,1)&1)+" and "+u(b,6)+"/"+(u(b,5)&1);
   case 4:return "Ignition* "+flag(u(b,0),32)+" | Key/ACC* "+flag(u(b,0),64)+" | PJCAN ACC candidate "+flag(u(b,0),255);
   case 5:return "Instant* "+trip(w(b,2),10)+" L/100km | Average* "+trip(w(b,4),10)+" L/100km | Range* "+trip(w(b,6),1)+" km | Avg speed raw "+u(b,1)+" | Units raw "+u(b,0);
   case 6:return "Driver belt candidate* "+((u(b,1)>>5)&1)+" | Passenger belt candidate* "+((u(b,1)>>6)&1)+" (polarity unknown)";
   case 7:int t=u(b,1),v=u(b,3);String set=(v&120)==0?"OFF":((t>>4)>9||(t&15)>9?"—":f(10*(t>>4)+(t&15)+((u(b,2)&56)!=0?0.5:0)));
    return "Setpoint* "+set+" °C | Fan* "+Math.max(0,((v>>3)&15)-1)+" | AMB select "+flag(u(b,0),2)+" | Fan field raw "+(v&120);
   case 8:return "HVAC clutch/defrost candidate (raw only)";
   default:return "Unknown";
  }
 }
}
