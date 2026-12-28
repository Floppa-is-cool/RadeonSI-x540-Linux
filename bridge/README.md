# X540 Lab Alpha 6 handoff

Begin with [the build and tablet guide](../X540-Lab/README.md). Driver baseline is RadeonSI-x540-Linux 1b5c621ede9f8ae55f6fc7b13bb0909aabbabfae (Alpha 5). OneLinux-FE native18-x540-alpha3 stays at 7b41f98d36e32f8eabdb88f87e74131d751bac2f. No production changes. The two files frames.c and fb.h in native18/ are unchanged copies from guest/ and display/ in that commit, with the original LICENSE and NOTICE. Only the single-frame conversion is invoked.

## Physical evidence through Alpha 5

The owner's December 28 SM-X520 log covers Android 17 X520XXUBDZJA, kernel 6.6.127, SELinux enforcing and renderD128 amdgpu 3.49.0. Family 147, device 0x73a0, both revisions 0x02300100, flags 0xc. ACCEL_WORKING=1 and GB_ADDR_CONFIG=0x142. Keep USWC GTT with no cached fallback. Alpha 3 drew zero at pixel 0. Alpha 4 passed upload and failed the blue clear. See [the clear change and research](../exp1.4/README.md) and [the deferred RADV control](../fallback/).

Alpha 5 passed guarded GFX COPY_DATA. RadeonSI exp1.4, Mesa 26.1.0, ACO and the small linear graphics clear produced the expected images. Both runs passed all 4,096 pixels each for upload, blue clear and draw, linear stride 256 without staging. The first draw split red and green equally. A joined worker wrote a mapped UBO before submission on the GL thread. The two-axis draw passed too. Clear and draw fences returned 0x911c with successful graphics submissions. This supports native offscreen hardware rendering in the tested configuration. It does not validate general compute, tiling, compression, arbitrary cross-thread reuse or a complete hardware profile. The external display :0 connection failed with exit 78 before DRI3 or GLX. No hang reported.

## Alpha 6 boundary

Alpha 6 reuses the entire Alpha 5 x540 directory. A separate SAVE_WORKER build of exp1.3/render.c saves exactly 16 KiB after validating the worker draw. The next manual step requires all earlier exits and evidence. It opens the capture read-only, drops to uid/gid 65534 without groups or new privileges in the disposable guest, then runs a local authenticated Xvfb with GLX and MIT-SHM disabled. The XKB compiler link is created exclusively inside the new guest. The outer session directory remains private. No external X server or OneLinux session is required.

The client checks the capture, flips GL rows, scales on CPU and copies via XPutImage. It verifies all 2304×1440 RGB values via XGetImage and checks the XWD conversion to X4FB including opaque alpha, format, stride, sequence and all pixels. Android displays a 64×40 sampled palette preview in memory. Confirm red/green stripes above magenta/cyan. This is a static test. The Android bitmap does not exercise the native18 SurfaceFlinger consumer. Stop at 5/6. The last optional stage still requires a separate authorized DRI3 server. Save logs and use cleanup. Never retry a failure or hang.

## Reproduction and follow-up

Use the full branch for the build. bridge/build reads Ubuntu Noble ARM64 URLs and SHA-256 values from ubuntu.lock, accepts BRIDGE_CACHE for previously verified deb files and bundles package copyright files under bridge/notices. The build reuses the pinned Ubuntu Base from the archived Alpha 2 APK. Host checks after packaging, with U pointing to a freshly extracted Ubuntu Base and B to the completed build directory, are

    bash bridge/control "$B"
    bash bridge/control "$B" "$U"
    bash X540-Lab/validation/test-mount "$B" "$U"
    python3 X540-Lab/validation/test-controller.py /path/to/ubuntu-base-24.04.5-base-arm64.tar.gz
    D=$PWD
    (cd "$B" && source ./env && bash "$D/X540-Lab/validation/loader-check" "$U" pkg/opt/x540)

The second control uses QEMU user mode for Xvfb, present and frames with host shell and xkbcomp. Both controls use synthetic input and require local Unix sockets. Neither tests Android's uid transition, namespace policy, GPU or UI. Stop on any denial and retain the log.

If XGetImage fails inspect X visual and input. For X4FB failure after XGetImage inspect XWD metadata, file ownership, stride and converter exit. After a clean static pass compare live XWD and X4FB with native18/gpu/frame-audit.py, then independently check the Android buffer dimensions, crop, transform, format, damage and publication fences. Isolate Gala from the same static pattern. Benchmark application and presented frame counts separately only after correctness. Keep the existing desktop fallback. The exp1.4 compute investigation still needs its own gated probe before enabling more rendering paths.
