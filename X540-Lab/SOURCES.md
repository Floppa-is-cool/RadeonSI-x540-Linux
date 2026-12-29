Alpha 11.1 uses the [Alpha 10 exp1.6 driver](../releases/x540-lab-alpha10/) unchanged, the Alpha 6 Ubuntu Base, namespace helper, Xvfb, xkbcomp, X keyboard data, session script and OneLinux-FE frames converter. The pinned X server packages are in [ubuntu.lock](../bridge/ubuntu.lock). The APK carries their notices in bridge/notices. The converter, header, original license and notice are preserved in [native18](../bridge/native18/). New scene code and adaptations of the Alpha 6 bridge are under [MIT](LICENSE). The host-only negative controls stay outside the APK.

Alpha 10 extends the same image format selection to a 256×256 view in exp1.6 patch 0009. The offline 3D and X11 prototype uses the existing bridge session script. Its host-only program is excluded from the APK.

Alpha 9 adds exp1.5 patch 0008 and a descriptor control to the exp1.4 series. The GFX11 image format comparison was informed by JimVulkan RadeonSI v2.3.0, src/amd/common/ac_gpu_info.c and ac_descriptors.c. Mesa 26.1.0 supplies the format tables. See ../scale/README.md for scope.

# Version pins, provenance and component licenses

The new Linux build and validation work uses the MIT terms in LICENSE. Original works retain their licenses. The distribution is a private alpha for review.

| Input | Exact reference | Role and terms |
|---|---|---|
| RadeonSI-x540-Linux | [e10eb86](https://github.com/Floppa-is-cool/RadeonSI-x540-Linux/tree/e10eb86624ba01696e63cd34a7f99c0dd03ed6d6) | Driver review patch base. The preserved local exp1.1 driver supplies the Mesa patch series. |
| Mesa | [26.1.0 pristine source](https://archive.mesa3d.org/mesa-26.1.0.tar.xz) SHA-256 `a5095e6dc2986c78f0cef4c5555dc803e93b6bfe5670e991f9e8bd49395bae19` | Mesa authors, predominantly MIT. Per-file headers, docs/license.rst and licenses/ in the archive govern, including AMD and AddrLib code. |
| JimVulkan | [mesa-unified-drivers a5010bb](https://github.com/JimVulkan/mesa-unified-drivers/tree/a5010bb447ae34e697cb917c2d387272063e9fd8) and [radv-xclipse 1fb017b](https://github.com/JimVulkan/radv-xclipse/tree/1fb017bd6fd0509b82f08463b89b53d05409b35f) | MIT, see JimVulkan.LICENSE. Patch 0003 adapts RadeonSI state and shader changes, kernel register map and 530 initial context table. No Vulkan library is linked. |
| JimVulkan RadeonSI | [v2.3.0](https://github.com/JimVulkan/radeonsi-xclipse/releases/tag/v2.3.0) at [de14709](https://github.com/JimVulkan/radeonsi-xclipse/tree/de14709fcdbb948d0fd302f075e1dc919122e4ac) | Comparative review of Android 530/920 logic. No Android WSI, gralloc or binary taken. |
| OneiOS | [A56 documentation](https://github.com/akshaynexus/OneiOS/blob/663d8539c8da5ab307489a5d1e69324bf86ccffe/docs/a56-gpu.md), [0007](https://github.com/akshaynexus/OneiOS/blob/663d8539c8da5ab307489a5d1e69324bf86ccffe/userland/metal-amd/patches/mesa/0007-amdgpu-xclipse540.patch), [v0.1.55 report](https://github.com/akshaynexus/OneiOS/issues/98#issuecomment-7316834411) | Research credit to akshaynexus, contributors and the tester. Patch SHA-256 `87857a2830f78abf4e6f3d75a2b4a4ead3c2d58465c3cc472ef5c36033e03ea9`. Identity and screen profile evidence only. |
| A56 SGPU | [313hy05u53r3551 tree](https://github.com/313hy05u53r3551/android_kernel_samsung_a56x/tree/67c736450982a6ddef7495f06b20a12884d2c282/exynos/external-modules/sgpu) | tests/sgpu_drm.h retains its AMD and other contributors' permissive license. Kernel implementation used for comparison only. |
| Tab S10 FE SGPU | [Flopster101 tree](https://github.com/Flopster101/android_kernel_samsung_gts10fewifi/tree/a869f1f9962cc28203c9014bc9ec966911122dab) | Kernel and device tree review. See evidence/*-sources.sha256. No kernel module included. |
| OneLinux-FE | [native18 6ef3f8a](https://github.com/Floppa-is-cool/OneLinux-FE/tree/6ef3f8a025f16aa57cf968206961c14506338ae9/native18) | Separate integration patch under the project's existing terms, see native18/LICENSE, NOTICE and CREDITS.md. Keep its Gala shader license files. |
| OneOS | [crisazas b7d4664](https://github.com/crisazas/OneOS/tree/b7d466449c9e3e6f40124d1541b2a5a5888d6b57) | Linux-on-Android project lineage. Its KGSL/desktop assumptions are outside the SGPU implementation. |

## Toolchain and redistributable libraries

The cross build uses GCC 14.2 and binutils 2.44, Ubuntu Noble libc6 and libc6-dev 2.39-0ubuntu8 and linux-libc-dev 6.8.0-31.31. Exact package URLs, versions and SHA-256 values are defined by fetch.py, packages.lock, build-noble and noble.lock. Python tools are version-pinned in requirements.txt. QEMU user mode and Xvfb are build-host test dependencies only. The diagnostic controller retrieves Canonical [Ubuntu Base 24.04.5 ARM64](https://cdimage.ubuntu.com/ubuntu-base/releases/24.04/release/ubuntu-base-24.04.5-base-arm64.tar.gz), SHA-256 `a91d5a93010193712d346d761372b7c9db6dfcf093893161c64ca107f05914f2`. The chroot supplies glibc and loader.

The binary carries 25 private, unmodified non-glibc libraries. [runtime.txt](runtime.txt) maps each SONAME to a Debian package and version. The corresponding x540/notices/PACKAGE.copyright files include author notices, terms and upstream information. x540/notices/common-licenses/ supplies the referenced Debian license texts.

| Runtime components | Terms to consult |
|---|---|
| libdrm2 and libdrm-amdgpu1 2.4.124-2 | MIT-style libdrm terms |
| libX11, X11-xcb, Xau, Xdmcp, Xext, Xxf86vm, xshmfence, XCB core and DRI3, GLX, Present, RandR, SHM, Sync, XFixes | Individual X.Org and XCB permissive notices |
| Wayland client, libffi and Expat | X11, libffi and Expat/MIT terms respectively |
| zlib and zstd | Zlib and zstd BSD/GPL alternatives. Consult the package notices for individual files. |
| libelf1t64 | elfutils library LGPL terms and individual component exceptions |
| libgcc-s1 and libstdc++6 | GCC terms including the GCC Runtime Library Exception where applicable |

Consult [Debian Sources](https://sources.debian.org/) or [Debian Snapshot](https://snapshot.debian.org/) for matching source packages by version, including [elfutils 0.192-4](https://sources.debian.org/src/elfutils/0.192-4/). The full driver source distribution contains Mesa, the Linux modifications and the kit. It does not mirror all third-party toolchain and dependency sources. Before public redistribution, supply corresponding source for any components that require it and review third-party notices. No public release was made.
