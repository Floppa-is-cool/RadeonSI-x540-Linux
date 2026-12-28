# RadeonSI-x540-Linux

[Download X540 Lab Alpha 9](releases/x540-lab-alpha9/X540-Lab-alpha9.apk) · [ARM64 driver, checksums and patch](releases/x540-lab-alpha9/) · [Tablet guide](X540-Lab/README.md) · [Test report](scale/README.md)

The SM-X520 passed eight 64×64 worker frames on Alpha 7. Alpha 8 reached a native RadeonSI texture fetch and completed the graphics fence, then failed the first pixel check. Larger images remain untested. Alpha 9 isolates the RGBA8 image format field on a single 64×64 draw. Its exp1.5 driver is a hardware test candidate only. Keep exp1.4 as the known baseline.

[Preserved Alpha 8 branch](https://github.com/Floppa-is-cool/RadeonSI-x540-Linux/tree/x540-lab-alpha8) · [Alpha 7](releases/x540-lab-alpha7/) · [Alpha 6 bridge](bridge/) · [Baseline driver](releases/x540-lab-alpha5/) · [Compute-clear investigation](exp1.4/) · [Credits](X540-Lab/SOURCES.md)
