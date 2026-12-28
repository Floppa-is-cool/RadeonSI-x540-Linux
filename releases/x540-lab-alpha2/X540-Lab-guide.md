# X540 Lab · Android alpha 2

A standalone, offline companion for the native RadeonSI exp1.1 driver. Package ID `org.onelinux.x540lab`. The app includes the ARM64 Ubuntu Base filesystem and the exact X540 validation payload. It does not install a desktop, alter OneLinux-FE, acquire root, change SELinux, set GPU clocks, modify Android drivers or flash any partitions.

## Updating after an Alpha 1 mount failure

If Alpha 1 stopped with “Device or resource busy” on proc before START info, install Alpha 2 over it. Keep the saved transcript. Use **Remove test environment** while idle to clear the failed Alpha 1 session, then run **Run device info** once. Export the new log and stop there. This advice applies to the setup failure only. Never repeat a GPU hang.

Alpha 2 keeps the original exp1.1 driver and adds an ARM64 helper that calls the kernel directly for private mounts, checks each read-only bind and reports the operation and errno. The app records the kernel driver links for available render nodes when readable. This version has passed offline tests only.

## On the Galaxy Tab S10 FE

1. Save your work. A GPU fault can freeze Android. Keep at least 500 MiB free. Use an SM-X520 with SELinux Enforcing and your existing temporary root method. It must support an Android app launching `su -c` with binary stdin. An ADB-only root shell is insufficient.
2. Verify the SHA-256 digest of X540-Lab-alpha2.apk, install it and open **X540 Lab**. It is privately signed. The app requests no Android manifest permissions. There is no network connection, background service or boot receiver. Do not turn off security protections if installation or device access is blocked.
3. Leave **Options** at renderD128 unless you know SGPU is on a different node. Tap **Run device info**, then **Continue**. Grant temporary root for this operation. Keep the app in the foreground. The first run unpacks a private environment under /data/local/tmp/x540-app- followed by a random session identifier. It launches a real chroot in an isolated mount namespace. Only the identity stage runs.
4. Tap **Export log** and choose a file in local storage. Send x540-logs.txt for review first. It includes the device model, firmware, kernel, DRM details and results. Check for personal information before sharing. All output is kept locally until you explicitly export it.
5. After reviewing successful info results, use **Test buffers** to test binary sync objects, an AMDGPU context, GTT, both VA ioctl forms and PRIME sharing. This stage does not submit a draw.
6. Only after a clean buffer pass, **Run offscreen draw** is available. The first shader draw is experimental and may hang the whole device. The native check requires desktop GLSL compilation and linking, a successful GL fence and all 4,096 expected pixels. A reported renderer alone proves very little.
7. **Test X11** is optional. Skip it on the default OneLinux-FE Xvfb desktop. It requires a separately running, trusted and authenticated X server with DRI3, Present, direct GLX and the same render device. Select the local display number in Options. The app uses the abstract X socket or /data/local/tmp/.X11-unix/XN. For cookie-based access, select an Xauthority file via the document picker just before this step. Do not disable X access control or send anyone the cookie. The app writes a private copy for that trial and removes it on normal shell exit. An abrupt kill may leave a copy until cleanup. Keep the 64×64 window unobscured. XGetImage verifies server-visible pixels only.
8. Tap **Recover logs** to append the chroot's records if needed. This requests root but runs no GPU test. **Export log** saves the full app transcript without root. The on-screen view shows only the tail. Export after each stage. The transcript spans sessions until you clear app data or uninstall.
9. When the session is idle and logs have been saved, use **Remove test environment** with temporary root. It targets this session's private directory, including its on-device results. Do this before uninstalling or clearing app data. Uninstalling alone loses the session identifier needed for cleanup.

## Stop conditions

Every test has a separate confirmation. Failure, timeout, interruption or reboot prevents later rendering. A new stage rechecks SELinux, the saved boot identity, the selected node and driver hashes. Neither opening the app nor recovering logs starts a probe. Report the first failing operation and any visible freeze or reboot. Do not repeat a hung test. Keep SELinux enforcing and device permissions unchanged.

The ARM64 runner limits info and buffers to 30 seconds each and drawing stages to 45 seconds, with a five-second kill grace. The Android controller also limits root-client waits, allowing up to 210 seconds for initial setup and 105 seconds for later commands. Killing the client cannot guarantee that a blocked kernel operation has stopped. If the device reboots, restore temporary root only for recovery and cleanup. An active marker can require a reboot before removal. If root access is unavailable, export the app transcript first. A failed setup may leave no device logs.

## Scope of verification

Built and signed with Android SDK 35. Verified APK contents, signature, ZIP alignment, the embedded exp1.1 manifest and Ubuntu archive. Host-side tests exercised the actual Java session class with a simulated su process and storage, real archive extraction, the runner with simulated probes, identity checks, failure lockout and cleanup. No Android device or emulator ran Alpha 2. No live root, namespace, Samsung firmware, GPU, GLX or screen result is claimed.

The A56 SM-A566 family is also accepted for a separate experiment. It must pass the same strict raw revision gates. Never transfer results between models or firmware versions. The driver uses a speculative Rembrandt layout, Xclipse packet translation and GFX11 shader profile.

## Source build

Use Linux with JDK 21, Python 3.11+, openssl, zip, Android platform 35 revision 2 and Android build tools 35.0.0. Set ANDROID_HOME to the SDK root. The build uses aapt2, the JDK compiler, D8, zipalign and apksigner directly. It supports BUILD_TOOLS and ANDROID_JAR overrides. Download hashes are listed in SDK.sha256.

The source ZIP includes inputs/X540-validation-alpha.zip. Obtain Canonical's [Ubuntu Base 24.04.5 ARM64](https://cdimage.ubuntu.com/ubuntu-base/releases/24.04/release/ubuntu-base-24.04.5-base-arm64.tar.gz) in inputs/ or extract that exact base from the verified APK. To reuse the APK, place it next to this README and run

```sh
python3 unpack-input.py X540-Lab-alpha2.apk
```

From the source folder run

```sh
./build-apk
./test
```

Alternatively pass the Ubuntu Base archive and the updated X540-validation-alpha.zip from this source ZIP as arguments to build-apk. inputs.py checks the embedded hashes. The output is build/X540-Lab-alpha2.apk. A new private signing key and password are generated under build/ unless LAB_KEYSTORE and LAB_PASSWORD are set. Keep both private. Own-key builds cannot update the supplied APK in place. Clean up the old session and save logs first. The original signing key is excluded from sources.

The validation/ directory in the source ZIP contains the helper and runner sources. From a completed driver tree, apply the included Alpha 2 changes to the Alpha 1 source and run bash validation/package-kit out. The Android build uses the pinned ZIP provided in inputs/. For an independent mount test use bash validation/test-mount out /path/to/ubuntu-base with the cross-build and the extracted Ubuntu image. The test substitutes mount results inside QEMU and never mounts anything.

The Android app is MIT licensed. See LICENSE and SOURCES.md for the driver and component credits. The package carries the updated validation payload including its Mesa, JimVulkan and runtime notices under x540/notices and x540/. Ubuntu Base is an unmodified Canonical archive with separate per-package licenses in usr/share/doc and usr/share/common-licenses. Ubuntu source packages are available from https://launchpad.net/ubuntu and https://ports.ubuntu.com/ubuntu-ports/. This is a private test build. Review corresponding-source obligations before any public redistribution.
