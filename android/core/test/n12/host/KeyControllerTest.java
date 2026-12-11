package n12.host;

import java.util.HashMap;
import java.util.List;
import java.util.Map;
import static n12.host.KeyController.Type.*;

public final class KeyControllerTest {
    private static final KeyController.Config CONFIG=new KeyController.Config(1200,5000,5000,"music","pause","clock");
    private static void empty(List<KeyController.Event> e){assert e.isEmpty():e.size();}
    private static KeyController.Event one(List<KeyController.Event> e,KeyController.Type type){
        assert e.size()==1:e.size();assert e.get(0).type==type:e.get(0).type;return e.get(0);
    }
    private static void invalid(Runnable r){
        try{r.run();throw new AssertionError("expected invalid input");}
        catch(IllegalArgumentException expected){}
    }
    public static void main(String[] args){
        int cases=0;
        for(KeyController.Profile p:KeyController.Profile.values()){
            int prev=p==KeyController.Profile.STANDARD?18:19,next=p==KeyController.Profile.STANDARD?19:18;
            for(int raw:new int[]{prev,next})for(int t=0;t<=5001;t++){
                KeyController c=new KeyController(p,CONFIG);
                empty(c.feed(raw,0,true));
                List<KeyController.Event> e=c.feed(0,t,true);
                if(t>=5000)empty(e);
                else if(t<1200)assert one(e,MEDIA_KEY_TAP).raw==raw;
                else {KeyController.Event a=one(e,CUSTOM_ACTION);assert !a.info&&a.raw==raw&&a.action.equals(raw==prev?"music":"pause");}
                empty(c.feed(0,t+1,true));cases++;
            }
            KeyController c=new KeyController(p,CONFIG);
            empty(c.feed(prev,0,true));empty(c.advance(1200,true));empty(c.feed(prev,1300,true));
            empty(c.advance(5000,true));empty(c.feed(prev,5100,true));empty(c.feed(0,5200,true));
            empty(c.feed(prev,5300,true));one(c.feed(0,6500,true),CUSTOM_ACTION);
            empty(c.feed(17,6600,true));one(c.advance(7800,true),ENTER_INFO);empty(c.feed(0,7900,true));
            empty(c.feed(prev,8000,true));one(c.feed(0,8100,true),PREV_UNRESOLVED);
            empty(c.feed(prev,8200,true));assert one(c.feed(0,9400,true),CUSTOM_ACTION).info;
            empty(c.feed(next,9500,true));one(c.advance(10700,true),RESET_CANDIDATE);empty(c.feed(0,10800,true));
            empty(c.feed(next,10900,true));assert one(c.advance(11000,false),EXIT_INFO).reason.equals("gate");
            empty(c.advance(12100,true));empty(c.feed(0,12200,true));
            empty(c.feed(next,12300,false));one(c.feed(0,13500,false),CUSTOM_ACTION);
            empty(c.feed(prev,13600,true));empty(c.feed(next,13700,true));one(c.feed(0,13800,true),MEDIA_KEY_TAP);
            empty(c.feed(prev,13900,true));empty(c.cancel(15200));empty(c.feed(prev,15300,true));empty(c.feed(0,15400,true));
            empty(c.feed(prev,15500,true));KeyController.Event event=one(c.feed(0,16700,true),CUSTOM_ACTION);
            invalid(()->c.advance(16699,true));
            Map<String,ActionRouter.Action> bindings=new HashMap<>();
            bindings.put("music",new ActionRouter.Action(ActionRouter.Kind.LAUNCH_APP,"com.example.music",null));
            ActionRouter router=new ActionRouter(bindings);bindings.clear();
            final int[] calls={0};
            ActionRouter.Executor executor=a->{calls[0]++;assert a.targetPackage.equals("com.example.music");return true;};
            assert router.dispatch(event,executor)==ActionRouter.Result.DISABLED&&calls[0]==0;
            router.setEnabled(true);
            assert router.dispatch(event,executor)==ActionRouter.Result.EXECUTED&&calls[0]==1;
            assert router.dispatch(event,a->false)==ActionRouter.Result.FAILED;
            assert router.dispatch(event,a->{throw new SecurityException();})==ActionRouter.Result.FAILED;
            empty(c.feed(next,16800,true));
            assert router.dispatch(one(c.feed(0,18000,true),CUSTOM_ACTION),executor)==ActionRouter.Result.UNASSIGNED;
            assert calls[0]==1;
            KeyController defaults=new KeyController(p,new KeyController.Config(1200,5000,5000,null,null,null));
            assert one(defaults.feed(prev,0,true),PASS).down;
            assert !one(defaults.feed(0,100,true),PASS).down;
            assert one(defaults.feed(20,200,true),PASS).down;
            List<KeyController.Event> replacement=defaults.feed(21,300,true);
            assert replacement.size()==2&&!replacement.get(0).down&&replacement.get(1).down;
            assert !one(defaults.cancel(400),PASS).down;
            empty(defaults.feed(21,500,true));empty(defaults.feed(0,600,true));
            invalid(()->defaults.feed(256,700,true));
        }
        invalid(()->new KeyController.Config(5000,5000,5000,null,null,null));
        invalid(()->new ActionRouter.Action(ActionRouter.Kind.SEND_INTENT,null,"example.ACTION"));
        invalid(()->new ActionRouter.Action(ActionRouter.Kind.LAUNCH_APP,"bad package",null));
        System.out.println("Java key controller: "+cases+" release boundaries; lifecycle and action router passed");
    }
}
