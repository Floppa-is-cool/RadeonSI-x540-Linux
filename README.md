# RadeonSI-x540-Linux

[Alpha 5 APK, source and checksums](releases/x540-lab-alpha5/) · [Build guide](X540-Lab/README.md) · [Hardware findings](exp1.4/README.md) · [Alpha 4](releases/x540-lab-alpha4/) · [Deferred RADV control](fallback/)

SM-X520 Alpha 4 passed the GFX copy and linear texture upload checks. The separate renderbuffer clear failed before the application draw. Alpha 5 isolates the graphics clear path. Native desktop rendering remains unverified.
