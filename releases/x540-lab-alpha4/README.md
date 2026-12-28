# X540 Lab Alpha 4 • linear readback

[APK](X540-Lab-alpha4.apk) · [Checksums](SHA256SUMS) · [Driver](x540-exp1.3-arm64.tar.xz) · [ADB kit](X540-validation-alpha4.zip) · [Overlay](X540-Lab-alpha4-source-overlay.zip) · [Patch](alpha3-to-alpha4.patch) · [Host tests](host-tests.txt) · [Build commands](../../X540-Lab/README.md)

Source 29206a2e15aebc3e7cdf033fb24c2e510fdc56ad on x540-lab-alpha4. Overlay and patch are alternatives against 530c8575503c2803d215f2f3251951eb8ec618d9. No change to OneLinux-FE native18-x540-alpha3 (7b41f98d36e32f8eabdb88f87e74131d751bac2f). Its launcher remains pinned to the older build, which failed offscreen and is ineligible.

Read [the physical Alpha 3 findings and interpretation](../../exp1.3/README.md). Alpha 4 is a new standalone package signed with the Alpha 3 certificate. Save the original logs and clean up using the owning app while idle. Do not retry after a hang or signs of instability. Keep SELinux enforcing and renderD128. Run info, buffers, offscreen separately in one boot. Check each exit and stop on failure. Export the complete transcript before any further stage.

ARM64 cross-build, loader, synthetic profile, mock mounts, runner and evidence checks passed. The driver manifest was checked after extracting the signed APK and its payload matched the ADB kit. The device probe is byte-identical to Alpha 3. Host llvmpipe passed the offscreen and worker controls. The FAIL lines for (63,63) are injected errors, and negative loader and mount tests are intentional. No physical Alpha 4 or desktop tests yet.

Next compare the three phase summaries, map layout, CB0 fields and fences. If the linear path passes, isolate the effects of staging and extra synchronization before revisiting tiled surfaces. Do not infer GL conformance from the version string or install this diagnostic as a desktop driver.
