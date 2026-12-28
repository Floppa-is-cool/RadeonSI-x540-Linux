# X540 Lab Alpha 7

This build tests bounded frame reuse on the **SM-X520, X520XXUBDZJA, renderD128**. It uses the unchanged exp1.4 RadeonSI driver from Alpha 5 and 6. The app ID is org.onelinux.x540lab.alpha7. A new private test key signs this separate app. Keep Alpha 6 for its own logs and cleanup. [Earlier six-stage instructions](https://github.com/Floppa-is-cool/RadeonSI-x540-Linux/blob/c59b9e4884fee4b0ad08b578935cbd8d367791e7/X540-Lab/README.md).

## Tablet check

1. Save your work. Keep Android SELinux enforcing and at least 500 MiB free. A GPU fault can freeze or reboot the tablet. If a prior GPU test hung, do not start another. A failure to connect to external display 0 alone happens before GLX drawing. Export the Alpha 6 log and remove its idle test environment with Alpha 6. Keep OneLinux-FE closed.
2. Check the [APK checksum](../releases/x540-lab-alpha7/SHA256SUMS), install X540 Lab α7 and keep it open. It needs existing temporary root through su with binary stdin. It requests no Android manifest permissions. Never change device permissions or security policy for this test.
3. Tap **Run device info**, then **Continue**. Grant temporary root for this check only. Wait for device info to pass with ELIGIBILITY failures=0, END info exit=0 and Root exit=0 with evidence=true.
4. Only after success, tap **Test buffers**. This separately confirms this boot's GTT, USWC, VA, PRIME sharing, sync objects and a real guarded graphics COPY_DATA submission. Wait for PASS GFX COPY_DATA fence and guarded readback, END buffers exit=0 and successful root evidence.
5. Only after success, tap **Test 8 frames** once. It opens one GBM/EGL desktop GL context, checks upload and graphics clear once, then draws eight patterns. No external X server, bridge, desktop session or on-screen picture is expected. Success requires PASS reuse frames=8 pixels=32768, END frames exit=0 and Root exit=0 with evidence=true. Stop there.
6. Tap **Export log**. Inspect x540-logs.txt for private details before sharing it. Use **Recover logs** if needed, which requests root and runs no GPU test. Remove the test environment with Alpha 7 only while idle after saving the results.

At any failure, hang, timeout or visual instability, stop immediately. Do not retry. Keep the last BEGIN, first FAIL or STOP, exit code and preceding evidence. Exit 65 can mean incomplete evidence even after a zero process exit. The app saves a stop marker before root. A timeout does not guarantee a kernel call ended. If Android reboots, only recover logs and clean up once idle. Do not clear app data or uninstall before cleanup.

## Rebuild from source

Use the full x540-lab-alpha7 branch or apply the source overlay or patch once to c59b9e4884fee4b0ad08b578935cbd8d367791e7. Run from the repository root as an unprivileged user on Debian 13 amd64 with Bash, GCC, glibc development headers, Mesa EGL/GL host runtime and software control, coreutils, curl, dpkg-deb, Python 3, patch, GNU tar, xz, unzip, zip, OpenSSL and JDK 21. Use Android SDK platform 35 and build-tools 35.0.0, with ANDROID_HOME set. See SDK.sha256. Use a short path without spaces.

    B=$(mktemp -d)
    bash repeat/toolchain "$B"
    bash repeat/build "$B"

Reuse an existing verified Noble cross directory by skipping the first two commands and pointing B to it. The toolchain script uses the original package locks. A debs directory populated with previously verified input archives allows offline builds. The app is X540-Lab/build/X540-Lab-alpha7.apk. The ignored build directory contains private signing material. Use LAB_KEYSTORE with LAB_PASSWORD to supply a key with alias lab. Never distribute the private key. APK timestamps and signatures may differ. The payload hash is listed in the [report](../repeat/README.md).

The build checks Alpha 5 and 6 archives and compares the full driver directories. It extracts the previously pinned Ubuntu Base, applies repeat/frames.patch to a private copy of exp1.3/render.c and compiles only the standalone test. It runs a host control, ARM64 user-mode loader and negative tests, Android packaging, JVM and simulated root tests. The host control is excluded from the tablet payload. The older bridge/ and validation/ ADB kit describe Alpha 6. Use repeat/build for this APK. See [component notices](SOURCES.md).
