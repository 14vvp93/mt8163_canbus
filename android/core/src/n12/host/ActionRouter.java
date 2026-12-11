package n12.host;

import java.util.Collections;
import java.util.HashMap;
import java.util.Map;

/** Resolves locally configured IDs, never interprets wire bytes as commands. */
public final class ActionRouter {
    public enum Kind { PLAY_PAUSE, MUTE, SWITCH_SOURCE, LAUNCH_APP, SEND_INTENT }
    public enum Result { IGNORED, DISABLED, UNASSIGNED, EXECUTED, FAILED }
    public static final class Action {
        public final Kind kind;
        public final String targetPackage, intentAction;
        public Action(Kind kind,String targetPackage,String intentAction){
            if(kind==null)throw new IllegalArgumentException("kind");
            if(kind==Kind.LAUNCH_APP||kind==Kind.SEND_INTENT){
                if(targetPackage==null||targetPackage.length()>255||
                    !targetPackage.matches("[A-Za-z_][A-Za-z0-9_]*(\\.[A-Za-z_][A-Za-z0-9_]*)+"))
                    throw new IllegalArgumentException("explicit package required");
                if(kind==Kind.SEND_INTENT&&(intentAction==null||intentAction.trim().isEmpty()||intentAction.length()>255))
                    throw new IllegalArgumentException("intent action");
                if(kind==Kind.LAUNCH_APP&&intentAction!=null)throw new IllegalArgumentException("unexpected intent");
            }else if(targetPackage!=null||intentAction!=null)throw new IllegalArgumentException("unexpected target");
            this.kind=kind;this.targetPackage=targetPackage;this.intentAction=intentAction;
        }
    }
    public interface Executor {
        /** Return true only when the platform accepted the requested operation. */
        boolean execute(Action action);
    }
    private final Map<String,Action> actions;
    private boolean enabled;
    public ActionRouter(Map<String,Action> actions) {
        if(actions==null)throw new IllegalArgumentException("actions");
        Map<String,Action> copy=new HashMap<>();
        for(Map.Entry<String,Action> e:actions.entrySet()){
            String id=e.getKey();
            if(id==null||id.trim().isEmpty()||id.length()>128||e.getValue()==null)
                throw new IllegalArgumentException("binding");
            copy.put(id,e.getValue());
        }
        this.actions=Collections.unmodifiableMap(copy);
    }
    public void setEnabled(boolean enabled){this.enabled=enabled;}
    /** Owner must deliver each fresh event once; no retry, no background queue. */
    public Result dispatch(KeyController.Event event,Executor executor){
        if(event==null||event.type!=KeyController.Type.CUSTOM_ACTION)return Result.IGNORED;
        if(!enabled)return Result.DISABLED;
        Action action=actions.get(event.action);
        if(action==null)return Result.UNASSIGNED;
        if(executor==null)return Result.FAILED;
        try{return executor.execute(action)?Result.EXECUTED:Result.FAILED;}
        catch(RuntimeException failure){return Result.FAILED;}
    }
}
