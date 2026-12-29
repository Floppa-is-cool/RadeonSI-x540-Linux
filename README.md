# RadeonSI-x540-Linux

[Current desktop handoff](desktop/HANDOFF.md) · FE alpha 2 uses the same driver archive. The next physical gate is guest libdrm classification.

[Download X540 Lab Alpha 11.1](https://raw.githubusercontent.com/Floppa-is-cool/RadeonSI-x540-Linux/x540-lab-alpha11-1/releases/x540-lab-alpha11-1/X540-Lab-alpha11.1.apk) · [Checksums and patch](releases/x540-lab-alpha11-1/) · [Tablet guide](X540-Lab/) · [Hardware findings through Alpha 11.1](FINDINGS.md)

**All four Alpha 11.1 stages passed in a fresh SM-X520 session.** The owner verified 16,384 native depth-tested pixels. XGetImage and X4FB each verified 13,271,040 pixels across four private Xvfb snapshots. No repeat is needed. This is native EGL/GBM rendering with CPU-copy presentation. Desktop GLX, Android scanout and continuous updates still need separate checks.

[3D and Linux X11 test report](scene/) · [ARM64 driver](releases/x540-lab-alpha10/) · [Static bridge](bridge/) · [Compute-clear investigation](exp1.4/) · [Credits and licenses](X540-Lab/SOURCES.md)
