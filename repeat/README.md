# Eight-frame experiment and evidence

[Install and run](../X540-Lab/README.md) · [Baseline artifacts](../releases/x540-lab-alpha6/) · [Compute-clear investigation](../exp1.4/README.md)

## Evidence boundaries

| Area | Result |
|---|---|
| SM-X520 Alpha 6, owner report | X520XXUBDZJA, Android 17, kernel 6.6.127, SELinux enforcing. SGPU amdgpu 3.49.0 on renderD128, flags 0xc. Eligibility, guarded COPY_DATA, 64×64 upload, graphics clear, native draw and joined-worker UBO passed. Each checked image matched 4,096 pixels. |
| Private Xvfb, owner report | Static CPU copy passed XGetImage and X4FB for all 3,317,760 pixels. External display 0 failed to connect with exit 78 before GLX or DRI3. Android presentation, live Gala and desktop acceleration remain open. |
| Alpha 7 cross build | The exp1.4 tree matched Alpha 5 byte for byte including symlink targets. Driver manifest SHA-256 2a0d259b2a128963dfc41de66dc8e4063a302cf9d3d74ff7f3558bf76ad16b89. Two toolchain directories yielded the same payload SHA-256 211df1a9881b3af87e4212d76dc641c234e10deebed809e21ea90a8d6c706133. |
| Alpha 7 host only | Native predicate rejected llvmpipe. A separately compiled host control passed eight frames. Injected upload, clear, pixel, stale-frame and timeout errors stopped before another draw. ARM64 Ubuntu Base glibc 2.39 loaded the probe and driver under QEMU user mode. Invalid device rejected. Controller tests covered missing evidence, failures, interruption, checksum damage, reboot and cleanup. |
| Alpha 7 on SM-X520 | Pending. No live root or GPU test on the build host. No performance, conformance, normal application or desktop claim. |

## Why this test

The working exp1.4 graphics-clear exception is restricted to a linear 64×64 color target. Resizing now could select the unresolved compute helper. Keep the same compile profile, notiling, GTT USWC, single attachment, workers, GLSL and direct reads. The only new workload is repeated use of one GL uniform buffer and renderbuffer within one context. Frame zero repeats the verified worker baseline. For subsequent frames the CPU worker changes the 16 mapped values by seven modulo 16. The GL thread joins it, unmaps, draws, waits up to five seconds once and compares every RGBA byte before another update. No storage invalidation request after frame zero. GL object reuse does not establish reuse of a particular physical allocation. A full readback serializes frames, so this cannot test deep queues or measure throughput.

The runner requires the pinned native renderer prefix, shader link, upload, graphics blitter clear, CB0 linear without DCC, direct 256-byte pitch, successful graphics submissions, ordered frame markers, eight successful GL fences and all expected pixels. An independent transcript audit runs after the probe. Any failed GL check or pixel comparison terminates the probe immediately. Raw driver diagnostic inconsistencies can also reject the entire stage at audit time. The stage budget is 45 seconds with a five-second kill grace. Preserve the failing frame index, fence result, first wrong coordinate and expected and actual bytes. A stale frame can indicate synchronization or visibility problems without locating the cause.

## Separate work

The ACO GFX11 shader ISA versus GFX10.3 packed local invocation IDs hypothesis remains unresolved. Test group indexing in isolation before changing descriptors or re-enabling compute clears. Larger targets, depth/stencil, blending and sustained loads are subsequent experiments. The independent OneLinux-FE audit on native18-frame-audit adds a known-color XWD, X4FB and local PNG control. Its stock Xvfb route lacks the required DRI3 provider. Leave the production selector and manifest pin in place until the matching external GLX and application gates pass.

The new probe patch, controller and packaging are MIT licensed under ../X540-Lab/LICENSE. Retain the original Mesa, AMD, JimVulkan, Ubuntu Base, libdrm and runtime notices. See ../X540-Lab/SOURCES.md, exp1.1/noble-kit, exp1.2 through exp1.4, and the embedded x540/notices and Ubuntu package copyright files. No device log or signing key is part of the release.
