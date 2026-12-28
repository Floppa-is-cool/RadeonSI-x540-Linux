# SM-X520 validation kit

This kit contains the native exp1.1 driver and diagnostics. There is no separate driver install step. It requires a computer with Python 3.9+ and current Android platform-tools, an authorized USB debugging connection, and existing temporary root that works from the ADB shell via su -c. It does not obtain root. The tablet must report SM-X520. Do not use this on a different model. Save work and keep a way to reboot the tablet. A chroot shares the Android kernel and a GPU fault can hang the whole device.

## First session

Extract the ZIP to an empty writable directory on your computer. Open a terminal there. Use python instead of python3 if required. Connect just this tablet or set ANDROID_SERIAL first. Check the outer ZIP against the supplied SHA256SUMS before use.

```sh
adb devices
adb shell getprop ro.product.model
adb shell "su -c 'id -u'"
python3 tablet.py info
```

The device must be listed as device, the model must be SM-X520, and id must print 0. Approve only temporary root. The helper downloads Canonical's Ubuntu Base 24.04.5 ARM64 archive once and checks its SHA256. For offline use place ubuntu-base-24.04.5-base-arm64.tar.gz next to tablet.py. Its URL is https://cdimage.ubuntu.com/ubuntu-base/releases/24.04/release/ubuntu-base-24.04.5-base-arm64.tar.gz and its digest is in checksums.txt. Allow about 300 MB of free space on the tablet.

The helper creates a random private directory under /data/local/tmp, extracts the verified archives, and uses the Ubuntu loader to enter a private mount namespace. It mounts proc and sys read-only, temporary shared memory, the selected render node and only null, zero, random and urandom. Then it runs a real ARM64 chroot as temporary root. Mounts disappear when the namespace exits. Files and logs stay until cleanup. Existing permissions and SELinux policy apply. Do not change them. Stop if your root implementation, Android tar, mount policy, execution policy or device access prevents setup. An unauthorized or denied result is useful evidence.

The default node is /dev/dri/renderD128. If you have multiple nodes, inspect `adb shell "su -c 'ls -lZ /dev/dri'"` first. Use `--node 129` on every stage only if that is the correct SGPU node. Unsupported identities stop before rendering.

## Continue only after success

Wait for END with exit=0 and adb exit=0 each time. Run one command at a time from the same directory and during the same tablet boot. Save work before offscreen.

```sh
python3 tablet.py buffers
python3 tablet.py offscreen
```

Info reads the UAPI. Buffers creates a kernel context, exercises binary sync objects, both VA request forms and PRIME sharing. Offscreen creates a desktop OpenGL context through GBM and EGL, compiles shaders, waits on a GL fence and checks 4,096 pixels. The stage script checks the expected renderer and result lines as well as the process exit code. The underlying probes repeat read-only identification as a precaution. No completed stage is automatically rerun.

For presentation, start an existing local X server with direct GLX, DRI3 and Present. No X server is installed by this kit. Use its actual display number. For example, with an abstract X socket on display 0 run

```sh
python3 tablet.py x11 --display :0
```

If only a filesystem socket is available, add `--socket /absolute/android/path/to/X0`. Add `--auth /absolute/android/path/to/Xauthority` if required. Only the socket and the optional read-only cookie file are exposed. These paths must exist on the tablet. Do not disable X access control. A server providing only software GLX or lacking direct rendering is unsuitable. Leave the 64×64 window unobscured. X11 is optional for headless verification. Report it as untested if unavailable.

For a deliberate sequential run, `python3 tablet.py headless` runs through offscreen and `python3 tablet.py all --display :0` includes X11. These commands start rendering after successful prerequisites without another prompt. Prefer separate stages on the first tablet run.

## Logs and cleanup

```sh
python3 tablet.py logs
```

Send x540-logs.txt from the computer. It includes the controller transcript, Android model and build information, stage logs and results. Review it for private information before sharing. Add a description of any display corruption, freeze or reboot. Cookies, full logcat and device serials are not deliberately collected. A failed stage blocks later stages. Exit 124 normally means timeout, 137 may mean a forced kill, 65 means missing expected evidence, 75 means busy, and 78 means X11 setup was unavailable. A missing exit file with a start marker indicates interruption. Do not repeat a hung stage. If the tablet rebooted, reconnect and restore temporary root only to fetch the logs, if still available. Keep the hidden .tablet-session file on the computer.

After collecting logs and ensuring no process is stuck, remove only this session's temporary directory with

```sh
python3 tablet.py cleanup
```

Cleanup checks the session marker and refuses active mounts. No flashing, boot configuration, permission changes to devices, vendor modifications, clock controls, or system library installation are performed. The downloaded archive and logs on the computer remain available.

## Existing disposable Linux chroot

Instead of the ADB helper, use GNU tar to extract payload.tar.gz into an empty directory inside an existing ARM64 Ubuntu 24.04 chroot with proc, sys and the already accessible render node. Run `./validate info`, then `./validate buffers`, then `./validate offscreen`, and optionally `DISPLAY=:0 ./validate x11`. Keep the working directory and logs/ together. This alternative assumes you already know the hardware is SM-X520. The Linux runner does not check Android properties.
