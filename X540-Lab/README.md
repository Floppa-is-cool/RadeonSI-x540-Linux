# X540 Lab Alpha 11

This standalone test is restricted to **Galaxy Tab S10 FE SM-X520, X520XXUBDZJA, renderD128**. It uses temporary root and SELinux enforcing. The app installs alongside Alpha 10 as org.onelinux.x540lab.alpha11. The private chroot contains Ubuntu Base 24.04.5 ARM64 and the experimental exp1.6 driver. The final stage starts a private Xvfb server. No external X server is needed.

## Tablet steps

1. Save work and close OneLinux-FE. If a previous GPU test hung, stop. After the successful Alpha 10 run, export its log and use **Remove test environment** in Alpha 10 while idle. Do not retry Alpha 10. Keep at least 500 MiB free.
2. Check the [APK checksum](../releases/x540-lab-alpha11/SHA256SUMS), install [X540 Lab α11](../releases/x540-lab-alpha11/X540-Lab-alpha11.apk) and open it. Keep the app in the foreground. Grant temporary root only for the operations requested. A GPU fault may freeze or reboot Android.
3. Tap **Run device info**. Confirm SELinux Enforcing, SGPU renderD128 and zero eligibility failures.
4. Only on success, tap **Test buffers**. Require the guarded COPY_DATA readback 0xa53719ce.
5. Only after buffers pass, tap **Test 3D cube**. This is the first physical depth test in the series. A GPU fault may freeze or reboot the device. Wait for four frame checks and the cube completion marker.
6. Only after the cube succeeds, tap **Test Linux X11**. This replays the saved poses without submitting any more GPU draws. Look for red and cyan faces against blue in the four-angle replay. The motion loops locally from saved frames.
7. Tap **Export log** and review it for private information before sharing. Include the first failure if any. Report whether the replay appeared and looked correct. The log cannot verify the Android display itself.

Each step runs once in this new boot-bound session. Require END exit=0, CHECKED and Root exit=0 evidence=true before continuing. On any failure, corruption or freeze, **stop and do not retry**. A timeout does not guarantee a kernel call ended. Export available logs without root. If responsive and idle, **Recover logs** uses temporary root without running the probe. After saving logs, use **Remove test environment** only in the owning app while idle. Leave kernel, SELinux, permissions, Android vendor files and the desktop installation unchanged.

## Rebuild

Use the full x540-lab-alpha11 branch or apply either the patch or source overlay to Alpha 10 commit 5a80da37da9de8e84c3b5fdf73e8616c27f2dafe. The branch includes the pinned pristine Mesa source and all previous patches. Use a short path without spaces, as an unprivileged user on Debian 13 amd64. Use Bash, GCC, glibc development headers, host Mesa GL/EGL with software control, coreutils, binutils, curl, dpkg-deb, Python 3 and pip, patch, GNU tar, xz, unzip, zip, OpenSSL, JDK 21, Android SDK platform 35 and build-tools 35.0.0. Set ANDROID_HOME and see SDK.sha256.

The build host also needs Xlib, xkbcomp and permission to bind a local Unix socket. The X11 control uses a private cookie with TCP disabled. Run from the repository root.

    B=$(mktemp -d)
    T=$(mktemp -d)
    bash repeat/toolchain "$B"
    bash scene/compile "$B" "$T"
    bash scene/window-check "$B" "$T"
    bash scene/package "$B" "$T"

An existing Noble cross directory can replace B and the toolchain step. Use a fresh T. Inputs are hash checked from the archived Alpha 6 and 10 releases. The standalone driver is [exp1.6](../releases/x540-lab-alpha10/x540-exp1.6-arm64.tar.xz). The Alpha 10 source commit retains the full driver rebuild steps. This package reuses that binary. No manual driver install is needed.

The APK is X540-Lab/build/X540-Lab-alpha11.apk. The ignored build directory holds private signing material. To sign locally with your own lab alias, supply LAB_KEYSTORE and LAB_PASSWORD. Never distribute private keys. Build timestamps, local tool versions and signatures can change archive hashes. See [component notices](SOURCES.md) and [evidence](../scene/README.md).
