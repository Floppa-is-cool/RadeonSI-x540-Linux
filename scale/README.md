# X540 Lab Alpha 10 • larger texture upload

[Hardware findings through Alpha 9](../FINDINGS.md) · [Tablet guide](../X540-Lab/README.md) · [Files and hashes](../releases/x540-lab-alpha10/) · [Offline 3D and X11 prototype](../scene/)

**SM-X520 Alpha 10 hardware status is pending.** Alpha 9 verified the 64×64 case using image format 42. The Alpha 10 diagnostic uses the same GLSL 330 texelFetch and RGBA8 pattern with a larger source. It does not repeat the Alpha 9 small upload or launch an X server. No desktop selection, system installation or Android vendor change is included.

[Patch 0009](../exp1.6/0009-256-image.patch) extends the format lookup to 256×256. No other size is added. The GFX10.3 profile, GFX11 ACO adaptation, register map, mip fields, GTT USWC policy, synchronization, small clear workaround and readback limits remain unchanged. The uploaded image is 256 KiB. Expected RGBA bytes are x, y, x XOR y and 255.

The probe uses a 4×4 grid of 64×64 regions in row-major order. Each uniform gives the integer source origin for one draw into the same 64×64 renderbuffer. Every draw requires a GL fence and exact readback before the next draw. A mismatch reports the region, absolute source coordinate and RGBA values. GL errors, timeout and wrong pixels stop the run. The app persists a stop before requesting root. The transcript checker rejects missing format, incorrect region order, absent submissions, failed fences, unexpected readback layout and incomplete counts. A zero process status without sufficient evidence becomes exit 65. The stage budget is 45 seconds. Each fence gets one wait of at most five seconds.

A complete result requires 16 successful checks and 65,536 matching pixels. This tests a larger upload, sampling across row boundaries, and reuse of the small target. It does not validate a 256×256 render target, mip chains, filtering, depth, sustained throughput, X11 or desktop operation.

## Offline evidence

The [ARM64 descriptor control](../exp1.6/descriptor.c) compares eight Mesa descriptor words for 64×64 and 256×256 with single and multiple allocated levels. Negative controls cover 256×64, 128×128, multisampling, another PCI ID and R8. The package checks compare the device probe, dependency list and libraries other than Gallium with Alpha 9. ARM64 user-mode checks cover the ABI, synthetic identity, loader, invalid devices and transcript parsing. Simulated root and JVM checks cover manual order, failure lockout, recovery and cleanup.

The separate software reference checks every coordinate and injects first-pixel alpha loss, final-pixel corruption, a stale region, all-zero data and a fence timeout. An independent host control tests 3D depth and X11 copy behavior. Neither reference is included in the tablet payload. See [test results](../releases/x540-lab-alpha10/host-tests.txt) and [component credits](../X540-Lab/SOURCES.md).

If the tablet passes, move to a visible 3D application and Linux X11 experiment with separate rendering and presentation evidence. If it fails, save the first failure and preceding evidence. Do not retry.
