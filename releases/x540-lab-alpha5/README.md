# X540 Lab Alpha 5 • graphics clear

[APK](X540-Lab-alpha5.apk) · [Checksums](SHA256SUMS) · [Driver](x540-exp1.4-arm64.tar.xz) · [ADB kit](X540-validation-alpha5.zip) · [Source overlay](X540-Lab-alpha5-source-overlay.zip) · [Patch](alpha4-to-alpha5.patch) · [Host tests](host-tests.txt) · [Build instructions](../../X540-Lab/README.md)

Source 1206ce2d8555e4967d3ae1c322a7b9e35d8f0983 on x540-lab-alpha5. Apply either overlay or patch against 1606d25e98e649669110a12d364d1285df57f57b. OneLinux-FE native18-x540-alpha3 remains at 7b41f98d36e32f8eabdb88f87e74131d751bac2f. No production changes. Read [hardware history, rationale and next experiments](../../exp1.4/README.md).

The new package installs beside Alpha 4 with the same signing certificate. Save the original logs and clean up using the owning app while idle. Do not retry after any hang or instability. Save work before starting. Keep SELinux enforcing and renderD128. Run info, buffers, offscreen separately in one boot. Check each exit and stop on failure. Export the complete transcript before any further stage. Look for ARIEL clear gfx blitter, CB0 state, target mask, barriers, kernel submissions and the exact clear and draw pixel counts.

Cross-build, loader, synthetic profile, mock mounts, runner and evidence checks passed. After extraction the driver manifest verified and the APK and ADB payloads matched. Both ARM64 test executables matched Alpha 4 byte for byte. Host llvmpipe passed offscreen and worker controls. FAIL lines at (63,63) are injected errors. Negative loader and mount tests are intentional. The actual RadeonSI graphics clear and shader path has not been tested on the tablet with Alpha 5.
