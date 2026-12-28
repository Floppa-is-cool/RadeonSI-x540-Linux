# SPDX-License-Identifier: MIT
function reject(reason) {
    print "STOP " reason " at transcript line " NR " " $0
    bad=1
    exit 65
}
function step(n) {
    if (pos!=n) reject("order")
    pos++
}
BEGIN { if(stage!="texture")reject("stage") }
/^FAIL |^STOP / { reject("failure") }
/^ELIGIBILITY / { if($0!="ELIGIBILITY failures=0")reject("eligibility"); step(0) }
/^GL_RENDERER=/ {
    if(index($0,"GL_RENDERER=Samsung Xclipse 540 (experimental) (radeonsi, rembrandt, ACO, DRM 3.49,")!=1)reject("renderer")
    step(1)
}
/^PASS GLSL 330 sampler$/ { step(2) }
/^BEGIN image / { if($0!="BEGIN image texture size=256")reject("image"); step(3) }
/^FENCE / {
    if(NF!=3 || $3 !~ /^result=0x911[ac]$/)reject("fence")
    if($2=="upload")step(4)
    else if($2=="sample")step(7)
    else reject("unknown fence")
}
/^BEGIN tile=/ {
    if(tile>=16 || $0!="BEGIN tile=" (tile+0) " x=" (tile%4*64) " y=" (int(tile/4)*64))reject("tile")
    step(5)
}
/^ARIEL image / {
    if(pos<4 || pos>6 || $0 !~ /^ARIEL image RGBA8 256x256 format=42 original=56 levels=[1-9] last=[0-8]$/)reject("format")
    if(substr($8,6)+0 >= substr($7,8)+0)reject("mip range")
    descriptor=1
}
/^ARIEL CB0 / {
    if(pos!=6 || $0 !~ /^ARIEL CB0 linear=1 dcc=0 /)reject("color surface")
    cb=1
}
/^ARIEL submit / {
    if(!descriptor || !cb || $0 !~ /^ARIEL submit ip=0 bos=[1-9][0-9]* result=0$/)reject("graphics submission")
    step(6)
}
/^BEGIN glReadPixels$/ { step(8) }
/^ARIEL map / {
    if($0!="ARIEL map linear=1 staging=0 stride=256 format=PIPE_FORMAT_R8G8B8A8_UNORM box=64x64")reject("readback")
    step(9)
}
/^STATS / {
    if($0!="STATS pixels=4096 mismatch=0 zero=0 sentinel=0 opaque=4096 alpha_only=0")reject("pixels")
    step(10)
}
/^PASS tile=/ {
    if($0!="PASS tile=" (tile+0) " pixels=4096")reject("tile completion")
    step(11)
    tile++
    if(tile<16)pos=5
}
/^PASS image / {
    if(tile!=16 || $0!="PASS image texture size=256 pixels=65536")reject("image completion")
    step(12)
}
/^PASS texture complete$/ { step(13) }
END { if(bad || pos!=14)exit 65 }
