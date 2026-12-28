# RadeonSI-x540-Linux

[Alpha 6 APK, source and checksums](releases/x540-lab-alpha6/) · [Build guide](X540-Lab/README.md) · [Hardware findings and handoff](bridge/README.md) · [Alpha 5](releases/x540-lab-alpha5/) · [Deferred RADV control](fallback/)

SM-X520 Alpha 5 passed the guarded graphics copy, offscreen shader draw and worker upload with verified pixels. The external X server connection failed before GLX. Alpha 6 keeps the exp1.4 driver and adds a private Xvfb frame-copy check. Desktop acceleration remains unverified.
