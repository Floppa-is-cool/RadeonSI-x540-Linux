# X540 Lab Alpha 8

This diagnostic runs on **SM-X520 X520XXUBDZJA, renderD128** using temporary root and SELinux enforcing. It installs alongside Alpha 7 as org.onelinux.x540lab.alpha8 and uses the same signing certificate. The private chroot contains Ubuntu Base 24.04.5 ARM64 and the verified exp1.4 RadeonSI libraries. It runs offscreen. No X server or visible image is expected.

## Tablet check

1. Save your work and keep 500 MiB free. A GPU fault can freeze Android. If a prior GPU test hung, stop. Export Alpha 7's log, then use **Remove test environment** in Alpha 7 while idle. Keep OneLinux-FE closed.
2. Check the [APK checksum](../releases/x540-lab-alpha8/SHA256SUMS). Install and open X540 Lab α8. Keep it in the foreground. Grant temporary root only for the requested operations. Each test needs a separate tap and confirmation.
3. **Run device info** checks the current device and boot. Require zero eligibility failures.
4. **Test buffers** runs the guarded graphics copy and fence in this fresh session.
5. **Test textures** checks the uploaded 64×64 and 256×256 textures. After a successful result, export the log.
6. **Test render target** draws to a 256×256 texture and checks all 65,536 pixels. Export the log again. Share the latest transcript after reviewing it for private information.

Continue only after the current stage passes, with END exit=0, CHECKED and Root exit=0 evidence=true. Stop on any failure, freeze or corruption. Do not retry. Keep the last BEGIN, first FAIL or STOP, exit code and preceding evidence. A timeout does not guarantee a kernel call ended. **Recover logs** needs temporary root and runs no GPU test. **Export log** works without root. Remove the environment with the owning app only while idle after saving logs. Preserve SELinux and device permissions.

## Rebuild from source

Use the full x540-lab-alpha8 branch or apply the source overlay or patch once to 8d4a30c3fccbc4ad1b2dc546c6c054ad71fafcea. Run from the repository root as an unprivileged user on Debian 13 amd64 with Bash, GCC, glibc development headers, Mesa EGL/GL host runtime and software control, coreutils, curl, dpkg-deb, Python 3, patch, GNU tar, xz, unzip, zip, OpenSSL and JDK 21. Use Android SDK platform 35 and build-tools 35.0.0, with ANDROID_HOME set. See SDK.sha256. Use a short path without spaces.

    B=$(mktemp -d)
    bash repeat/toolchain "$B"
    bash scale/build "$B"

Reuse an existing verified Noble cross directory by skipping the first two commands and pointing B to it. The toolchain script uses the original package locks. A debs directory populated with previously verified input archives allows offline builds. The app is X540-Lab/build/X540-Lab-alpha8.apk. The ignored build directory contains private signing material. Use LAB_KEYSTORE with LAB_PASSWORD to supply a key with alias lab. Never distribute the private key. APK timestamps and signatures may differ. The payload hash is listed in the [report](../scale/README.md).

The build checks Alpha 5 and 6 archives and compares the full driver directories. It extracts the previously pinned Ubuntu Base, compiles scale/texture.c and packages the standalone probe. It runs a host control, ARM64 user-mode loader and negative tests, Android packaging, JVM and simulated root tests. The host control is excluded from the tablet payload. The older bridge/ and validation/ ADB kit describe Alpha 6. Use scale/build for this APK. See [component notices](SOURCES.md).
