# X540 Lab Alpha 10

[Download APK](https://raw.githubusercontent.com/Floppa-is-cool/RadeonSI-x540-Linux/x540-lab-alpha10/releases/x540-lab-alpha10/X540-Lab-alpha10.apk) · [SHA-256](SHA256SUMS) · [Tablet guide](../../X540-Lab/README.md) · [Hardware findings](../../FINDINGS.md) · [ARM64 glibc package](x540-exp1.6-arm64.tar.xz)

The APK embeds exp1.6. No separate installation is needed. This build runs on SM-X520 X520XXUBDZJA using temporary root and SELinux enforcing. The owner confirmed Alpha 9's small image. Alpha 10 tests one 256×256 upload in 16 regions. The driver and app passed offline checks. The larger image is pending physical verification.

Save the Alpha 9 log and remove its idle test environment in Alpha 9. In Alpha 10, run device info, buffers and large texture individually. Stop at any failure or instability. Do not retry. Export the log.

[Offline checks](host-tests.txt) · [Test report](../../scale/) · [3D and X11 host prototype](../../scene/) · [Notices](../../X540-Lab/SOURCES.md)

Use the branch at source commit 7bb0f1c5e3743dbeb801fb639088581f8f24fc7a or apply either the patch or source overlay to the preserved Alpha 9 commit 14f57b82ab3f29f11248ba98877718ce254f29fd. The original source and toolchain locks are in exp1.1/noble-kit. The APK signing certificate SHA-256 is 7f3b25d50925a69d1806f2c7612ca3bf253a15ee03149c8c4f90e470d99f9049.
