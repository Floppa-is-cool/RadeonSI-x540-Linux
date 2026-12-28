# X540 Lab Alpha 6

[Standalone APK](X540-Lab-alpha6.apk) · [SHA256SUMS](SHA256SUMS) · [Test instructions](../../X540-Lab/README.md) · [Evidence and next steps](../../bridge/README.md)

Save work, export Alpha 5 logs and clean up its idle environment. Only start if the tablet is stable. Run info, buffers, offscreen, worker and private Xvfb individually. Stop at any error or instability without retrying. Save logs at 5/6. Skip external GLX. The ADB ZIP is an alternative to the APK. Avoid running two kits.

Source bbbedd60be44b8d2fe56d6a029904c9c064e247c on x540-lab-alpha6. Apply either the overlay or patch to Alpha 5 commit 1b5c621ede9f8ae55f6fc7b13bb0909aabbabfae. Driver files match Alpha 5 byte for byte. The original source, patches and standalone exp1.4 archive remain on the branch. This build used the completed Alpha 5 cross build and verified cached debs.

    ANDROID_HOME=/tmp/ref BRIDGE_CACHE=/tmp/bridge bash exp1.2/package-lab /tmp/m

Alpha 6 has host checks only. Host console warnings about X11 socket directory ownership are from a non-root test directory. Negative tests deliberately reject broken input and incomplete evidence. No hardware, desktop or performance claim for Alpha 6.
