# ARIEL exp1.4 • isolate graphics from compute clears

On SM-X520 X520XXUBDZJA, Alpha 4 repeated the successful GFX COPY_DATA result. The upload pattern passed all 4096 pixels on linear RGBA8 at 256 bytes per row without staging. The separate renderbuffer clear completed (0x911c) with GL_NO_ERROR but all 4096 pixels differed, 4088 were transparent zero, none blue, none retained the CPU sentinel. The other eight values are unknown. Shader linking passed. The application draw never ran. No CB0 line was recorded. No crash was reported. This evidence does not establish that the upload used GPU execution or that all renderbuffer reads are correct.

Mesa 26.1 si_clear.c skips tiled fast clear on linear surfaces. gfx6_clear then calls si_fb_clear_via_compute, which normally selects compute when a linear target is taller than one row. The helper can decline. Missing CB0 output is consistent with compute, though Alpha 4 lacked explicit path logging.

Patch 0007 bypasses that helper for the lab's single linear 64x64 single-sample color attachment under AMD_DEBUG=notiling. The ordinary util_blitter_clear graphics path performs the clear. It adds diagnostics for the path, target mask, reduced barrier flags and kernel submissions. CB0 state and map logging remain from 0006. These report driver decisions, not hardware completion. The upload, separate renderbuffer, GL clear call, shaders, fences, full pixel checks, BO policy and ordering remain unchanged. No CPU fill or second submission on failure. No change to desktop defaults. Only offscreen and worker request notiling.

If clear and draw pass, the regular compute route remains suspect. Do not infer the specific cause. JimVulkan RADV v1.9.5 src/amd/common/ac_gpu_info.c sets gfx11_shader_core on Xclipse and uses it for packed local invocation IDs and descriptor generation. Our ACO emits GFX11 instructions while si_shader_args.c consumes compiler_info.local_invocation_ids_packed from GFX10.3, which is false. Next isolate workgroup indexing with a bounded 2D compute test and separately compare image descriptors. If the graphics clear fails, inspect CB0, target mask, barriers, kernel submissions and actual pixels. Compare M2 register encoding and visibility before further shader changes. Do not retry hangs.

## Earlier hardware results

