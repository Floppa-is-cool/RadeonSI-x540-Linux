# X540 Lab Alpha 11.1

[Signed Android update](https://raw.githubusercontent.com/Floppa-is-cool/RadeonSI-x540-Linux/x540-lab-alpha11-1/releases/x540-lab-alpha11-1/X540-Lab-alpha11.1.apk) · [SHA-256](SHA256SUMS) · [Tablet guide](../../X540-Lab/) · [Device evidence](../../FINDINGS.md) · [Offline tests](host-tests.txt) · [Licenses](../../X540-Lab/SOURCES.md)

For the SM-X520 X520XXUBDZJA Alpha 11 cube checker stop with exit 65, stay on the same boot. Keep SELinux enforcing, the app and its test environment. Install over Alpha 11. Select **Recheck saved cube** once. Only after a verified success, select **Test Linux X11**. Export the log. Stop on failure or missing data. Never retry a hang.

The owner reported 16,384 matched pixels over four D24 poses. The original validator blocked X11 after rejecting an IP 1 setup event. The in-place correction and four-pose X11 replay still need tablet verification. Both steps use saved evidence without another GPU draw. X11 is a private Xvfb CPU copy. Accelerated GLX and the desktop remain unverified.

The APK contains the unchanged [exp1.6 ARM64 driver](../x540-lab-alpha10/). Apply either the source overlay or the patch to preserved Alpha 11 commit 8cf62131ba430e8da5b4b39d2022c114f733f3c0. The branch also contains the pinned Mesa sources and earlier releases.

Package ID `org.onelinux.x540lab.alpha11`, version code 12. Signing certificate SHA-256 `7f3b25d50925a69d1806f2c7612ca3bf253a15ee03149c8c4f90e470d99f9049`.

Source commit e6e685e3d4cdd305b2f75baae32f40b67d8b1bdb.
