#!/bin/sh

# Adapted from Kobalt's Kindle launcher (MIT, see LICENSE.kobalt).
# The scriptlet and KPM run this wrapper. The supervisor survives both its caller and an app crash.
set -eu
APP_DIR=$(CDPATH='' cd "$(dirname "$0")/.." && pwd -P)
# Reject other ABIs before the supervisor stops any stock service.
serial=''
IFS= read -r serial < /proc/usid || [ -n "$serial" ]
KOBALT_KINDLE_DISPLAY_PROFILE=$(sh "$APP_DIR/launcher/check-model.sh" "$serial") || exit 1
export KOBALT_KINDLE_DISPLAY_PROFILE
unset serial

# Trace a stock dynamically linked program. Both loader paths can exist on one Kindle.
loader=$(LD_TRACE_LOADED_OBJECTS=1 /usr/bin/lipc-get-prop | awk '
    $1 == "/lib/ld-linux-armhf.so.3" || $1 == "/lib/ld-linux.so.3" { print $1 }
')
if [ "$loader" != /lib/ld-linux-armhf.so.3 ]; then
    echo 'Scrabble Dict needs a hard-float Kindle.' >&2
    exit 1
fi
runtime=$APP_DIR
if [ "$(uname -s)" != Linux ] || [ ! -x "$loader" ]; then
    echo "Scrabble Dict requires Kindle Linux with $loader." >&2
    exit 1
fi
if [ -e /var/local/system/userpasswdenabled ]; then
    echo 'Scrabble Dict cannot run with the Kindle passcode enabled.' >&2
    exit 1
fi
[ -x "$runtime/bin/scrabble-dict" ] || { echo 'Scrabble Dict executable is missing.' >&2; exit 1; }
[ -x "$runtime/bin/preflight" ] || { echo 'Kindle device check is missing.' >&2; exit 1; }
[ -x "$runtime/bin/power-bridge" ] || { echo 'Kindle power bridge is missing.' >&2; exit 1; }
[ -f "$APP_DIR/launcher/supervisor.sh" ] || exit 1
sh "$APP_DIR/launcher/check-storage.sh" "$APP_DIR" || exit 1
for tool in status start stop nohup usleep readlink ps grep umount lipc-get-prop lipc-set-prop; do
    command -v "$tool" >/dev/null || { echo "Required Kindle command missing: $tool" >&2; exit 1; }
done

# Limit the bundled library search path to the packaged binaries.
if ! LD_LIBRARY_PATH="$runtime/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}" \
    "$loader" --list "$runtime/bin/scrabble-dict" >/dev/null; then
    echo 'The Kindle runtime cannot load Scrabble Dict.' >&2
    exit 1
fi
LD_LIBRARY_PATH="$runtime/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}" \
    "$runtime/bin/preflight" "$KOBALT_KINDLE_DISPLAY_PROFILE" || exit 1

# A stale lock is kept after an uncatchable supervisor failure. Do not start a
# second reader over a UI whose ownership needs to be checked first.
RUN_DIR=/var/tmp/scrabble-dict-kindle
mkdir -p "$APP_DIR/logs"
if ! mkdir "$RUN_DIR" 2>/dev/null; then
    message="Scrabble Dict is running, or its previous supervisor failed. Inspect $RUN_DIR before removing it."
    printf '%s: %s\n' "$(date -u +%FT%TZ)" "$message" >>"$APP_DIR/logs/launcher.log" || :
    echo "$message" >&2
    exit 1
fi
trap 'rm -f "$RUN_DIR/supervisor.sh" "$RUN_DIR/power-bridge" "$RUN_DIR/repaint"; rmdir "$RUN_DIR" 2>/dev/null || :' EXIT
chmod 700 "$RUN_DIR"
if ! cp "$APP_DIR/launcher/supervisor.sh" "$RUN_DIR/supervisor.sh"; then
    rmdir "$RUN_DIR"
    exit 1
fi
cp "$runtime/bin/power-bridge" "$RUN_DIR/power-bridge"
chmod 700 "$RUN_DIR/power-bridge"
if ! command -v xrefresh >/dev/null && [ -x "$runtime/bin/repaint" ]; then
    cp "$runtime/bin/repaint" "$RUN_DIR/repaint"
    chmod 700 "$RUN_DIR/repaint"
fi
# Keep the supervisor and its open files on system storage. USB export must
# not depend on a shell or log descriptor inside /mnt/us.
cd /
nohup sh "$RUN_DIR/supervisor.sh" "$APP_DIR" "$RUN_DIR" "$runtime" "$@" >>"$RUN_DIR/launcher.log" 2>&1 </dev/null &
trap - EXIT
echo "Scrabble Dict supervisor started: $!"
