#!/system/bin/sh
# SPDX-License-Identifier: MIT
# Executed by tablet.py through one already-authorized temporary root session.
set -eu
umask 077
export PATH=/system/bin:/system/xbin:/vendor/bin
unset LD_LIBRARY_PATH LD_PRELOAD
[ "$(id -u)" = 0 ] || { echo "Temporary root required"; exit 77; }
model=$(getprop ro.product.model)
case "$model" in SM-X520|SM-A566*) ;; *) echo "Unsupported device"; exit 77;; esac
case "$action" in logs|cleanup) ;; *) [ "$(getenforce)" = Enforcing ] || { echo "SELinux Enforcing required"; exit 77; };; esac
case "$dir" in /data/local/tmp/x540-*) ;; *) exit 2;; esac
r=$dir/root
t=$r/opt/x540-test
if [ "$action" = setup ]; then
 mkdir -m 700 "$dir"
 echo x540-disposable > "$dir/.owned"
 mkdir -m 755 "$r"
 for item in base payload; do
  cp "$dir-$item.gz" "$dir/$item.gz"
 done
 cd "$dir"
 echo "$basehash  base.gz" | sha256sum -c -
 echo "$payloadhash  payload.gz" | sha256sum -c -
 (umask 022; tar -xzf base.gz -C root)
 mkdir -p "$t"
 tar -xzf payload.gz -C "$t"
 echo alpha6 > "$t/.disposable-bridge"
 mkdir -p "$t/logs"
 {
  uname -srm
  for prop in ro.product.model ro.soc.model ro.build.version.release ro.build.version.security_patch ro.build.PDA ro.build.display.id ro.build.version.incremental; do
   echo "$prop=$(getprop "$prop")"
  done
  getenforce || :
  ls -lZ /dev/dri || :
  for entry in /sys/class/drm/renderD*/device; do
   [ -d "$entry" ] || continue
   echo "$entry driver=$(readlink "$entry/driver" || :)"
   grep '^DRIVER=' "$entry/uevent" || :
  done
 } > "$t/logs/android.txt" 2>&1
 cat "$t/logs/android.txt"
 echo ready > "$dir/.ready"
 exit 0
fi
[ ! -L "$dir" ] && [ "$(stat -c %u:%a "$dir")" = 0:700 ] && [ "$(cat "$dir/.owned")" = x540-disposable ] || exit 2
if [ "$action" = cleanup ]; then
 if [ -e "$dir/.active" ] && [ -f "$dir/boot" ] && [ "$(cat "$dir/boot")" != "$(cat /proc/sys/kernel/random/boot_id)" ]; then
  rmdir "$dir/.active"
 fi
 [ ! -e "$dir/.active" ] || { echo 'Session busy or interrupted. Preserve logs and reboot before cleanup.'; exit 75; }
 [ ! -L "$r" ] || exit 2
 if grep -Fq "$dir/" /proc/self/mountinfo; then echo 'Refusing to delete mounted tree'; exit 75; fi
 rm -rf "$dir"
 exit 0
fi
if [ "$action" = logs ]; then
 for file in "$t"/logs/*; do
  [ -f "$file" ] || continue
  echo "===== ${file##*/} ====="
  cat "$file"
 done
 exit 0
fi
[ -f "$dir/.ready" ]
if [ "$action" != inside ]; then
 mkdir "$dir/.active" || { echo 'Session already active or interrupted'; exit 75; }
 trap 'rmdir "$dir/.active"' EXIT
 cat /proc/sys/kernel/random/boot_id > "$dir/boot"
 [ -c "$node" ] || { echo "Missing render node $node"; exit 66; }
 lib=$r/usr/lib/aarch64-linux-gnu
 export dir node stage display socket auth
 export action=inside
 # No mounts until unshare has successfully made propagation private.
 "$lib/ld-linux-aarch64.so.1" --library-path "$lib" "$r/usr/bin/unshare" --mount --propagation private /system/bin/sh "$t/android.sh"
 exit $?
fi
# Preparation runs only in the isolated mount namespace.
mkdir -p "$r/dev/dri" "$r/dev/shm" "$r/tmp/.X11-unix"
for dev in /dev/null /dev/zero /dev/random /dev/urandom "$node"; do
 touch "$r$dev"
done
if [ -n "$socket" ]; then
 [ -S "$socket" ] || { echo 'X socket unavailable'; exit 78; }
 touch "$r/tmp/.X11-unix/X${display#:}"
fi
if [ -n "$auth" ]; then
 [ -f "$auth" ]
 touch "$r/tmp/x540.auth"
fi
lib=$r/usr/lib/aarch64-linux-gnu
cd "$r"
rc=0
"$lib/ld-linux-aarch64.so.1" --library-path "$lib" "$t/mount-private" "$node" "$display" "$socket" "$auth" >"$t/logs/$stage.mount" 2>&1 || rc=$?
cat "$t/logs/$stage.mount"
[ "$rc" = 0 ] || exit "$rc"
echo "BEGIN chroot $stage"
exec "$lib/ld-linux-aarch64.so.1" --library-path "$lib" "$r/usr/sbin/chroot" "$r" /usr/bin/env -i PATH=/usr/bin:/bin HOME=/tmp LANG=C DISPLAY="$display" XAUTHORITY=/tmp/x540.auth X540_MODEL="$model" X540_NODE="$node" /bin/sh /opt/x540-test/validate "$stage"
