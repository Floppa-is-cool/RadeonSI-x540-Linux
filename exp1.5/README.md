# ARIEL exp1.5 image format experiment

Alpha 9 tests one change to the RGBA8 64×64 image descriptor on the SM-X520. The GFX11 image format table is a hypothesis from JimVulkan's Xclipse work. The inherited GFX10.3 profile, resource level, pitch, ACO, memory policy and graphics clear workaround remain in place. This test build is for one isolated texture experiment only. Retain exp1.4 as the hardware baseline. No compute, desktop or larger image validation is implied.
