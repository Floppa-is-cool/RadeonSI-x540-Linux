# X540 Lab Alpha 8 test report

[Download and checksums](../releases/x540-lab-alpha8/) · [Tablet and build instructions](../X540-Lab/README.md)

## Physical results through Alpha 7

The owner-provided SM-X520 transcript shows SELinux enforcing on X520XXUBDZJA, SGPU renderD128, DRM 3.49 and strict eligibility with zero failures. The exported and imported BO both retained the required USWC flag. The guarded graphics COPY_DATA fence completed with 0xa53719ce. The buffer stage exited successfully.

The native RadeonSI ACO context reported Mesa 26.1.0, OpenGL 4.6 Core. The initial upload and opaque blue graphics clear each matched 4,096 pixels. Frames 0 through 7 each had a successful graphics submission, a completed GL fence (0x911c), direct linear readback at stride 256 without staging and zero mismatches. All 32,768 draw pixels matched. The frames stage and root client exited successfully with evidence accepted. The missing optional configuration and device-name files did not prevent this run. The same applies to the EGL debug messages about unused display formats. Keep those diagnostics when investigating future window surfaces.

This verifies serial reuse of GL objects with a worker, a join, a fence and a full read after each frame. Physical memory reuse, queue depth, sustained stability, display presentation, arbitrary compute and conformance remain open. No private device transcript is distributed.

## New probe

In the exp1.4 sources, patch 0006 restricts the explicit synchronized direct read path to 64×64 textures. Patch 0007 restricts the graphics-clear override to the same size. This experiment uses the existing 64×64 RGBA8 readback surface. The two new stages run in separate processes with their own EGL contexts. Each requires the native renderer, the verified isolated libraries, AMD_DEBUG=notiling and a fresh eligibility check.

1. Texture sampling uploads a coordinate pattern to a 64×64 RGBA8 texture, then to a 256×256 texture. A GLSL 330 fragment shader fetches integer texel coordinates with texelFetch. The first size is a control for the previously untested sampler. The second uses sixteen 64×64 blocks to cover all 65,536 texels. The expected channels are x, y, x XOR y and opaque alpha.
2. Render to texture writes a distinct pattern with inverted red into a 256×256 RGBA8 color attachment using a full-screen triangle. No glClear is issued. A fence separates the producer from the sampler. The shader then reads the entire result through the same sixteen-block test. A pass establishes a render-to-texture round trip. It cannot independently establish the external memory layout or a fast bulk readback path.

The probe waits once per fence for up to five seconds, checks GL errors and stops on the first wrong pixel with the image, block number, coordinates and actual and expected bytes. The stage budget is 45 seconds. A separate transcript check after process exit rejects incomplete sequences, missing submissions, staging, wrong pitch or failed fences. A successful process with missing evidence is rejected with code 65. The block index is a test coordinate, unrelated to hardware tiling.

## Offline evidence

The Alpha 8 APK matches Alpha 7 for the Ubuntu archive and all 167 compared driver and helper entries, including contents, modes and link targets. The exp1.4 manifest SHA-256 is 2a0d259b2a128963dfc41de66dc8e4063a302cf9d3d74ff7f3558bf76ad16b89. The new validation payload SHA-256 is e64076ca2a726c132dcf4fd61e5527b3a4e7ba2642f95999cc47b265809c7973.

The host-only control exercised the two shader paths with llvmpipe, verified the native predicate rejects it and detected injected wrong blocks, final-pixel corruption and timeout. This control is excluded from the APK. Under ARM64 QEMU user mode, the Ubuntu glibc 2.39 loader resolved the probe and driver, the probe refused an invalid device and the transcript checker rejected missing blocks. Simulated root and JVM tests covered stage order, recovery, timeout and failure lockout. See [test output](../releases/x540-lab-alpha8/host-tests.txt).

**Alpha 8 hardware results are pending.** If the small texture fails, isolate sampler state and image descriptors before testing larger draws. If only the larger upload fails, examine addressing and pitch. If sampling passes but rendering fails, inspect color target state and write-to-sample visibility. Keep compute, depth/stencil, blending, sustained tests and desktop presentation separate. The Alpha 6 static CPU copy does not establish DRI3 or GLX support.

New code uses the MIT terms in [LICENSE](../X540-Lab/LICENSE). See [SOURCES.md](../X540-Lab/SOURCES.md) for inherited Mesa, AMD, JimVulkan, OneiOS research, Samsung source comparisons and runtime credits. The original source, patches and notices remain in exp1.1 through exp1.4 and in the embedded Ubuntu and driver trees.
