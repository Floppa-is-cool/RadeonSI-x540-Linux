# RadeonSI-x540-Linux

[Hardware findings through Alpha 9](FINDINGS.md) · [Download X540 Lab Alpha 10](releases/x540-lab-alpha10/X540-Lab-alpha10.apk) · [Driver, checksums and patch](releases/x540-lab-alpha10/) · [Tablet guide](X540-Lab/README.md)

The SM-X520 owner verified native RadeonSI sampling on Alpha 9. All 4,096 pixels matched with RGBA8 image format 42. Alpha 10 tests one 256×256 upload, with 16 checks using the existing small readback surface. Tablet results are pending. The separate 3D and X11 prototype has run only on the host.

[Alpha 10 test report](scale/) · [3D and Linux X11 prototype](scene/) · [Alpha 9 reference](releases/x540-lab-alpha9/) · [Alpha 6 bridge](bridge/) · [Alpha 5 driver](releases/x540-lab-alpha5/) · [Compute-clear investigation](exp1.4/) · [Credits](X540-Lab/SOURCES.md)
