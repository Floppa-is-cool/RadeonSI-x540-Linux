# X540 Lab Alpha 11

[Download signed APK](https://raw.githubusercontent.com/Floppa-is-cool/RadeonSI-x540-Linux/x540-lab-alpha11/releases/x540-lab-alpha11/X540-Lab-alpha11.apk) · [SHA-256](SHA256SUMS) · [Tablet guide](../../X540-Lab/README.md) · [Test report](../../scene/) · [Device findings](../../FINDINGS.md)

This diagnostic contains the exact [Alpha 10 ARM64 exp1.6 driver](../x540-lab-alpha10/x540-exp1.6-arm64.tar.xz). The SM-X520 owner verified the large upload on that build. Alpha 11 depth rendering and X11 replay await physical validation. No separate install or external X server is required.

Keep SELinux enforcing and save your work. Run device info, buffers, 3D cube and Linux X11 individually on SM-X520 X520XXUBDZJA. The first depth draw could freeze or reboot the device. Stop on any failure without retrying. Export the log. The Android preview replays saved Linux frames.

Source commit 25ef0fb1e4795d96ed85aec6e538d7e5c1e1c32a. Use the branch or apply either the patch or source overlay to the preserved Alpha 10 commit 5a80da37da9de8e84c3b5fdf73e8616c27f2dafe. See [licenses and credits](../../X540-Lab/SOURCES.md). APK signing certificate SHA-256 is 7f3b25d50925a69d1806f2c7612ca3bf253a15ee03149c8c4f90e470d99f9049.
