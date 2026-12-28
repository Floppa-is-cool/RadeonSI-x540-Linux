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
        String[] commands={"info","buffers","offscreen","threads","bridge","x11","logs","cleanup"};
        for(String c:commands){
            for(int i=0;i<=6;i++)for(boolean stop:new boolean[]{false,true})for(boolean session:new boolean[]{false,true}){
                boolean allowed=LabProtocol.allowed(c,i,stop,session);
                if(c.equals("logs")||c.equals("cleanup")) check(allowed==session);
                else check(allowed==(!stop&&i<6&&commands[i].equals(c)&&session==(i>0)));
            }
            Files.writeString(Path.of("build/test/"+c),LabProtocol.command(script,c,sid,128,0,c.equals("x11")));
            if(c.equals("logs")||c.equals("cleanup"))continue;
            LabProtocol.Result r=new LabProtocol.Result(c);
            check(!r.ok(0));r.line("CHECKED "+c);check(!r.ok(0));
            r.line("END "+c+" exit=0");check(!r.ok(0));r.line("CHECKED "+c);
            if(c.equals("bridge")){check(!r.ok(0));r.line("FRAME X");check(!r.ok(0));r.line("FRAME "+"R".repeat(2560));}
            check(r.ok(0));check(!r.ok(124));check(!r.ok(1));
        }
        check(LabProtocol.supported("SM-X520")&&LabProtocol.supported("SM-A566E")&&!LabProtocol.supported("SM-X526"));
        bad(()->LabProtocol.command(script,"foo",sid,128,0,false));
        bad(()->LabProtocol.command(script,"info",sid+";",128,0,false));
        bad(()->LabProtocol.command(script,"info",sid,127,0,false));
        bad(()->LabProtocol.command(script,"x11",sid,192,0,false));
        bad(()->LabProtocol.command(script,"x11",sid,128,1000,false));
        bad(()->LabProtocol.command(script,"offscreen",sid,128,0,true));
        System.out.println("PASS stage order, persisted stops, root input validation, evidence and exit gates");
    }
}
