# RadeonSI-x540-Linux

[Download X540 Lab Alpha 11.1](https://raw.githubusercontent.com/Floppa-is-cool/RadeonSI-x540-Linux/x540-lab-alpha11-1/releases/x540-lab-alpha11-1/X540-Lab-alpha11.1.apk) · [Checksums and patch](releases/x540-lab-alpha11-1/) · [Tablet guide](X540-Lab/) · [Hardware findings through Alpha 11](FINDINGS.md)

**Keep Alpha 11 installed and its private environment intact.** On the SM-X520, all four depth poses matched 16,384 pixels. The old checker rejected a successful compute-ring submission during D24 setup and stopped with exit 65 before X11. Alpha 11.1 can verify the saved frames once on the same boot. Install as an update and choose **Recheck saved cube**. Only after success choose **Test Linux X11**.

RadeonSI exp1.6 and all graphics binaries remain unchanged. The private CPU-copy replay and the update itself still need tablet verification. OneLinux-FE desktop defaults are unchanged.

[3D and Linux X11 test report](scene/) · [ARM64 driver](releases/x540-lab-alpha10/) · [Static bridge](bridge/) · [Compute-clear investigation](exp1.4/) · [Credits and licenses](X540-Lab/SOURCES.md)
