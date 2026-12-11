package n12.host;

import java.util.ArrayList;
import java.util.List;

/** Single foreground owner. Decoded UART 12 keys only; no Android or serial I/O. */
public final class KeyController {
    public enum Profile { STANDARD, MIXED }
    public enum Key { MODE, PREV, NEXT, RAW }
    public enum Type { PASS, MEDIA_MODE_TAP, MEDIA_KEY_TAP, CUSTOM_ACTION,
        ENTER_INFO, EXIT_INFO, NEXT_CANDIDATE, PREV_UNRESOLVED, RESET_CANDIDATE }
    public static final class Event {
        public final Type type;
        public final Key key;
        public final int raw;
        public final boolean down, info;
        public final String action, reason;
        private Event(Type type, Key key, int raw, boolean down, boolean info, String action, String reason) {
            this.type=type; this.key=key; this.raw=raw; this.down=down;
            this.info=info; this.action=action; this.reason=reason;
        }
    }
    public static final class Config {
        public final long holdMs, idleMs, stuckMs;
        public final String prev, next, infoPrev;
        public Config(long holdMs,long idleMs,long stuckMs,String prev,String next,String infoPrev) {
            if(holdMs<=0||idleMs<=0||stuckMs<=holdMs)throw new IllegalArgumentException("timing");
            this.holdMs=holdMs;this.idleMs=idleMs;this.stuckMs=stuckMs;
            this.prev=validate(prev);this.next=validate(next);this.infoPrev=validate(infoPrev);
        }
        private static String validate(String id) {
            if(id!=null&&(id.trim().isEmpty()||id.length()>128))throw new IllegalArgumentException("action ID");
            return id;
        }
    }
    private final Profile profile;
    private final Config cfg;
    private int observed, held, blocked;
    private long last=-1, start, lastRelease;
    private boolean active, infoAllowed=true, consume, infoAtPress, longSeen, waitRelease;
    private String action;

    public KeyController(Profile profile, Config cfg) {
        if(profile==null||cfg==null)throw new IllegalArgumentException("configuration");
        this.profile=profile;this.cfg=cfg;
    }
    public boolean isInfoActive(){return active;}
    private Key key(int raw) {
        if(raw==17)return Key.MODE;
        if(raw==18)return profile==Profile.STANDARD?Key.PREV:Key.NEXT;
        if(raw==19)return profile==Profile.STANDARD?Key.NEXT:Key.PREV;
        return Key.RAW;
    }
    private void clock(long now) {
        if(now<0||now<last)throw new IllegalArgumentException("nonmonotonic clock");
        last=now;
    }
    private void simple(List<Event> out,Type type,String reason) {
        out.add(new Event(type,null,0,false,false,null,reason));
    }
    private void pass(List<Event> out,int raw,boolean down) {
        out.add(new Event(Type.PASS,key(raw),raw,down,false,null,null));
    }
    private void abort(List<Event> out,long now,boolean block) {
        if(held!=0&&!consume)pass(out,held,false);
        blocked=block&&held!=0?held:0;
        held=0;action=null;lastRelease=now;
    }
    private void gate(List<Event> out,long now,boolean allowed) {
        if(!allowed&&infoAllowed){
            if(held!=0&&(infoAtPress||key(held)==Key.MODE))abort(out,now,true);
            if(active)simple(out,Type.EXIT_INFO,"gate");
            active=false;
        }
        infoAllowed=allowed;
    }
    private void tick(List<Event> out,long now) {
        if(held!=0&&now-start>=cfg.stuckMs){
            abort(out,now,true);
            if(active){active=false;simple(out,Type.EXIT_INFO,"stuck");}
            return;
        }
        if(held!=0&&consume&&!longSeen&&now-start>=cfg.holdMs){
            longSeen=true;
            if(key(held)==Key.MODE&&infoAllowed){
                active=!active;
                simple(out,active?Type.ENTER_INFO:Type.EXIT_INFO,null);
            }else if(key(held)==Key.NEXT&&infoAtPress&&active&&infoAllowed)
                simple(out,Type.RESET_CANDIDATE,null);
        }
        if(active&&held==0&&now-lastRelease>=cfg.idleMs){
            active=false;simple(out,Type.EXIT_INFO,"timeout");
        }
    }
    public List<Event> advance(long now,boolean allowed) {
        clock(now);
        List<Event> out=new ArrayList<>(2);
        gate(out,now,allowed);tick(out,now);return out;
    }
    public List<Event> feed(int raw,long now,boolean allowed) {
        if(raw<0||raw>255)throw new IllegalArgumentException("raw");
        clock(now);
        List<Event> out=new ArrayList<>(3);
        gate(out,now,allowed);
        if(waitRelease){if(raw==0)waitRelease=false;tick(out,now);return out;}
        if(raw!=0&&observed!=0&&raw!=observed)abort(out,now,false);
        tick(out,now);
        if(raw==observed)return out;
        observed=raw;
        if(raw==0){
            blocked=0;
            if(held==0)return out;
            int old=held;Key k=key(old);held=0;lastRelease=now;
            if(!consume)pass(out,old,false);
            else if(longSeen&&action!=null)
                out.add(new Event(Type.CUSTOM_ACTION,k,old,false,infoAtPress,action,null));
            else if(!longSeen){
                if(k==Key.MODE&&!active)simple(out,Type.MEDIA_MODE_TAP,null);
                else if(k==Key.NEXT&&infoAtPress&&active)simple(out,Type.NEXT_CANDIDATE,null);
                else if(k==Key.PREV&&infoAtPress&&active)simple(out,Type.PREV_UNRESOLVED,null);
                else if(!infoAtPress&&k!=Key.MODE)
                    out.add(new Event(Type.MEDIA_KEY_TAP,k,old,false,false,null,null));
            }
            action=null;
            return out;
        }
        if(raw==blocked)return out;
        blocked=0;held=raw;start=now;longSeen=false;infoAtPress=active;
        Key k=key(raw);
        action=k==Key.PREV?(active?cfg.infoPrev:cfg.prev):k==Key.NEXT&&!active?cfg.next:null;
        consume=k!=Key.RAW&&(k==Key.MODE||active||action!=null);
        if(!consume)pass(out,raw,true);
        return out;
    }
    /** Cancel on disconnect, disable, suspend or reconfiguration before replacing this instance. */
    public List<Event> cancel(long now){
        clock(now);
        List<Event> out=new ArrayList<>(2);
        abort(out,now,false);
        if(active)simple(out,Type.EXIT_INFO,"cancel");
        active=false;
        waitRelease=waitRelease||observed!=0;observed=0;
        return out;
    }
}
