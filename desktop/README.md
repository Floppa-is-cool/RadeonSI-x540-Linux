# OneLinux-FE 0.20 alpha 1 and 2 companion

[Current desktop handoff](HANDOFF.md) · FE alpha 2 uses the same driver archive. The next physical gate is guest libdrm classification.

Baseline b6310cb5fc7ec081c55719e0b18cb0b651e07640. Read [FINDINGS](../FINDINGS.md) first. Leave exp1.6 and Lab 11.1 intact. The SM-X520 owner verified 65,536 samples in Alpha 10, four D24 poses (16,384 pixels) and four saved frames expanded by CPU (13,271,040 pixels per X11 and X4FB check) in 11.1. The FE alpha 1 tablet attempt stopped before allocation. Live desktop rendering remains unverified.

0010 is an isolated Mesa 26.1.0 experiment for the OneLinux-FE native18-radeonsi branch. With X540_EXPERIMENTAL=1 and X540_X11_COPY=1 the XImage presentation frontend opens a RadeonSI pipe through renderD128. It uses mapped color data for X11 copies. The loader's software presentation choice describes the transport. The driver build has no software rasterizer. There is no DRI3, zero-copy display or Vulkan here. Extending linear resources, formats and graphics clears to desktop sizes is unvalidated. Keep single-threaded submission precautions, USWC, no tiling and compression restrictions. Do not copy these libraries to a system prefix.

On x86-64 Linux use the [Noble kit](../exp1.1/noble-kit) prerequisites. From this checkout run

    cd desktop
    sha256sum -c SHA256SUMS
    B=$(mktemp -d)
    bash build "$B"
    mkdir "$B/exact"
    tar -xJf x540-x11-trial1.tar.xz -C "$B/exact"
    (cd "$B/exact/x540" && sha256sum --quiet -c SHA256SUMS)

build prepares exp1.4, applies 0008 through 0010 and repackages the rebuilt Mesa libraries with the original BO and offscreen probes plus bin/live. The included baseline REPORT and run files describe the legacy kit only. Use the FE selector. The distributed build reused a populated Noble build tree. Compiler and build paths can change the hashes. Use exact/x540 for the matching image. Its inner manifest digest is d920216674c3c110ea146e06f37bb9c4d8967519bb04fe319cb700b71669b020.

The FE selector checks the manifest, eligibility, guarded COPY_DATA and offscreen pixels before running live as the desktop user. Four changing EGL swaps must match 16,384 pixels in each of XGetImage and the advancing persistent X4FB stream. A separate GLX shader and window probe gates Gala. Stop on failure or timeout. Never automatically repeat a hardware attempt. Collect the first OE_GPU failure privately. A user-space timeout cannot guarantee recovery from a kernel hang.

ARM64 glibc 2.39 immediate loader and negative tests passed. A HOST_CONTROL binary against Ubuntu llvmpipe passed four live frames under QEMU. This exercises the check and CPU transport only. Physical display, stability, compatibility and performance remain open. See [FE handoff](https://github.com/Floppa-is-cool/OneLinux-FE/blob/native18-radeonsi/native18/rebuild/HANDOFF.md) for pairing, test conditions and return procedure.
