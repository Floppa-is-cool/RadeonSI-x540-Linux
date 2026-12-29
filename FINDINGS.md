# Xclipse 540 on Linux • SM-X520 hardware findings through Alpha 11.1

**December 29, 2026 • Alpha 11.1** — The owner’s fresh SM-X520 run passed all four stages with exit 0 and accepted evidence. Native D24 rendering matched 16,384 pixels. Private Xvfb readback and X4FB each matched 13,271,040 pixels across four saved poses.

**December 29, 2026 • Alpha 11** — The owner’s SM-X520 completed four native depth-tested poses. The application stopped on an evidence-checking error before X11. [Alpha 11.1](releases/x540-lab-alpha11-1/) preserves that verdict and adds a one-time check of the saved output.

**The SM-X520 owner confirmed native RadeonSI sampled all 65,536 texels of a 256×256 RGBA8 upload correctly.** The December 28, 2026 Alpha 10 log follows the first successful 64×64 fetch in Alpha 9.

[Alpha 10 source](https://github.com/Floppa-is-cool/RadeonSI-x540-Linux/tree/5a80da37da9de8e84c3b5fdf73e8616c27f2dafe) · [Alpha 10 archives](releases/x540-lab-alpha10/) · [Larger upload patch](exp1.6/0009-256-image.patch)

[Alpha 9 source and probe](https://github.com/Floppa-is-cool/RadeonSI-x540-Linux/tree/14f57b82ab3f29f11248ba98877718ce254f29fd) · [Driver patch](exp1.5/0008-image-format.patch) · [APK, standalone driver and hashes](releases/x540-lab-alpha9/) · [Origins and licenses](X540-Lab/SOURCES.md)

## Device and operating conditions

The hardware evidence comes from owner-supplied SM-X520 results. The build host did not access the tablet. The measurements below summarize the results without distributing the original logs. Older release notes describe what was known at build time. This report incorporates the subsequent tablet runs.

| Field | Observation |
|---|---|
| Device | Exynos 1580 / s5e8855, Android 17 X520XXUBDZJA, 6.6.127 Android kernel, ARM64, SELinux enforcing |
| Linux environment | Disposable Ubuntu Base chroot on the running kernel, temporary root, private mounts, native glibc Mesa 26.1.0, GBM/EGL desktop GL with ACO |
| DRM | renderD128 uses sgpu and reports amdgpu 3.49.0. renderD129 belongs to exynos-drm. |
| Identity | Family 147, device 0x73a0, chip and external revisions both 0x02300100, flags 0xc, GB_ADDR_CONFIG 0x142, ACCEL_WORKING 1 |
| Topology | 1 SE, 1 SA, CU mask 0xf, 1 RB, 1 TCC. GFX and compute report 10.0, ring masks 0xf and 0x7, IB alignments 32/32. No SDMA ring reported. |
| Memory | Dedicated VRAM zero. Legacy VRAM_GTT returned both sizes zero. INFO_MEMORY returned GTT total 7,533,277,184 bytes, usable 7,531,012,096, max allocation 5,648,259,072 on this run. |
| Sharing and synchronization | Non-I/O-coherent bit 0x8 present. GTT USWC domain 0x2 and flags 0x4 on original BO, 0x5 on PRIME import. Syncobj create, signal, wait and destroy passed. Timeline capability advertised. No general timeline workload verified. |
| Firmware queries | Types 4, 8 and 5 returned 0x12, 0x9 and 0x1f respectively. |

## Hardware progression

| X540 Lab | Result and boundary |
|---|---|
| [1–2](releases/x540-lab-alpha2/) | The initial proc mount issue was corrected with an explicit read-only bind helper. Alpha 2 reached DRM queries and stopped at the eligibility check including the non-coherent flag, before buffer allocation. |
| [3](exp1.3/) | The USWC path passed the guarded 4-byte GFX COPY_DATA. Native context and shader link worked. The first draw pixel was transparent zero instead of opaque red despite fence completion. |
| [4](exp1.4/) | Linear upload passed. The separate opaque blue clear failed all 4,096 pixels, including 4,088 transparent zeroes. The shader draw did not run. Compute clear remained suspect. |
| [5](bridge/) | A narrowly scoped graphics blitter clear for the small linear attachment enabled correct upload, clear, red/green draw and joined-worker UBO checks. Each image matched all 4,096 pixels. |
| [6](repeat/) | The same exp1.4 driver passed the small checks again. Private Xvfb XGetImage and X4FB each matched 3,317,760 pixels at 2304×1440, 32 bpp, stride 9,216. This was a static CPU copy. External X11 failed to connect to :0 with exit 78 before any DRI3 or GLX test. |
| [7](releases/x540-lab-alpha7/) | Eight serial worker updates and draws passed all 32,768 pixels with per-frame fences and direct readback. Queue depth and sustained loads remain untested. |
| [8](releases/x540-lab-alpha8/) | Native sampler compiled and linked. The first 64×64 sample returned (0,0,0,0) at (0,0) instead of (0,0,0,255). Exit 1. The remaining 4,095 pixels were unreported. Neither 256×256 case ran. |
| [9](releases/x540-lab-alpha9/) | The isolated format change passed the 64×64 case with all bytes correct. Device info, buffers and texture each exited zero with evidence accepted. |
| [10](scale/) | Format 42 confirmed at 256×256. All 16 sampled regions passed the GPU fence and exact pixel test. The destination remained 64×64. |
| [11](scene/) | Four 64×64 D24 occlusion poses matched exactly. An unexpected setup submission caused the checker to return 65. X11 stayed locked. |

## Alpha 11.1 device evidence

The owner cleaned up the previous session and started fresh. This exercised the corrected checker in normal use. In-place recovery of an old capture remains host-tested only.

| Stage | Owner-reported result |
|---|---|
| Info | Zero eligibility failures, SM-X520 X520XXUBDZJA, enforcing |
| Buffers | USWC allocation and PRIME sharing, guarded graphics copy and completed fence with 0xa53719ce |
| Cube | Xclipse 540 RadeonSI/ACO, 24-bit depth, one IP 1 setup submit followed by four distinct IP 0 submissions and satisfied fences, 4 × 4,096 correct RGBA pixels |
| Window | Private Xvfb, 65,536 bytes of source captures, 2304×1440, depth 24, 32 bpp, stride 9,216. Each XGetImage and X4FB check matched every pixel on all four poses. Android received four preview messages. |

Only the 64×64 target was rendered by RadeonSI. The client expanded it on the CPU and added margins. Each pose used a new converter and fresh output. The private server used display number 0. That does not resolve the older connection failure to a different external server with the same number. There was no GLX or DRI3 test. The preview messages establish receipt, leaving Android display correctness, live buffer reuse and the reported desktop blackout unresolved.

## Alpha 11 device evidence

The owner reported successful eligibility, buffer sharing and fenced COPY_DATA readback of `0xa53719ce`. The exp1.6 EGL/GBM context reported Samsung Xclipse 540, RadeonSI, ACO and Mesa 26.1.0. D24 attachment size was 24 bits. Each pose showed one successful graphics submission, a satisfied fence (`0x911c`), linear RGBA8 readback with stride 256 and 4,096 matching pixels. This verifies occlusion through color output for these four poses. It does not measure raw depth values, stencil or sustained 3D workloads.

During framebuffer creation the log showed `ARIEL submit ip=1 bos=6 result=0`. The AMDGPU UAPI names IP 1 COMPUTE and IP 0 GFX. The log shows submission success only. Its exact command and independent compute correctness remain unknown. The application initializes its background with a graphics draw. The older compute-clear problem remains open.

Alpha 11's checker expected every submission within a graphics frame and rejected the setup line after the probe finished. Its exit 65 and evidence=false remain part of the record. [Alpha 11.1](scene/) recognizes that single event only between framebuffer setup and the depth-size report. A saved-session recheck must find that event and verify the four independent GFX submissions, fences, maps and captures. The subsequent fresh Alpha 11.1 run is recorded above. No raw tablet logs are published.

## Alpha 10 device evidence

The owner-reported info, buffers and texture stages each returned zero with accepted evidence. COPY_DATA again returned 0xa53719ce with intact guards. The native RadeonSI/ACO renderer reported Mesa 26.1.0, OpenGL 4.6 Core. The GLSL 330 sampler linked and the upload fence returned 0x911a. The driver logged 256×256 RGBA8, original format 56, selected format 42, levels 1 and last 0.

Each of the sixteen row-major regions had a successful IP 0 submission, a sample fence result of 0x911c and a direct linear RGBA8 map at stride 256 with no staging. The first draw used seven BOs and the other fifteen used six each. All 4,096 pixels in each region matched, including alpha. No region reported zero pixels, retained sentinels or alpha-only errors. This verifies the sampled upload at LOD 0 with one target reused serially. A 256×256 render target, arbitrary sizes, filtering and mip chains remain separate questions.

## What changed between Alpha 8 and Alpha 9

The pinned Mesa tables encode RGBA8 UNORM as 56 in GFX10 and 42 in GFX11. Code 56 in the GFX11 table represents a different signed integer format. JimVulkan's [other Xclipse work](https://github.com/JimVulkan/radeonsi-xclipse/blob/de14709fcdbb948d0fd302f075e1dc919122e4ac/src/amd/common/ac_descriptors.c) separates descriptor generation from the command processor profile. Patch 0008 uses the GFX11 format lookup for this single-sample RGBA8 size. The GFX10.3 profile, RESOURCE_LEVEL and mip fields, ACO path, memory policy, shader and GL ordering were retained. The [ARM64 control](exp1.5/descriptor.c) compared eight descriptor words before GPU address fixups.

| Observation | Alpha 8 | Alpha 9 |
|---|---|---|
| Source | 64×64 RGBA8, nearest, integer texelFetch at LOD 0 | Same |
| Image format | 56 inferred from the source table. No format marker in that build. | 42 observed, original selection 56, one allocated level, last level 0 |
| Upload and sample fence | 0x911a and 0x911c | 0x911a and 0x911c |
| GFX submission | IP 0, 6 BOs, result 0 | IP 0, 6 BOs, result 0 |
| Destination and map | Linear, DCC off, direct RGBA8, stride 256 | Same |
| Pixel check | First pixel failed | 4,096 opaque pixels, zero mismatches, zero transparent black, zero 0xa5 sentinels, zero alpha-only errors |

Alpha 9 also passed the guarded copy fence and readback of 0xa53719ce. The renderer identified Samsung Xclipse 540 with RadeonSI, Rembrandt and ACO, reporting OpenGL 4.6 Core Mesa 26.1.0. Missing optional drirc and amdgpu.ids files and unused EGL format diagnostics occurred on successful runs.

The evidence supports format 42 for this workload. It does not establish a universal GFX11 descriptor layout, official GL conformance, or cache correctness under load. Rembrandt is a compatibility profile. The reported IP version does not determine every block's ISA or register layout. The [SGPU comparison and memory rationale](exp1.2/) explain the strict device gates. The Galaxy A56 needs independent firmware and hardware evidence.

## Next experiments and OneLinux-FE

1. Test a bounded EGL application on a local X11 display with one persistent native18 frame producer. Keep render-to-texture, blending, stencil and sustained workloads independent. Preserve exp1.4 and exp1.5 as reference builds.
2. Keep the [compute-clear investigation](exp1.4/) separate. Test packed invocation IDs and image descriptor behavior independently. The successful fragment sampler cannot resolve either compute question.
3. Diagnose local X socket availability and authorization before DRI3/GLX. Compare guest XWD, X4FB and Android output on a static pattern with the [OneLinux-FE frame audit](https://github.com/Floppa-is-cool/OneLinux-FE/blob/baf3c2e10f2a80093b9d0c04f2e875f021161669/native18/gpu/GRID.md). Determine the first divergent layer before attributing black regions or cursor-only output to the GPU. Check Gala logs independently.
4. Test real applications and presentation before changing desktop selection. Keep the native backend opt-in, preserve existing recovery and fallbacks, and measure performance and temperature only after correctness. No production app change or performance claim follows from these results.

Stop at the first failure or hang. Save evidence without rerunning the failed operation. Preserve enforcing mode, stock libraries and Android partitions.
