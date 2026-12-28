# RadeonSI Xclipse 540 continuation

This branch preserves the corrected exp1.1 Noble build kit, four Mesa patches, pinned Mesa 26.1.0 source archive, dependency locks, C probes, validation scripts and the existing Android Lab releases. OneLinux-FE has its own repository. The native driver never needs Metal, XNU or virtio transport. Its user-space libraries stay under a private prefix.

## What has been observed

The target is Galaxy Tab S10 FE SM-X520, CP2A.260605.016.X520XXUBDZJA, Android 17 / One UI 9, arm64, September 2026 security patch. Earlier device diagnostics identified Samsung SGPU on renderD128, Exynos display on card1, and Xclipse 540 through Android ANGLE. These readings do not establish native RadeonSI support. The exp1.1 gate matches the raw revision model in X520XXU1AYC5 sources. Current kernel behavior still needs to be measured.

The existing Alpha 2 release records the first known Alpha 1 failure as Device or resource busy while mounting /proc, before START info. The original tablet transcript is unavailable in this archive. Alpha 2 changes namespace setup to explicit bind/remount operations and records the failing syscall and errno. Its STOP lines are simulated host failures. There is no Alpha 2 tablet transcript here. No hardware pass is recorded for info, buffer sharing, synchronization, offscreen shader execution, X11 or scanout. Last confirmed standalone app and source are in releases/x540-lab-alpha2. Preserve its signing identity privately if in-place updates are needed.

## Rebuild on an x86-64 Linux host

From exp1.1, verify the tracked sources. Build in a new directory without spaces and allow at least 5 GiB. See noble-kit/README.md for the host tools and validation/loader-check for loader inspection. Package repository access is required when the caches are absent.

```sh
sha256sum --quiet -c SHA256SUMS
kit=$(pwd -P)
mkdir -p ../build-exp11
cd ../build-exp11
JOBS=4 bash "$kit/validation/build-noble" "$kit/noble-kit"
```

The build verifies the pinned Mesa archive and package hashes, applies patches 0001–0004 in order and runs tests/verify. The contents of the old source kit were verified against the uploaded ZIP and its pinned Mesa digest. The archive is not rebuilt byte for byte by this handoff. The standalone ADB test scripts are under validation/testkit. The exact original payload remains in the private validation ZIP identified below. To make a new kit, copy validation/ to a writable working directory and run bash validation/make-payload PATH, where PATH contains the newly built x540 directory. Verify the generated hashes. Do not mix the original payload with new digests.

For the Android Lab, extract releases/x540-lab-alpha2/X540-Lab-alpha2-source.zip into a clean directory, enter X540-Lab and set ANDROID_HOME to Android platform 35 revision 2 and build tools 35.0.0. Use JDK 21. Put the verified release APK alongside the extracted README and run:

```sh
python3 unpack-input.py X540-Lab-alpha2.apk
bash build-apk
bash test
```

The packaged validation ZIP in that source bundle differs from the original ADB ZIP. The Android Lab adds the namespace helper while pinning the same exp1.1 driver manifest. Never interchange the two payload pins. SDK and Ubuntu archive URLs and hashes are in SDK.sha256 and SOURCES.md. Keep signing keys, passwords, Xauthority data and raw private logs out of Git.

## Next device session

For the owner-authorized device test, use Alpha 2 with existing temporary root and SELinux enforcing. Follow the Alpha 2 guide. Start with **Run device info**, export the transcript even on failure, and stop for review. If the mount fails again, preserve operation and errno. If info starts, compare kernel identity, raw chip and external revisions, GFX rings, GB_ADDR_CONFIG and firmware queries before changing the Mesa profile. A read-only identity pass does not authorize the buffer or draw stages. After reviewed passes, the buffer test is followed by a separate offscreen draw and then optional X11. Never automatically retry a failure or hang. Stock OneLinux-FE Xvfb has no SGPU DRI3 provider. Read the six upstream links and engineering notes in OneLinux-FE native18/X540-ALPHA.md before importing fixes across models.

Private standalone validation copy, SHA-256 `da101cee3a847b1eef49a0f4bde64e21ffd6001b3fb511280c5000a5b7b3469f`. Save an independent copy to retain it beyond the Cloud preview. The corresponding script sources are kept here. No additional public binary release was made. [Validation ZIP](https://d8ddc6fb91f08191ab16ffec2302786b--3000--preview.chatgpt.site/x540-validation)
