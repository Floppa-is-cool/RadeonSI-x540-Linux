# X540 Lab Alpha 11 • depth and Linux X11

[APK and hashes](../releases/x540-lab-alpha11/) · [Tablet and build instructions](../X540-Lab/) · [Device record](../FINDINGS.md) · [Offline tests](../releases/x540-lab-alpha11/host-tests.txt)

**Physical Alpha 11 results pending.** Alpha 10 verified a sampled 256×256 upload on the owner's SM-X520. This APK embeds the same exp1.6 driver. No system libraries, Android partitions, power settings or OneLinux-FE desktop defaults change.

## Test 3D cube

After the device and buffer checks, the native ARM64 Linux client opens renderD128 under GBM/EGL, requires the Samsung Xclipse 540 RadeonSI/ACO renderer and attaches RGBA8 and D24 renderbuffers. The test requires a 24-bit depth attachment. It uses a graphics draw with GL_ALWAYS to initialize both background and depth, then GL_LESS to test occlusion. There is no compute clear. Mesa's NO_TILING option applies to the ordinary color surface. Depth surfaces can still require tiling. The hardware depth layout, register defaults and any depth metadata handling are unverified.

An orthographic vertex shader rotates the four vertical cube faces about Y. Top and bottom project to zero area. Near faces come first. The rear faces are green, which becomes visible if depth rejection fails. A vertical offset exposes an inverted copy. Each pose has a two-second fence wait and 4,096 exact RGBA comparisons against integer projected bounds and the expected seam. A failed fence or mismatch ends the run before the next pose. The transcript gate requires native renderer, GFX submission, direct linear map and completion evidence. The verified captures occupy 65,536 bytes. The next stage checks their SHA-256 and expected pixel contents before opening the X window.

## Test Linux X11

The replay uses a separate process and the Alpha 6 private Xvfb session. Only the disposable chroot receives the temporary xkbcomp link. Xvfb and the client run under UID 65534 with a private authorization cookie, no TCP, GLX or MIT-SHM. The process receives the saved file on standard input. No second GPU test is run.

The Linux X client maps a 2304×1440 window and copies each frame with XPutImage. The centered square has a scale factor of 22, distinct changing margins and GL rows flipped to X coordinates. XGetImage and the native18 XWD-to-X4FB converter each check 3,317,760 pixels per pose. The converter runs once per pose and each fresh output must have sequence 1, stride 9,216, format 5 and opaque alpha. This exercises repeated snapshots, leaving live stream synchronization untested. The Android app decodes a 64×64 palette sample of each verified X4FB center. It loops the four saved views locally, including reverse playback, only after all checks pass.

This is CPU-copy presentation with a saved preview. It does not test accelerated GLX, DRI3, the external display :0, Android's normal SurfaceFlinger path, Gala or interactive frame rate. A failed XGetImage after passing depth points to the X window or copy. A failed X4FB after XGetImage points to the XWD or converter. A bad Android preview after both pass requires a separate app investigation. Preserve the first failure without retrying.

## Offline validation

The host reference build of cube.c used llvmpipe for expected-image validation and injected depth and timeout failures. It is excluded from the tablet payload. The private X11 replay passed with both host Xvfb and ARM64 Xvfb under QEMU user mode, using reference frames as input. A corrupted final screen pixel stopped the host replay before the next frame. The JVM parser matched the saved source samples after row inversion. The reference checks do not exercise physical GPU depth, Android root, SELinux integration, actual Android UI rendering or the kernel's response to a hang.

The earlier control.c prototype remains available in the Alpha 10 source history. The current build uses cube.c and present.c. See [component notices](../X540-Lab/SOURCES.md).
