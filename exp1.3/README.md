# ARIEL exp1.3 • Alpha 4 linear readback diagnostic

The SM-X520 Alpha 3 log (X520XXUBDZJA, 6.6.127, 28 December 2026) confirms ACCEL_WORKING=1, ME/MEC/PFP 0x12/9/1f, 32/32 IB alignment, GTT USWC 0x4 then 0x5 on the PRIME alias, and a successful 4-byte GFX COPY_DATA submission with fence and guarded readback 0xa53719ce. GBM, EGL, desktop GL context, FBO and shader link succeeded. GL_CONDITION_SATISFIED (0x911c) and GL_NO_ERROR preceded a transparent zero at (0,0) instead of opaque red. This was the first mismatch. No later pixels were reported. No GPU hang was reported. Neither X11 nor Gala participated.

Alpha 4 retains exp1.2 BO and command policy. For offscreen and worker tests only, AMD_DEBUG=notiling requests linear color surfaces. Patch 0006 disables Mesa blit/compute transfer preferences under this flag and skips the driver's WC staging copy only on small linear, ordinary 64x64 32-bit 2D color reads. It retains winsys synchronization, orders the CPU read and logs actual mapping, stride and CB0 state. The aim is isolation, not performance. No cached mapping, tiling override on the desktop, or new capability claim.

Check the texture upload pattern, then opaque blue clear of a separate RGBA8 renderbuffer, then the original shader pattern. Each requires a separate GL fence and exact readback. A failure stops the sequence. A sentinel count can suggest unwritten destination bytes. A failed upload implicates the upload/map/read path. A failed clear after a good upload narrows investigation to render target state, internal clear work, visibility or renderbuffer mapping. A blue draw result indicates retained clear pixels. A complete pass only validates this linear diagnostic with extra synchronization. It cannot distinguish tiling from staging or timing alone. Do not select this build for Pantheon. Continue with single-variable experiments before making driver policy permanent.

## Inherited exp1.2 notes

