# X540 Lab Alpha 6

Use this standalone diagnostic on the SM-X520 with existing temporary root and SELinux enforcing. Save work and keep at least 500 MiB free. This APK contains Ubuntu Base 24.04.5 ARM64 and the native Mesa 26.1.0 exp1.4 RadeonSI candidate. It uses no VM, Vulkan wrapper or software renderer. Android shares the kernel and can freeze or reboot during a GPU test.

Package org.onelinux.x540lab.alpha6 installs alongside Alpha 5 and uses the same signing certificate. Keep the old transcript. Do not mix sessions. Use the owning app for cleanup. Only one session should be active.

**Save the Alpha 5 log and use Alpha 5 cleanup while idle. Start a fresh Alpha 6 session only if there was no hang or instability. Run Device info, Test buffers and Run offscreen draw individually, stopping on any failure. Export the log before worker testing.** Use renderD128. Keep the app in the foreground and inspect x540-logs.txt for personal details before sharing it. Check model, Android build, kernel, query results, ACCEL_WORKING, firmware versions, alignments, eligibility and END info. A read-only probe can finish and still block progression. Exit 65 means the runner lacks evidence or rejected eligibility. Never relax a predicate merely to continue.

Review each result before authorizing another stage in the same boot.

1. Device info uses a read-only descriptor and no libdrm device initialization or submissions.
2. Test buffers performs the **first real GPU submission** after syncobj, VA, WC flags and PRIME alias checks. A single GFX copy must complete within the fence timeout with exact data and unchanged guards.
3. Run offscreen draw checks a texture upload, opaque blue graphics blitter clear, then the original shader pattern using direct linear reads. Each phase has a separate fence and 4,096 pixel checks. Export the log here.
4. Test worker upload checks a mapped uniform buffer filled by a worker and a new pixel pattern. A pass cannot establish arbitrary threaded correctness.
5. Test private Xvfb checks the worker image through a private CPU copy and OneLinux X4FB. Look for red and green stripes above magenta and cyan. Export logs and stop here.
6. Optional external GLX needs a separate trusted local DRI3/Present server on the same GPU with authentication and an unobscured window. Skip stock OneLinux Xvfb.

On error, timeout, visual corruption or instability stop immediately. Never retry a hung test. Save the transcript and reboot after a GPU hang before other GPU work. Recover logs requests temporary root without running another test. Export log writes the transcript. Remove test environment only while idle after saving logs, before uninstalling. Do not change SELinux, flash firmware or replace vendor libraries.

## Build from the RadeonSI-x540-Linux checkout

The source overlay ZIP supplements commit 1b5c621ede9f8ae55f6fc7b13bb0909aabbabfae. The development branch includes the baseline. Use Debian 13 amd64, GCC/G++, pkg-config, dpkg-deb, Python 3.12 with pip, patch, curl, GNU tar, xz, unzip, zip, OpenSSL, Java 21 JDK, Android SDK platform 35 and build-tools 35.0.0. Verify SDK.sha256 against the official archives. ANDROID_HOME may point at the SDK or a directory containing extracted android-15 and android-35. Use a new directory without spaces and at least 5 GiB free.

    git clone --branch x540-lab-alpha6 https://github.com/Floppa-is-cool/RadeonSI-x540-Linux.git
    cd RadeonSI-x540-Linux
    B=$(mktemp -d)
    bash exp1.4/prepare "$B"
    (cd "$B" && JOBS=4 bash kit/build-noble "$B/kit")
    bash exp1.2/tests/replay "$B"
    bash exp1.2/package-lab "$B"
    bash exp1.3/controls "$B"
    bash bridge/control "$B"

The build assembles the preserved four patches plus 0005, 0006 and 0007, replaces the probes, runs ABI, profile and loader checks, then creates the validation ZIP and APK. Build-noble uses the pinned package lists and Python tools. The ABI reference texts were generated from the pinned SGPU, libdrm and Mesa headers. The SGPU device struct is shorter, so compare offsets of used fields. Host-control needs Xvfb Unix socket access. The APK builder reuses the hash-checked Ubuntu archive from Alpha 2. LAB_KEYSTORE and LAB_PASSWORD may specify your private lab key with alias lab. By default it creates a private local key under ignored build/. Do not commit credentials. Different keys, paths, build IDs and timestamps can change digests.

Outputs are $B/x540-arm64.tar.xz, $B/X540-validation-alpha.zip and X540-Lab/build/X540-Lab-alpha6.apk. See ../exp1.4/README.md for the hardware review and ../fallback for the independent deferred control. See SOURCES.md for inherited licensing information.
