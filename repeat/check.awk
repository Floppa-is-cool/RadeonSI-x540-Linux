# SPDX-License-Identifier: MIT
# Strict transcript gate in addition to the probe's own fence and pixel checks.
function reject(why) {
 print "STOP evidence line " NR " (" why "): " $0
 bad=1
 exit 65
}
/^FAIL |^STOP / { reject("probe failure") }
/^GL_RENDERER=/ {
 if (index($0,"GL_RENDERER=Samsung Xclipse 540 (experimental) (radeonsi, rembrandt, ACO, DRM 3.49")!=1 || renderer++) reject("renderer")
}
/^GLSL 330 compiled and linked$/ { shader=1 }
/^ARIEL CB0 linear=1 dcc=0 / { cb=1 }
/^ARIEL clear gfx blitter 64x64 linear$/ { blit=1 }
/^ARIEL submit / {
 if ($0 !~ /^ARIEL submit ip=0 bos=[1-9][0-9]* result=0$/) reject("submission")
 if (active) submitted=1
}
/^ARIEL map / {
 if ($0 !~ /^ARIEL map linear=1 staging=0 stride=256 .* box=64x64$/) reject("map")
 maps++
 if (active) mapped=1
}
/^upload fence result=0x911[ac]$/ { uf=1 }
/^PASS upload 4096 pixels$/ { upload=uf && maps>=1 }
/^clear fence result=0x911[ac]$/ { cf=1 }
/^PASS clear 4096 pixels$/ { clear=cf && maps>=2 && blit && upload }
/^BEGIN reuse / {
 if (!clear || active || frame>=8 || $0!="BEGIN reuse frame=" (frame+0)) reject("order")
 active=1
 submitted=mapped=fence=pixels=0
}
/^GL fence result=/ {
 if (!active || fence || $0 !~ /^GL fence result=0x911[ac]$/) reject("GL fence")
 fence=1
}
/^PASS draw / {
 if (!active || !fence || !mapped || pixels || $0!="PASS draw 4096 pixels") reject("readback")
 pixels=1
}
/^PASS reuse frame=/ {
 if (!active || !submitted || !pixels || $0!="PASS reuse frame=" (frame+0) " pixels=4096") reject("frame")
 active=0
 frame++
}
/^PASS reuse frames=/ {
 if (frame!=8 || active || $0!="PASS reuse frames=8 pixels=32768") reject("summary")
 summary++
}
END {
 if (bad) exit 65
 if (!renderer || !shader || !cb || frame!=8 || active || summary!=1) reject("incomplete")
}
