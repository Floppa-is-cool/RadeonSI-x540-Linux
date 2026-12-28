# X540 Lab Alpha 2

[Download the signed APK](https://raw.githubusercontent.com/Floppa-is-cool/RadeonSI-x540-Linux/x540-lab-alpha1/releases/x540-lab-alpha2/X540-Lab-alpha2.apk) · [SHA-256 checksums](SHA256SUMS) · [Guide](X540-Lab-guide.md) · [Source](X540-Lab-alpha2-source.zip)

This build addresses an Alpha 1 setup failure while mounting proc. A small ARM64 helper now makes explicit bind and read-only remount calls within the private namespace, checks the resulting mounts and records the failing operation and errno. The exp1.1 driver is unchanged.

If Alpha 1 failed at the proc mount before starting info, preserve the transcript and install this APK as an update. Tap **Remove test environment** while idle, then **Run device info**. Export the log for review before continuing. Keep SELinux enforcing. Stop at the first failure. Never retry a hung GPU test.

The app requires existing temporary root. The helper has passed offline simulations only. The STOP lines in host-tests.txt show deliberately injected failures. Physical GPU rendering remains unverified.
