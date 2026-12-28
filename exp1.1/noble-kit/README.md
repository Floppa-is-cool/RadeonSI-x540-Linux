# X540 native RadeonSI experiment

Read REPORT.md before using the binary. The complete Mesa release archive and the ordered patches in patches/ constitute the driver source. Apply all three in order. The third patch specializes register emission for ARIEL and excludes other cards. JimVulkan.LICENSE covers the imported work.

## Rebuild on Debian 13 amd64

Use a fresh directory without whitespace on an x86-64 glibc host with GCC/G++, standard build tools, dpkg-deb, pkg-config, curl, patch, GNU tar, xz, binutils, Python 3.12 with pip in a virtual environment, and libraries needed by Debian's cross GCC, binutils, Wayland scanner, Flex and Bison. Allow about 5 GB of free space. No privileges needed. An active virtual environment avoids distro pip restrictions.

```sh
sha256sum --quiet -c SHA256SUMS
JOBS=4 ./build out
(cd out && ../tests/verify)
```

The build downloads the versioned Debian packages in packages.lock, checks each SHA256, extracts rather than installs them, and installs the pinned Python tools into out/py. The archive is included because a checkout of the upstream development branch is not interchangeable. Mirrors may retire package versions. The snapshot URL in fetch.py is a fallback. Build inputs are pinned, but host tools, paths, build IDs and archive timestamps can vary. The output is out/x540-arm64.tar.xz. The lock includes transitive development and host test packages. Only the runtime dependencies in x540/runtime.txt are bundled with Mesa.

For the host software control only, run `(cd out && ../tests/host-control)` with the host's GL, EGL, X11, software Mesa, Xvfb dependencies and local Unix socket access. This compiles a separate test-only binary. The ARM64 device executable never sets HOST_CONTROL. QEMU user mode runs ARM64 tests on the build host only.

For a separate offset audit, download gc_10_4_0_offset_m2.h from the revision and directory in REPORT.md. Run `python3 tests/registers.py gc_10_4_0_offset_m2.h out/mesa-26.1.0/src/amd/common/ac_titan_kmap.h`. Compare its hash and results with evidence/registers.log. The licensed SGPU UAPI header is included in tests. verify normalizes its DRM include path for userspace. evidence/ contains actual outputs, including deliberate failures.
