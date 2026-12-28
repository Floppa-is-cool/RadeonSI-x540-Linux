# Next milestone • separate 3D and Linux X11 checks

This is a **host-only reference** for a future tablet experiment. It is not in the Alpha 10 APK. It neither opens a DRM device nor selects a fallback renderer in the native driver. The control explicitly requires llvmpipe and an isolated Xvfb with GLX and TCP disabled.

Run after the [Noble build](../X540-Lab/README.md) with an absolute B path. The host needs Xlib, xkbcomp, /usr/share/X11/xkb, EGL and local Unix socket access. Run as an ordinary user.

    bash scene/control "$B/out" "$B/out/pkg/opt/x540"

The vertex shader rotates the four vertical faces of an orthographic cube about Y. The horizontal faces have zero projected area. A graphics draw initializes both RGBA8 and D24, avoiding a compute clear. Near faces precede far faces so a missing depth test exposes the incorrect green faces. A CPU check evaluates the projected bounds and seam at every pixel center for four angles. A vertical offset exposes row reversal.

After each successful 64×64 comparison, the host copies the frame into a 384×384 X window with a vertical flip and nearest-neighbor scaling. XGetImage checks all 147,456 RGB values against the verified source before the next frame. The two negative controls deliberately disable depth rejection or corrupt the final X pixel. Each must fail on frame zero at the intended layer.

The reference passed all four poses and both injected errors on the build host. There is no physical depth, X11 or accelerated GLX result from this control. The local sandbox initially denied Xvfb socket creation. The passing run used an authenticated, non-networked Xvfb with local socket access.

## Proposed tablet sequence

After the 256×256 result, use a separately gated native GBM/EGL draw with the existing strict renderer check. Verify depth attachment state, GFX submission, fence and pixel evidence before presenting. Retain the verified frame for comparison with the Linux X window, XWD, X4FB and Android consumer. Stop on the first failure. Keep the recovered source frame separate from the X capture. Test only synthetic content.

For direct GLX, first check whether the intended local server and its authorization are available inside the namespace. Use the existing [provider check](../X540-Lab/validation/provider.c) to require DRI3, Present and a matching SGPU device. The owner-reported Alpha 6 exit 78 occurred before those checks. A successful CPU copy through Xvfb cannot establish direct GLX.
