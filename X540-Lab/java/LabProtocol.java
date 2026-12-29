// SPDX-License-Identifier: MIT
package org.onelinux.x540lab;

import java.util.Arrays;

final class LabProtocol {
    static final String[] STAGES = {"info", "buffers", "cube", "window"};
    static boolean supported(String model) {
        return "SM-X520".equals(model);
    }
    static boolean allowed(String stage, int passed, boolean stopped, boolean hasSession) {
        if (stage.equals("cleanup") || stage.equals("logs")) return hasSession;
        if (stage.equals("recheck")) return stopped && passed==2 && hasSession;
        int pos = Arrays.asList(STAGES).indexOf(stage);
        return !stopped && pos >= 0 && pos == passed && hasSession == (pos > 0);
    }
    static String command(String script, String stage, String id, int node) {
        if (!id.matches("[0-9a-f]{32}") || node!=128 ||
            (!Arrays.asList(STAGES).contains(stage) && !stage.equals("recheck") && !stage.equals("logs") && !stage.equals("cleanup"))) throw new IllegalArgumentException("Invalid session parameters");
        return "sid="+id+"\nstage="+stage+"\nnumber="+node+"\n"+script;
    }
    static final class Result {
        final String stage;
        boolean end, checked;
        boolean summary, invalid;
        final StringBuilder frames=new StringBuilder();
        Result(String s) {stage=s;}
        void line(String s) {
            if(stage.equals("window") && s.startsWith("FRAME ")){
                int i=frames.length()/4096;
                if(i>=4 || s.length()!=4104 || !s.startsWith("FRAME "+i+" ") ||
                        !s.substring(8).matches("[BRC]+"))invalid=true;
                else frames.append(s.substring(8));
            }
            if(s.equals("PASS "+stage+" complete"))summary=true;
            if (s.equals("END "+stage+" exit=0")) end=true;
            if (s.equals("CHECKED "+stage) && end) checked=true;
            if (stage.equals("cleanup") && (s.equals("CLEAN done") || s.equals("CLEAN absent"))) checked=true;
            if (stage.equals("logs") && s.equals("LOGS end")) checked=true;
        }
        boolean ok(int code) {return code==0 && checked && !invalid &&
                (!(stage.equals("cube") || stage.equals("recheck")) || summary) &&
                (!stage.equals("window") || (summary && frames.length()==16384));}
    }
}
