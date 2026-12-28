# RadeonSI-x540-Linux

[Download X540 Lab Alpha 9](releases/x540-lab-alpha9/X540-Lab-alpha9.apk) · [ARM64 driver, checksums and patch](releases/x540-lab-alpha9/) · [Tablet guide](X540-Lab/README.md) · [Test report](scale/README.md)

[Hardware findings through Alpha 9](FINDINGS.md)

The SM-X520 owner verified native RadeonSI texture sampling using format 42 on Alpha 9. All 4,096 pixels matched. The earlier Alpha 8 comparison failed on the first pixel. Larger images and accelerated desktop presentation remain unverified.

[Preserved Alpha 8 branch](https://github.com/Floppa-is-cool/RadeonSI-x540-Linux/tree/x540-lab-alpha8) · [Alpha 7](releases/x540-lab-alpha7/) · [Alpha 6 bridge](bridge/) · [Baseline driver](releases/x540-lab-alpha5/) · [Compute-clear investigation](exp1.4/) · [Credits](X540-Lab/SOURCES.md)
