# X540 Lab Alpha 9 • one image format experiment

[Artifacts and checksums](../releases/x540-lab-alpha9/) · [Tablet guide](../X540-Lab/README.md) · [Driver change](../exp1.5/0008-image-format.patch)

## What the tablet established

The SM-X520 owner reported the following results on X520XXUBDZJA with SELinux enforcing and renderD128. No raw tablet logs are included.

| Build | Hardware evidence | Limit |
|---|---|---|
| Alpha 5/6, exp1.4 | Guarded graphics copy, small direct uploads, graphics clear, shader pixels and worker passed. Alpha 6 also passed static private Xvfb and X4FB copies. | External display :0 connection failed before GLX. Compute clear remains unresolved. |
| Alpha 7, exp1.4 | Eight fenced serial draws with changing worker data matched all 32,768 pixels. | No direct validation of sampled textures or sustained load. |
| Alpha 8, exp1.4 | Eligibility and buffers passed. Native Samsung Xclipse 540 RadeonSI/ACO Mesa 26.1.0 linked GLSL 330. Upload fence 0x911a, graphics submission ip=0 result=0, sample fence 0x911c. CB0 linear, DCC off. Direct 64×64 RGBA8 readback at stride 256. | First comparison at (0,0) returned (0,0,0,0), expected (0,0,0,255). Exit 1. Both 256×256 tests were skipped. |
| Alpha 9, exp1.5 | Awaiting tablet evidence. | Offscreen 64×64 only. No desktop change. |

The Alpha 8 probe stopped at its first mismatch. The other 4,095 pixels are unknown. The fence establishes completion. It cannot establish that the sampler read the intended bytes, that the shader wrote the expected value or that CPU visibility was correct. The missing optional configuration files also appeared on successful runs. The EGL cleanup message followed the failure.

## Why this field

In Mesa 26.1.0, src/amd/common/ac_descriptors.c obtains image FORMAT from the GFX10.3 profile. In src/amd/registers/gfx10-rsrc.json RGBA8 UNORM is 56. In gfx11-rsrc.json RGBA8 UNORM is 42 and 56 means 16_16_16_16_SINT. JimVulkan's [other Xclipse profiles](https://github.com/JimVulkan/radeonsi-xclipse/blob/de14709fcdbb948d0fd302f075e1dc919122e4ac/src/amd/common/ac_gpu_info.c) can select a separate GFX11 [descriptor generation](https://github.com/JimVulkan/radeonsi-xclipse/blob/de14709fcdbb948d0fd302f075e1dc919122e4ac/src/amd/common/ac_descriptors.c). The same interpretation on ARIEL remains a hypothesis. The reported IP version and the shader ISA alone cannot settle it.

Patch 0008 switches only the image format lookup for 64×64 single-sample PIPE_FORMAT_R8G8B8A8_UNORM on the gated MGFX device. This also applies to other matching image views in this private build. Nobody should deploy this size-specific experiment as a desktop driver. The existing GFX10.3 RESOURCE_LEVEL and mip/LOD fields, Rembrandt layout, PM4, ACO GFX11 code generation, GTT USWC policy, AMD_DEBUG=notiling and workaround for small graphics clears remain unchanged.

Alpha 9 repeats the Alpha 8 small case with the same input bytes, nearest filter, origin, texelFetch shader, renderbuffer, GL calls and fence order. No pre-clear, extra source read, second draw or larger stage is added. Every texel must equal (x,y,x XOR y,255). After the single readback, CPU analysis counts mismatches, all-zero values, unchanged 0xa5 bytes in all channels, opaque pixels and alpha-only errors. A mismatch terminates the probe with the first differing coordinate. A timeout ends the stage without another wait. The transcript gate requires native renderer, descriptor marker, graphics submission, both fences, direct map, exact statistics and completion. A missing marker or invalid evidence after process success causes exit 65.

## Offline verification

The ARM64 descriptor test links real Mesa objects and compares all eight words against the original selection path using synthetic inputs. It checks the 56 to 42 change for 64×64 with one and seven allocated levels. It checks no change for a different PCI ID, R8, four samples and 256×256. This covers descriptor construction before address fixups. It cannot verify final hardware state.

The host-only software control is excluded from the APK. It checks the reference pixels and injected first-pixel alpha loss, final-pixel error, all-zero image and timeout. ARM64 user-mode checks cover the ABI, synthetic identity, driver loading, invalid devices and transcript parsing. JVM and shell fixtures cover root guards, interrupted stages, failure lockout and scoped removal. See [offline output](../releases/x540-lab-alpha9/host-tests.txt).

## Decision after a single run

- With full evidence and exact pixels, retain the result as support for this narrow format choice. Validate a larger upload in a separate build before render-to-texture.
- On a pixel error, collect the first failure and aggregate statistics. Check the actual descriptor marker and mip range first. Consider a separate control for source contents and fragment writes, then isolate RESOURCE_LEVEL, mip layout or visibility individually. No automatic alternate path runs.
- On missing evidence, stop and investigate the last completed operation. On timeout or system instability, do not repeat the submission.

Depth/stencil, blending, compute indexing and clears, sustained rendering, DRI3/GLX and OneLinux-FE presentation remain separate milestones. See [licenses and credits](../X540-Lab/SOURCES.md). New code is MIT licensed.
