# Xclipse 540 · OneLinux-FE driver handoff

Resume on `x540-onelinux` at [47a069c](https://github.com/Floppa-is-cool/RadeonSI-x540-Linux/commit/47a069c1e9fff779f13ed8064c0bee15f478f47e). Pair it with [OneLinux-FE 0.20 alpha 2](https://github.com/Floppa-is-cool/OneLinux-FE/blob/native18-radeonsi/native18/rebuild/HANDOFF.md), controller source [ca6e92b](https://github.com/Floppa-is-cool/OneLinux-FE/commit/ca6e92b67472025da4f0a45a3dc1280a33206b0b). Alpha 2 retains the alpha 1 ARM64 image and driver. No driver rebuild is required to investigate the guest metadata change.

## What the tablet established

The owner tested SM-X520, X520XXUBDZJA, Android 17, kernel 6.6.127 with enforcing SELinux in the standalone Lab. SGPU is amdgpu DRM 3.49 on renderD128 (226:128). RenderD129 is the Exynos display device. Keep non-coherent GTT USWC handling. The A56 needs its own evidence.

| Lab stage | Result |
|---|---|
| 3–6 | Guarded GFX COPY_DATA completed with 0xa53719ce. Linear upload and a scoped graphics clear resolved the small target checks. Static Xvfb replay passed. External :0 was unreachable before GLX testing. |
| 7–10 | Eight serial draws passed. Alpha 8 sampled transparent zero at the first pixel. The isolated RGBA8 descriptor change from 56 to 42 passed 64×64 and then 256×256 sampling. The larger source used sixteen 64×64 draws. |
| 11 and 11.1 | Alpha 11 stopped with checker exit 65 after four correct poses. The fresh 11.1 run accepted info, buffers, cube and window. Four 64×64 D24 poses matched 16,384 pixels. CPU replay of four saved poses matched 13,271,040 pixels each in XGetImage and X4FB. |

Preserve [the Lab baseline](https://github.com/Floppa-is-cool/RadeonSI-x540-Linux/tree/b6310cb5fc7ec081c55719e0b18cb0b651e07640) and [full findings](../FINDINGS.md). Neither the setup IP submission nor the small clear workaround confirms general compute correctness. Skip repeat Lab runs unless investigating a regression.

## What changed for Linux X11

[Patch 0010](0010-x11.patch) adds an opt-in XImage path over direct RadeonSI and extends the experimental resource handling. X11 receives CPU copies. [The live check](live.c) requires four changing 64×64 EGL swaps, exact XGetImage and X4FB pixels, and an advancing sequence stable across each comparison. The FE controller separately checks GLX before Gala. The [build notes](README.md) cover the exact archive and prerequisites. Keep isolated libraries and licenses. No DRI3, zero-copy or physical scanout claim follows from these checks.

The original QEMU host control used llvmpipe to exercise the verifier and transport. A separate local draft called Alpha 12 exercised an EGL/GBM cube with explicit XPutImage copies, a grid and a persistent producer. It passed host controls only. It is outside this branch and must never be substituted for the FE-pinned XImage archive.

## Current stop and next decision

The owner's **FE alpha 1** trial reached eligibility and failed at `amdgpu_get_auth` before BO allocation. It did not reach desktop shader, EGL swap, GLX or Gala validation. Missing sysfs metadata can cause libdrm to misclassify the render fd. **FE alpha 2** exposes the verified renderD128 sysfs directory read-only inside the guest and checks classification before the copy. The device result is pending.

1. Keep enforcing mode. The inherited FE takeover requests permissive SELinux, so defer takeover under the current security constraint. Never flash, replace system libraries, expose the full device tree or retry a hang.
2. In an authorized enforcing environment, require the pinned manifest, eligibility and `OE_GPU libdrm 226:128 node_type=2 expected=2`. Stop on missing metadata, wrong identity or failed initialization. Keep the first error privately. Avoid changing the shader or allocation path based on a pre-allocation failure.
3. Only on success proceed in order through guarded copy, 4,096 offscreen draw pixels, 16,384 live pixels per transport check, native GLX shader/window verification and the desktop. Treat partial display separately using [FE's frame audit](https://github.com/Floppa-is-cool/OneLinux-FE/blob/native18-radeonsi/native18/gpu/GRID.md).
4. Keep compute clear, packed invocation IDs, blending, stencil, larger destinations and sustained loads separate. Measure real applications, recovery and thermals after correctness.

## Offline recheck

The five [outer hashes](SHA256SUMS) and every entry of the unpacked manifest verified. The inner manifest SHA-256 matched FE's pin `d920216674c3c110ea146e06f37bb9c4d8967519bb04fe319cb700b71669b020`. The FE simulated gate tests passed. The packaged ARM64 libdrm classified the PRoot fixture as −1 without metadata and 2 with metadata. This fixture uses /dev/null and exercises no SGPU operations. No fresh hardware result or new release is claimed.
