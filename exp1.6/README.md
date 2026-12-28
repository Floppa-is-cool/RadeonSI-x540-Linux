# ARIEL exp1.6 • larger sampled image

On SM-X520, Alpha 9 confirmed the format 42 descriptor, a completed GFX fence and all 4,096 expected texels at 64×64. Patch 0009 extends the same image format selection to a 256×256 single-sample RGBA8 view on the gated device. The texture probe reads 16 regions on one 64×64 renderbuffer. This experiment changes neither the graphics clear workaround nor the direct readback limit. Keep exp1.5 as the small texture reference. No 256×256 hardware result is assumed.
