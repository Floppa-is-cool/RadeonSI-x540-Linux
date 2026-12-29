// SPDX-License-Identifier: MIT
package org.onelinux.x540lab;
import java.nio.file.*;

public final class PreviewTest {
    public static void main(String[] args) throws Exception {
        LabProtocol.Result r=new LabProtocol.Result("window");
        for(String line:Files.readAllLines(Path.of(args[0])))r.line(line);
        r.line("END window exit=0");
        r.line("CHECKED window");
        if(!r.ok(0))throw new AssertionError("preview protocol");
        byte[] source=Files.readAllBytes(Path.of(args[1]));
        if(source.length!=65536)throw new AssertionError("capture size");
        for(int i=0;i<16384;i++){
            int b=4*(i^4032); // flip each 64-row GL frame to top first
            char c=source[b]!=0?'R':source[b+1]!=0?'C':'B';
            if(r.frames.charAt(i)!=c)throw new AssertionError("orientation or color at "+i);
        }
        System.out.println("PASS JVM preview parser matches all 16384 original RGB samples");
    }
}
