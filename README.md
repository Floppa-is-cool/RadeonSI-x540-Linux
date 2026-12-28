# RadeonSI-x540-Linux

[Alpha 4 download and handoff](releases/x540-lab-alpha4/) · [Build guide](X540-Lab/README.md) · [Hardware findings](exp1.3/README.md) · [Alpha 3](releases/x540-lab-alpha3/) · [Deferred RADV control](fallback/)

SM-X520 Alpha 3 passed GFX COPY_DATA and guarded readback. The offscreen draw fence completed, but pixel (0,0) was transparent black. Alpha 4 isolates the linear transfer path. Hardware OpenGL correctness remains unverified. Keep the existing desktop defaults.
