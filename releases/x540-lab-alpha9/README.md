# X540 Lab Alpha 9

[Download APK](X540-Lab-alpha9.apk) · [SHA-256](SHA256SUMS) · [Tablet guide](../../X540-Lab/README.md) · [Test report](../../scale/README.md) · [ARM64 glibc package](x540-exp1.5-arm64.tar.xz)

Development candidate for SM-X520 X520XXUBDZJA. The exp1.5 package is embedded in the APK. No manual driver installation is needed. The Alpha 8 sample failed at the first pixel. This experiment changes the image format field for one small test. Offline checks passed. Physical Alpha 9 results are pending.

After exporting Alpha 8 logs and removing the idle environment in that app, open Alpha 9 with SELinux enforcing. Run device info, buffers and texture format individually. Stop at any failure or instability. Do not retry. Export the log.

Source commit dd1b6dd3513682de29714bae9b865d49f0e1450e. Use this branch or apply either the patch or source overlay to Alpha 8 commit 2807a260f6f5f4daf203c8a37aa7a0f922024f6d. See [component notices](../../X540-Lab/SOURCES.md). The [known baseline](../x540-lab-alpha5/) remains available separately.

Signing certificate SHA-256 is 7f3b25d50925a69d1806f2c7612ca3bf253a15ee03149c8c4f90e470d99f9049.
