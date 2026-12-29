# X540 Lab Alpha 11.1 • depth and Linux X11

[APK and hashes](../releases/x540-lab-alpha11-1/) · [Tablet and build instructions](../X540-Lab/) · [Device record](../FINDINGS.md) · [Offline tests](../releases/x540-lab-alpha11-1/host-tests.txt)

**Alpha 11.1 updates the checker and Android controller.** The SM-X520 owner’s Alpha 11 log shows all 16,384 depth-tested pixels correct and checker exit 65. A fresh Alpha 11.1 session passed the corrected checker and all four private X11 snapshots on the tablet. The recovery path below was only simulated.

## Recover the stopped session

Install over the published Alpha 11 package on the same boot. See the [tablet instructions](../X540-Lab/). The original checker rejected a single successful IP 1 submit between framebuffer creation and depth-size reporting. The new checker permits that exact setup event once and still requires one successful IP 0 submit for each graphics fence. Any failed, misplaced or extra submission stops the audit.

The one-shot recovery checks the original runner hash, session, prerequisites, successful cube process exit, checker exit 65, transcript with setup event, capture manifest and complete RGBA bytes. The deterministic four-pose file has SHA-256 `9a4bb8902b4c335c2cee72028b802ed08d436c302fdc7cc97c0407a03f9ec489`. The app transfers only validate, check.awk and runner.sha256 into the existing chroot. It retains the old scripts and cube evidence. The new verdict is recorded under recheck. The window stage verifies the evidence again before replay. Recovery never calls the GPU probe. No reference frame file is bundled.

## Test 3D cube

After the device and buffer checks, the native ARM64 Linux client opens renderD128 under GBM/EGL, requires the Samsung Xclipse 540 RadeonSI/ACO renderer and attaches RGBA8 and D24 renderbuffers. The test requires a 24-bit depth attachment. It uses a graphics draw with GL_ALWAYS to initialize both background and depth, then GL_LESS to test occlusion. The client issues no compute clear. Mesa submitted work on the compute ring during setup. Its purpose remains unconfirmed. Mesa's NO_TILING option applies to the ordinary color surface. Depth surfaces can still require tiling. The four poses verify occlusion for this workload. General depth layouts and metadata behavior remain unverified.

An orthographic vertex shader rotates the four vertical cube faces about Y. Top and bottom project to zero area. Near faces come first. The rear faces are green, which becomes visible if depth rejection fails. A vertical offset exposes an inverted copy. Each pose has a two-second fence wait and 4,096 exact RGBA comparisons against integer projected bounds and the expected seam. A failed fence or mismatch ends the run before the next pose. The transcript gate requires native renderer, GFX submission, direct linear map and completion evidence. The verified captures occupy 65,536 bytes. The next stage checks their SHA-256 and expected pixel contents before opening the X window.

## Test Linux X11

The replay uses a separate process and the Alpha 6 private Xvfb session. Only the disposable chroot receives the temporary xkbcomp link. Xvfb and the client run under UID 65534 with a private authorization cookie, no TCP, GLX or MIT-SHM. The process receives the saved file on standard input. No second GPU test is run.

The Linux X client maps a 2304×1440 window and copies each frame with XPutImage. The centered square has a scale factor of 22, distinct changing margins and GL rows flipped to X coordinates. XGetImage and the native18 XWD-to-X4FB converter each check 3,317,760 pixels per pose. The converter runs once per pose and each fresh output must have sequence 1, stride 9,216, format 5 and opaque alpha. This exercises repeated snapshots, leaving live stream synchronization untested. The Android app decodes a 64×64 palette sample of each verified X4FB center. It loops the four saved views locally, including reverse playback, only after all checks pass.

This is CPU-copy presentation with a saved preview. It does not test accelerated GLX, DRI3, the external display :0, Android's normal SurfaceFlinger path, Gala or interactive frame rate. A failed XGetImage after passing depth points to the X window or copy. A failed X4FB after XGetImage points to the XWD or converter. A bad Android preview after both pass requires a separate app investigation. Preserve the first failure without retrying.

## Offline validation

A host simulation used the published Alpha 11 APK with mock device commands and synthetic frames. It reproduced exit 65, installed the audit update, preserved the old cube files and advanced to the simulated window without another cube invocation. Interrupted processes, corrupt captures and changed evidence remained blocked. The package check compares the embedded Ubuntu archive and all payload entries with Alpha 11.

The host reference build of cube.c used llvmpipe for expected-image validation and injected depth and timeout failures. It is excluded from the tablet payload. The private X11 replay passed with both host Xvfb and ARM64 Xvfb under QEMU user mode, using reference frames as input. A corrupted final screen pixel stopped the host replay before the next frame. The JVM parser matched the saved source samples after row inversion. The reference checks do not exercise physical GPU depth, Android root, SELinux integration, actual Android UI rendering or the kernel's response to a hang.

The earlier control.c prototype remains available in the Alpha 10 source history. The current build uses cube.c and present.c. See [component notices](../X540-Lab/SOURCES.md).
