# X540 Lab Alpha 10

This standalone test is restricted to **Galaxy Tab S10 FE SM-X520, X520XXUBDZJA, renderD128**. It uses temporary root and SELinux enforcing. The app installs alongside Alpha 9 as org.onelinux.x540lab.alpha10. The private chroot contains Ubuntu Base 24.04.5 ARM64 and the experimental exp1.6 driver. No X server or visible image is expected.

## Tablet steps

1. Save work and close OneLinux-FE. If a previous GPU test hung, stop. After the successful Alpha 9 run, export its log and use **Remove test environment** in Alpha 9 while idle. Do not retry Alpha 9. Keep at least 500 MiB free.
2. Check the [APK checksum](../releases/x540-lab-alpha10/SHA256SUMS), install [X540 Lab α10](../releases/x540-lab-alpha10/X540-Lab-alpha10.apk) and open it. Keep the app in the foreground. Grant temporary root only for the operations requested. A GPU fault may freeze or reboot Android.
3. Tap **Run device info**. Confirm SELinux Enforcing, SGPU renderD128 and zero eligibility failures.
4. Only on success, tap **Test buffers**. Require the guarded COPY_DATA readback 0xa53719ce.
5. Only on success, tap **Test large texture** once. One tap tests all 16 regions of a 256×256 upload. Expect 65,536 matching pixels in total. Tap **Export log** and review the file for private information before sharing. Include the ARIEL image, submission, fence, map, STATS, first FAIL or STOP, exit and evidence lines if present.

Each step runs once in this new boot-bound session. Require END exit=0, CHECKED and Root exit=0 evidence=true before continuing. On any failure, corruption or freeze, **stop and do not retry**. A timeout does not guarantee a kernel call ended. Export available logs without root. If responsive and idle, **Recover logs** uses temporary root without running the probe. After saving logs, use **Remove test environment** only in the owning app while idle. Leave kernel, SELinux, permissions, Android vendor files and the desktop installation unchanged.

## Rebuild

Use the full x540-lab-alpha10 branch or apply either the patch or source overlay to Alpha 9 commit 14f57b82ab3f29f11248ba98877718ce254f29fd. The branch includes the pinned pristine Mesa source and all previous patches. Use a short path without spaces, as an unprivileged user on Debian 13 amd64. Use Bash, GCC, glibc development headers, host Mesa GL/EGL with software control, coreutils, binutils, curl, dpkg-deb, Python 3 and pip, patch, GNU tar, xz, unzip, zip, OpenSSL, JDK 21, Android SDK platform 35 and build-tools 35.0.0. Set ANDROID_HOME and see SDK.sha256.

    B=$(mktemp -d)
    bash exp1.6/prepare "$B"
    mkdir "$B/out"
    (cd "$B/out" && bash ../kit/build-noble ../kit)
    bash scale/build "$B/out"

Use a fresh output directory. Previously verified debs/ and py/ caches can be copied into out/ before build-noble. See exp1.1/noble-kit/{packages.lock,noble.lock,requirements.txt}. To reuse a completed exp1.6 build, run just the final command. The standalone driver archive is in $B/out/x540-arm64.tar.xz. The app includes that driver and the verified Alpha 6 namespace helper. Use the APK for testing. The historical ADB kit has different probes.

The APK is X540-Lab/build/X540-Lab-alpha10.apk. The ignored build directory holds private signing material. To sign locally with your own lab alias, supply LAB_KEYSTORE and LAB_PASSWORD. Never distribute private keys. Build timestamps, local tool versions and signatures can change archive hashes. See [component notices](SOURCES.md) and [evidence](../scale/README.md).
