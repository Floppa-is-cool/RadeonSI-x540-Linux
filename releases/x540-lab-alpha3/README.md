# X540 Lab Alpha 3 • device validation pending

[APK](X540-Lab-alpha3.apk) · [SHA256SUMS](SHA256SUMS) · [Guide](Guide.md) · [ADB kit](X540-validation-alpha3.zip) · [Driver](x540-exp1.2-arm64.tar.xz) · [Source overlay](X540-Lab-alpha3-source-overlay.zip) · [Patch against bbace89](alpha3-source.patch) · [Host results](host-tests.txt)

Source e264e5807099827f12350273abb55166ba77b025. The standalone app installs beside Alpha 2 with a different signature. Preserve prior logs. On SM-X520 use renderD128 with temporary root and SELinux enforcing. **Run only Device info and export the transcript for review.** Buffers now submits a GFX command. Do not retry hangs or progress past failures. No changes to Android, OneLinux or driver defaults are needed.

## Resume here

See [research](../../exp1.2/README.md), [build](../../X540-Lab/README.md) and [control](../../fallback/README.md). OneLinux-FE native18 companion branch native18-x540-alpha3 commit 7b41f98d36e32f8eabdb88f87e74131d751bac2f adds a stricter lab selector and an independent static Xvfb frame audit. Existing installed releases remain unchanged. No OneLinux app build, Android runtime, SM-X520 GPU, DRI3 provider, desktop, performance or power test was available.

Verified offline on Debian 13 amd64 with the Noble cross sysroot. A second clean extraction applied patches 0001–0005 with zero fuzz and agreed with the compiled source. QEMU loaded the ARM64 modules, exercised synthetic profile and independent failure reporting, and ran mount mocks. Host llvmpipe controls exercised the GL shader, worker and X11 pixel assertions. Simulated failures, STOP lines and negative exits are deliberate. The old build archive omitted ABI reference files. New evidence is generated from the pinned headers and only checks header consistency. The M2 comparison covers names and destinations only.

If info is eligible, review the transcript before a separately authorized buffers trial. If GET_GEM_CREATE_INFO, PRIME or VA fails, identify the exact errno and ioctl before touching packet generation. If a fence completes with wrong data, isolate mapping policy and ownership before shaders. If only offscreen fails, compare ACO output, ARIEL context defaults, rasterization, cache events and AddrLib. Check the worker and presentation stages only in order. Never use a renderer string alone. An unstable direct path warrants the separate Vulkan control before any Zink work.
