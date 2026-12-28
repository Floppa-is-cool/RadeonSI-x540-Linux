# SPDX-License-Identifier: MIT
# Run by su -c with validated assignments from LabProtocol. stdin contains data only.
set -eu
umask 077
export PATH=/system/bin:/system/xbin:/vendor/bin
unset LD_LIBRARY_PATH LD_PRELOAD
fail() { echo "STOP $2" >&2; exit "$1"; }
[ "$(id -u)" = 0 ] || fail 77 'Temporary root denied'
case "$sid" in ''|*[!0-9a-f]*) exit 2;; esac
[ "${#sid}" -eq 32 ] || exit 2
case "$stage" in info|buffers|offscreen|threads|bridge|x11|logs|cleanup) ;; *) exit 2;; esac
dir=/data/local/tmp/x540-app-$sid
node=/dev/dri/renderD$number
r=$dir/root
t=$r/opt/x540-test
model=$(getprop ro.product.model)
policy=$(getenforce)
echo "Device $model   SELinux $policy   uid $(id -u)"
case "$stage" in
 logs|cleanup) ;;
 *)
  case "$model" in SM-X520|SM-A566*) ;; *) fail 77 'Unsupported device';; esac
  [ "$policy" = Enforcing ] || fail 77 'Keep SELinux Enforcing'
  [ "$(uname -m)" = aarch64 ] || fail 77 'ARM64 kernel required'
  [ "$(cat /sys/fs/selinux/enforce)" = 1 ] || fail 77 'Cannot confirm enforcing mode'
  [ -c "$node" ] || { ls -lZ /dev/dri || :; fail 66 "Missing $node"; }
  ;;
esac
[ -d /data/local/tmp ] && [ -x /data/local/tmp ] || fail 77 'No access to temporary workspace'
if [ "$stage" = info ]; then
 mkdir -m 700 "$dir" || fail 75 'Cannot create private session'
 echo x540-disposable > "$dir/.owned"
elif [ "$stage" = cleanup ] && [ ! -e "$dir" ] && [ ! -L "$dir" ]; then
 echo 'CLEAN absent'
 exit 0
fi
[ ! -L "$dir" ] && cd -P "$dir" || fail 75 'Missing or unsafe session'
[ "$(pwd -P)" = "$dir" ] && [ "$(stat -c %u:%a .)" = 0:700 ] &&
 [ ! -L .owned ] && [ "$(cat .owned)" = x540-disposable ] && [ ! -L root ] ||
 fail 75 'Session identity mismatch'
boot=$(cat /proc/sys/kernel/random/boot_id)
[ -n "$boot" ] || fail 75 'Boot identity unavailable'
if [ "$stage" = logs ]; then
 for file in "$t"/logs/*; do
  [ -f "$file" ] && [ ! -L "$file" ] || continue
  echo "===== ${file##*/} ====="
  cat "$file"
 done
 echo 'LOGS end'
 exit 0
fi
if [ "$stage" = cleanup ]; then
 if [ -d .active ]; then
  [ -s boot ] && [ "$(cat boot)" != "$boot" ] || fail 75 'Busy or interrupted. Preserve logs and reboot before cleanup.'
  rmdir .active
 fi
 mkdir .active || fail 75 'Busy session'
 if grep -F "$dir/" /proc/self/mountinfo >/dev/null; then
  rmdir .active
  fail 75 'Refusing to delete mounted tree'
 else
  rc=$?
  [ "$rc" = 1 ] || fail 75 'Cannot verify mount state'
 fi
 # Only private, named items under the checked directory. Never follow external paths.
 rm -rf ./root
 rm -f ./bundle.tar ./base.gz ./payload.gz ./cookie ./.ready ./boot ./node
 rmdir .active
 rm -f ./.owned
 cd /
 rmdir "$dir"
 echo 'CLEAN done'
 exit 0
fi
if [ "$stage" = info ]; then
 echo "$boot" > boot
 echo "$node" > node
else
 [ -f .ready ] && [ "$(cat boot)" = "$boot" ] && [ "$(cat node)" = "$node" ] ||
 fail 75 'Boot or node changed. Export logs and clean up.'
fi
mkdir .active || fail 75 'Session already active or interrupted'
trap 'rm -f ./cookie; rmdir .active' EXIT
if [ "$stage" = info ]; then
 echo 'Receiving embedded Ubuntu Base and RadeonSI'
 cat >bundle.tar
 echo '@BUNDLE@  bundle.tar' | sha256sum -c -
 tar -xf bundle.tar
 rm -f bundle.tar
 echo '@BASE@  base.gz' | sha256sum -c -
 echo '@PAYLOAD@  payload.gz' | sha256sum -c -
 echo 'Extracting private ARM64 filesystem'
 mkdir -m 755 root
 (umask 022; tar -xzf base.gz -C root)
 mkdir -p "$t"
 tar -xzf payload.gz -C "$t"
 echo alpha6 > "$t/.disposable-bridge"
 rm -f base.gz payload.gz
 mkdir -p "$t/logs"
 {
  uname -srm
  for prop in ro.product.model ro.soc.model ro.build.version.release ro.build.version.security_patch ro.build.PDA ro.build.display.id ro.build.version.incremental; do
   echo "$prop=$(getprop "$prop")"
  done
  getenforce
  ls -lZ /dev/dri || :
  for entry in /sys/class/drm/renderD*/device; do
   [ -d "$entry" ] || continue
   echo "$entry driver=$(readlink "$entry/driver" || :)"
   grep '^DRIVER=' "$entry/uevent" || :
  done
 } > "$t/logs/android.txt" 2>&1
 cat "$t/logs/android.txt"
 echo ready >.ready
fi
echo '@INSIDE@  root/opt/x540-test/android.sh' | sha256sum -c -
echo '@HELPER@  root/opt/x540-test/mount-private' | sha256sum -c -
echo '@MANIFEST@  root/opt/x540-test/x540/SHA256SUMS' | sha256sum -c -
echo '@BRIDGE@  root/opt/x540-test/bridge/SHA256SUMS' | sha256sum -c -
auth=''
socket=''
if [ "$stage" = x11 ]; then
 if [ "$has_cookie" = 1 ]; then
  cat >cookie
  [ -s cookie ] || fail 78 'Empty Xauthority'
  auth=$dir/cookie
 fi
 candidate=/data/local/tmp/.X11-unix/X${display#:}
 if [ -S "$candidate" ] && [ ! -L "$candidate" ]; then socket=$candidate; fi
fi
export dir node stage display socket auth
export action=inside
lib=$r/usr/lib/aarch64-linux-gnu
echo "Entering isolated namespace for $stage on $node"
rc=0
"$lib/ld-linux-aarch64.so.1" --library-path "$lib" "$r/usr/bin/unshare" --mount --propagation private /system/bin/sh "$t/android.sh" || rc=$?
[ "$rc" = 0 ] || fail "$rc" "Namespace or $stage failed with exit $rc"
[ "$(cat "$t/logs/$stage.process-exit")" = 0 ] && [ "$(cat "$t/logs/$stage.exit")" = 0 ] || fail 65 'Missing proof of completion'
echo "CHECKED $stage"
