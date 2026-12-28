# X540 Lab Alpha 8

[Download APK](X540-Lab-alpha8.apk) · [SHA-256](SHA256SUMS) · [Tablet guide](../../X540-Lab/README.md) · [Test report](../../scale/README.md)

Development build for SM-X520 X520XXUBDZJA. The Alpha 7 hardware log confirms eight successful frames. Alpha 8 uses the same driver to test texture sampling and drawing into a 256×256 texture. Offline checks passed. Alpha 8 awaits tablet testing.

Export the Alpha 7 log, then remove its idle test environment using Alpha 7. In Alpha 8 run device info, buffers, textures and render target individually. Stop at any failure without retrying. Export the log. No external X server is needed.

Source commit bff80094e904f956171bd54621f2bb133b402c26. Use the complete branch or apply either the patch or source overlay to Alpha 7 commit 8d4a30c3fccbc4ad1b2dc546c6c054ad71fafcea. The standalone driver archive is in [Alpha 5](../x540-lab-alpha5/). Certificate SHA-256 7f3b25d50925a69d1806f2c7612ca3bf253a15ee03149c8c4f90e470d99f9049.
