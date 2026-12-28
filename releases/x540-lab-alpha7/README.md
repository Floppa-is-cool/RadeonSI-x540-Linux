# X540 Lab Alpha 7

[Download APK](X540-Lab-alpha7.apk) · [SHA-256](SHA256SUMS) · [Step-by-step guide](../../X540-Lab/README.md) · [Test report](../../repeat/README.md)

Development build for SM-X520 X520XXUBDZJA only. Save work and remove the previous idle test environment with its own app after exporting logs. Never repeat a GPU hang. Run device info, buffers, then eight frames individually. Stop on any failure. Export the log. This is a separate app signed with certificate SHA-256 7f3b25d50925a69d1806f2c7612ca3bf253a15ee03149c8c4f90e470d99f9049.

Source commit 5272a555c7be91674e2ca185d8ff61b4988831d6. Use this branch or apply either the patch or source overlay to c59b9e4884fee4b0ad08b578935cbd8d367791e7. The complete Mesa source and patches remain in exp1.1 through exp1.4. The unchanged standalone ARM64 driver is in [Alpha 5](../x540-lab-alpha5/). This release changes the diagnostic only. Offline verification passed. No Alpha 7 tablet result yet.
