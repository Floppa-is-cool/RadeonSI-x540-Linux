package org.onelinux.x540lab;
import java.nio.file.*;
import java.util.Arrays;

public final class ProtocolTest {
    static void check(boolean b){if(!b)throw new AssertionError();}
    static void bad(Runnable r){
        try{r.run();}catch(IllegalArgumentException expected){return;}
        throw new AssertionError("Invalid input accepted");
    }
    public static void main(String[] args)throws Exception{
        String script=Files.readString(Path.of("build/assets/root.sh"));
        String sid="0123456789abcdef0123456789abcdef";
        String[] commands={"info","buffers","cube","window","recheck","logs","cleanup"};
        for(String c:commands){
            for(int i=0;i<=4;i++)for(boolean stop:new boolean[]{false,true})for(boolean session:new boolean[]{false,true}){
                boolean allowed=LabProtocol.allowed(c,i,stop,session);
                if(c.equals("logs")||c.equals("cleanup")) check(allowed==session);
                else if(c.equals("recheck"))check(allowed==(i==2&&stop&&session));
                else check(allowed==(!stop&&i<4&&commands[i].equals(c)&&session==(i>0)));
            }
            Files.writeString(Path.of("build/test/"+c),LabProtocol.command(script,c,sid,128));
            if(c.equals("logs")||c.equals("cleanup"))continue;
            LabProtocol.Result r=new LabProtocol.Result(c);
            check(!r.ok(0));r.line("CHECKED "+c);check(!r.ok(0));
            r.line("END "+c+" exit=0");check(!r.ok(0));r.line("CHECKED "+c);
            if(c.equals("cube")||c.equals("recheck")||c.equals("window")){check(!r.ok(0));r.line("PASS "+c+" complete");}
            if(c.equals("window")){
                check(!r.ok(0));
                for(int j=0;j<4;j++)r.line("FRAME "+j+" "+"B".repeat(4096));
                check(r.frames.length()==16384);
            }
            check(r.ok(0));check(!r.ok(124));check(!r.ok(1));
        }
        LabProtocol.Result malformed=new LabProtocol.Result("window");
        malformed.line("FRAME 1 "+"B".repeat(4096));
        check(malformed.invalid);
        check(LabProtocol.supported("SM-X520")&&!LabProtocol.supported("SM-A566E")&&!LabProtocol.supported("SM-X526"));
        bad(()->LabProtocol.command(script,"target",sid,128));
        bad(()->LabProtocol.command(script,"info",sid+";",128));
        bad(()->LabProtocol.command(script,"info",sid,129));
        System.out.println("PASS stage order, persisted stops, root input validation, evidence and exit gates");
    }
}
