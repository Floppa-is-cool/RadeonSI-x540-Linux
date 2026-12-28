# Samsung Xclipse 540 native RadeonSI candidate exp1

**Status — built and host-tested. Physical acceleration remains unverified on both SM-A566 and SM-X520.** The build host has no /dev/dri. No successful Linux screen creation, shader execution, GPU memory coherency, synchronization or presentation on either target is claimed.

The ARM64 GNU/Linux package contains Mesa 26.1.0, RadeonSI, ACO, the direct AMDGPU winsys, EGL, GBM, desktop GL with DRI GLX, GLES1/2 libraries and X11 and Wayland platform support. It has no Vulkan driver, Zink, VirGL, LLVM software rasterizer or softpipe. GLVND is disabled. Libraries and runtime dependencies stay under one prefix. No kernel changes, Android libraries, VM, host service or vendor driver replacement are used.

## Disposable chroot test

A chroot shares the Android kernel. A GPU fault can freeze or reset the whole tablet even in a disposable filesystem. Save other work. Start with info, then buffers. Rendering is experimental. Stop at any failure or unexpected instability. A userspace timeout cannot recover a wedged kernel.

Use a real ARM64 Debian 13 chroot with glibc 2.41, GNU coreutils, shell, /proc, /sys and the existing accessible render node. Keep Android security policy and device modes intact. Do not mount over vendor paths. Use a shell with existing access and run the tests unprivileged where possible. If the device is unavailable or denied, record that failure. No X server is required for the first three stages.

Verify downloads with the separate SHA256SUMS in their download directory. Extract into an empty working directory inside the chroot. The installer refuses an existing destination. No installation is required to run directly from the extracted x540 directory.

```sh
sha256sum --ignore-missing -c SHA256SUMS
tar -xJf x540-arm64.tar.xz
./install /opt/x540
export X540_MODEL=SM-X520
export X540_NODE=/dev/dri/renderD128
timeout -k 5s 30s /opt/x540/run info >info.log 2>&1
cat info.log
```

Use SM-A566 for the phone and select its actual node. X540_MODEL is an operator declaration, not automatic SoC detection. Preserve exact model suffix, firmware build, kernel version, page size and each exit code. Run each next command separately after checking the preceding result.

```sh
timeout -k 5s 30s /opt/x540/run buffers >buffers.log 2>&1
timeout -k 5s 45s /opt/x540/run offscreen >offscreen.log 2>&1
timeout -k 5s 45s /opt/x540/run x11 >x11.log 2>&1
```

X11 needs an existing accessible DISPLAY and Xauthority as appropriate, direct GLX, DRI3/Present and a compatible server-side DRM fd. The server chooses that fd independently of X540_NODE. A remote or Android X server lacking DRI3 may fail even when offscreen rendering works. Keep the 64×64 window unobscured. XGetImage verifies server-visible pixels, not physical scanout. Wayland was compiled, with no compositor test.

After successful probes, `/opt/x540/run app PROGRAM ARG...` runs a compatible dynamically linked desktop GL application with private library and driver paths. The wrapper affects only that process tree. Applications bundling their own loader may bypass it. Remove from the extraction directory with `./remove /opt/x540` after closing clients. An alternate absolute directory ending in /x540 works for the wrapper. pkg-config files use /opt/x540. The scripts do not run ldconfig or change system profiles.

## Interpreting failure

| Stage | What to keep |
|---|---|
| info | Open errno and DRM name/version, DEV_INFO identity and CU masks, IP versions and ring masks, both heap query results, ACCEL_WORKING, READ_MMR_REG 0x263e, syncobj cap, libdrm initialization and ME/MEC/PFP queries. SDMA may have zero rings. |
| buffers | First failing API and errno. Tests binary syncobj signal/wait, AMDGPU context, GTT BO, VA allocation, libdrm map/unmap, Mesa-sized VA map, CPU mmap, PRIME export and import on a second DRM file, bidirectional byte comparison and teardown. No shader submission in this stage. |
| offscreen | GBM device, EGL initialization, desktop GL 3.3 core surfaceless context, renderer, GLSL link diagnostics, GL fence or first failed RGBA pixel. The shader draws a red/green split over a blue clear in a 64×64 RGBA8 FBO. All 4,096 pixels must match. |
| x11 | Direct GLX context, matching renderer and back buffer, swap and XGetImage samples on the two halves. Diagnose server transport separately. |

The expected renderer starts with `Samsung Xclipse 540 (experimental) (radeonsi, rembrandt, ACO, DRM 3.49`. That string is assigned by this build and alone cannot prove acceleration. Check the kernel identity, successful submissions, fence completion and pixels. For an unexplained failure, if strace is already permitted, capture `strace -f -yy -e trace=openat,ioctl,mmap,poll -o trace.log /opt/x540/run offscreen` for that stage. Enable EGL_LOG_LEVEL=debug and LIBGL_DEBUG=verbose if useful. Keep the first causal failure, including request number and errno. Some optional IP, video and MAX_IBS queries can legitimately return EINVAL. GEM_VA, CTX and CS failures are also logged in the patched DRM path. A timeout after CS success does not identify a specific bad instruction. Do not repeat a device hang just to collect logs.

## Source and ABI findings

* [OneiOS A56 notes](https://github.com/akshaynexus/OneiOS/blob/663d8539c8da5ab307489a5d1e69324bf86ccffe/docs/a56-gpu.md), [0007](https://github.com/akshaynexus/OneiOS/blob/663d8539c8da5ab307489a5d1e69324bf86ccffe/userland/metal-amd/patches/mesa/0007-amdgpu-xclipse540.patch) and [issue 98](https://github.com/akshaynexus/OneiOS/issues/98) supplied the observed family 147, 0x73a0, DRM 3.49, external rev 0, GB_ADDR_CONFIG 0x142 and no SDMA. The v0.1.55 user comment reports a Rembrandt RadeonSI screen in the native-context bridge. The document's hypothetical Phoenix logs and simulated 11.x tests do not establish the direct IP version. No Darwin, Metal, XNU or virtio code was ported.
* [A56 kernel source mirror](https://github.com/313hy05u53r3551/android_kernel_samsung_a56x/tree/67c736450982a6ddef7495f06b20a12884d2c282/exynos/external-modules/sgpu) is a source comparison, not a dump of either installed kernel. See include/drm/sgpu_drm.h, include/asic_reg/gc/gc_10_4_0_offset_m2.h and sgpu/{amdgpu_drv,amdgpu_kms,amdgpu_gem,amdgpu_cs,gfx_v10_0}.c. The driver reports amdgpu 3.49, 0x73a0, exposes syncobj and timeline capabilities, and derives HW_IP_INFO from a 10.0 block. The chip generation function selects 2 for S5E8855. The probe checks the actual response separately on each device.
* [JimVulkan unified](https://github.com/JimVulkan/mesa-unified-drivers/tree/a5010bb447ae34e697cb917c2d387272063e9fd8) provides RadeonSI work for 530/920. [RADV Xclipse](https://github.com/JimVulkan/radv-xclipse/tree/1fb017bd6fd0509b82f08463b89b53d05409b35f) lists ARIEL with no 540 hardware test. Its ac_gpu_info.c distinguishes 0x0230xxxx from the 940's 0x0260xxxx. We admit the ARIEL pattern or legacy zero revision with the other gates. The latter is ambiguous, hence explicit model selection. Unknown revisions, 11.x reports, missing topology, empty GTT and non-coherent DMA stop the experiment. No placeholder CU topology is invented.
* The isolated build uses the GFX10.3 Rembrandt screen and AddrLib profile with AddrLib revision 1. This is a layout hypothesis. ACO uses the GFX11 shader ISA with VOPD and delay ALU disabled. The third patch imports JimVulkan's MIT kernel-derived register map and 530 context defaults and adapts tracked runs, preamble, viewport, color/depth writes, primitive type, PS exports and shader prefetch. It disables register shadowing, CLEAR_STATE, FMASK, DCC and NGG culling. No perfmon power workaround or clock changes. The register destinations agree with M2, but defaults, field encodings, shader and texture behavior, untracked register runs and cache handling remain hardware risks. This is a dedicated candidate, unsuitable for other GPUs. The full RADV pipeline is absent.
* SGPU rejects GEM_CREATE without GTT and rejects DISCARDABLE. MEMORY reports a real GTT heap, VRAM_GTT returns zeros. The candidate uses unified memory, explicit BO lists and GTT placement. It retains required firmware queries since this source implements them. A missing firmware operation or MEMORY is a reported incompatibility. Bit 0x8 means non-coherent DMA on this kernel and conformant truncation on desktop. CS chunk 0x0a is HTILE tracking on SGPU and shadowing on desktop. The candidate avoids that shadow path.
* ARM64 header comparison with libdrm 2.4.124 and Mesa 26.1.0 found matching sampled DEV_INFO offsets through tcc_disabled_mask. The struct lengths are 0x170, 0x1b8 and 0x1c0 respectively. SGPU copies the smaller length, and Mesa zero-initializes the destination. GEM_VA is 40 bytes in SGPU and libdrm, 64 in Mesa with appended sync fields. The probe exercises the short and extended requests including Mesa's read/write direction. No ABI truncation shim was added without a demonstrated rejection.

## Verification record

* Cross-built and stripped on Debian 13 amd64 with GCC 14.2, Meson 1.10.1 and Ninja 1.13.2. Applied all patches without fuzz to a fresh release extraction and compared with the built tree. Build scripts pin versions in packages.lock and requirements.txt. The consolidated script was assembled from the executed steps. A second full clean build and bit-for-bit reproducibility were not tested.
* QEMU user-mode ARM64 tests link the actual Mesa objects with synthetic device queries. Legacy zero and ARIEL revisions pass, 13 negative cases reject. AddrLib returns 65,536-byte maximum alignment. PM4 tests verify selected emitted register offsets and build context defaults without submission. All 337 moved context, 13 shader and 2 UCONFIG destinations agree by name with the M2 header, plus the separate VGT_GS_OUT_PRIM_TYPE move. This checks addresses only.
* The ARM64 loader resolved both probes, GL, EGL, GLES, GBM, Gallium, DRI and GBM modules against private dependencies and system glibc. Missing-node, invalid-device and absent-display checks failed as expected. Install, collision refusal, checksums and removal passed.
* Separate x86-64 control using system llvmpipe passed GLSL, fence, FBO and Xvfb GLX pixel tests. Its renderer failed the native predicate as required. No software control binary ships in the ARM64 package. See evidence/ in the source kit.

The next decisive evidence is the first failing stage or completed hardware logs for each model. There is no identified physical failure yet.
