# X540 Lab Alpha 11.1

This standalone test is restricted to **Galaxy Tab S10 FE SM-X520, X520XXUBDZJA, renderD128**. It uses temporary root and SELinux enforcing. The app updates Alpha 11 in place as org.onelinux.x540lab.alpha11. The private chroot contains Ubuntu Base 24.04.5 ARM64 and the experimental exp1.6 driver. The final stage starts a private Xvfb server. No external X server is needed.

## Update from the Alpha 11 cube checker stop

1. Only for a completed four-pose cube with `STOP graphics submission` and exit 65. Save the original log. **Stay on the same boot. Keep the app, its data and the test environment.** If the tablet rebooted, the test hung or the files are gone, stop and export the available evidence.
2. Install [Alpha 11.1](../releases/x540-lab-alpha11-1/X540-Lab-alpha11.1.apk) over Alpha 11. Confirm Android offers an update. If it asks to uninstall, cancel. The application ID and signing certificate are unchanged. Keep SELinux enforcing.
3. Tap **Recheck saved cube** once and grant temporary root. Expect `PASS saved cube setup=1 graphics=4 pixels=16384 bytes=65536`, `CHECKED recheck` and `Root exit=0   evidence=true`. No GPU probe runs. If the button is missing or any check fails, stop and export the log.
4. Only after success tap **Test Linux X11** once. Expect four XGetImage and four X4FB matches and the saved red/cyan preview on blue. Tap **Export log** and report whether the preview appeared. A failed or hung test must never be retried.

This migration covers only the specific stopped Alpha 11 session. Leave other in-progress Alpha 11 sessions on their original version.

## Fresh installation for independent testers

1. Save work and close OneLinux-FE. If a previous GPU test hung, stop. After the successful Alpha 10 run, export its log and use **Remove test environment** in Alpha 10 while idle. Do not retry Alpha 10. Keep at least 500 MiB free.
2. Check the [APK checksum](../releases/x540-lab-alpha11-1/SHA256SUMS), install [X540 Lab α11.1](../releases/x540-lab-alpha11-1/X540-Lab-alpha11.1.apk) and open it. Keep the app in the foreground. Grant temporary root only for the operations requested. A GPU fault may freeze or reboot Android.
3. Tap **Run device info**. Confirm SELinux Enforcing, SGPU renderD128 and zero eligibility failures.
4. Only on success, tap **Test buffers**. Require the guarded COPY_DATA readback 0xa53719ce.
5. Only after buffers pass, tap **Test 3D cube**. A GPU fault may freeze or reboot the device. Wait for four frame checks and the cube completion marker.
6. Only after the cube succeeds, tap **Test Linux X11**. This replays the saved poses without submitting any more GPU draws. Look for red and cyan faces against blue in the four-angle replay. The motion loops locally from saved frames.
7. Tap **Export log** and review it for private information before sharing. Include the first failure if any. Report whether the replay appeared and looked correct. The log cannot verify the Android display itself.

Each step runs once in this new boot-bound session. Require END exit=0, CHECKED and Root exit=0 evidence=true before continuing. On any failure, corruption or freeze, **stop and do not retry**. A timeout does not guarantee a kernel call ended. Export available logs without root. If responsive and idle, **Recover logs** uses temporary root without running the probe. After saving logs, use **Remove test environment** only in the owning app while idle. Leave kernel, SELinux, permissions, Android vendor files and the desktop installation unchanged.

## Rebuild

Use the full x540-lab-alpha11-1 branch or apply either the patch or source overlay to Alpha 11 commit 8cf62131ba430e8da5b4b39d2022c114f733f3c0. The branch includes the pinned pristine Mesa source and all previous patches. Use a short path without spaces, as an unprivileged user on Debian 13 amd64. Use Bash, GCC, glibc development headers, host Mesa GL/EGL with software control, coreutils, binutils, curl, dpkg-deb, Python 3 and pip, patch, GNU tar, xz, unzip, zip, OpenSSL, JDK 21, Android SDK platform 35 and build-tools 35.0.0. Set ANDROID_HOME and see SDK.sha256.

The build host also needs Xlib, xkbcomp and permission to bind a local Unix socket. The X11 control uses a private cookie with TCP disabled. Run from the repository root.

    B=$(mktemp -d)
    T=$(mktemp -d)
    bash repeat/toolchain "$B"
    bash scene/compile "$B" "$T"
    bash scene/window-check "$B" "$T"
    bash scene/package "$B" "$T"

An existing Noble cross directory can replace B and the toolchain step. Use a fresh T. Inputs are hash checked from the archived Alpha 6, 10 and 11 releases. The standalone driver is [exp1.6](../releases/x540-lab-alpha10/x540-exp1.6-arm64.tar.xz). The Alpha 10 source commit retains the full driver rebuild steps. This package reuses that binary. No manual driver install is needed.

The APK is X540-Lab/build/X540-Lab-alpha11.1.apk. The ignored build directory holds private signing material. To sign locally with your own lab alias, supply LAB_KEYSTORE and LAB_PASSWORD. Never distribute private keys. Build timestamps, local tool versions and signatures can change archive hashes. See [component notices](SOURCES.md) and [evidence](../scene/README.md).
