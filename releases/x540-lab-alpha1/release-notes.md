X540 Lab is an experimental Android diagnostic app for the Galaxy Tab S10 FE (SM-X520) and Galaxy A56 (SM-A566). It bundles the native RadeonSI exp1.1 driver and Ubuntu ARM64 environment and uses existing temporary root to run individually gated device, buffer, shader/fence/pixel and X11 tests.

**Alpha status:** The APK was built and tested offline. It has not been run on a physical Samsung device, and hardware acceleration is unverified. A GPU fault may freeze Android. Save work before testing, keep SELinux enforcing and stop after the first failed or hung test.

Install the APK, run **Device info**, and export the log for review before continuing. Read X540-Lab-guide.md for requirements and cleanup. The package is independently signed for this alpha. SHA256SUMS lists the download checksums.

The release tag points to the repository's existing commit. The app source is provided in X540-Lab-source.zip and the separate patch. The full native driver source and reproducible patches are in the earlier driver source bundle, not this repository commit.
