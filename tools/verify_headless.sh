#!/usr/bin/env bash
# Headless verification harness for tod_native (Xvfb + llvmpipe + GDB intro skip).
#
# Produces a real frontend -> menu -> mission run without waiting through the
# intro cutscenes: each MoviePlayer::PlayWithStopEventAllocated breakpoint sets
# the Bink handle's reported frame count to 3 so the player hits end-of-stream
# after ~3 frames and fires its normal stop events. Nothing is written to disk
# and no build carries the shortcut -- real runs still play the full intros.
#
# Usage: tools/verify_headless.sh [--seconds N] [--keys "Return Return"] [-- ENV=VAL ...]
#
# Requirements: gdb, Xvfb, xdotool (and a game dir with blocks.naz).
set -euo pipefail

ROOT=$(cd "$(dirname "$0")/.." && pwd)
ENGINE=${TOD_NATIVE:-$ROOT/build/tod_native}
GAME=${TOD_GAME_DIR:-/mnt/usb_hdd/Tod_recomp/Program Files/Eidos/Total Overdose}
OUT=${TOD_VERIFY_LOG:-/tmp/opencode/verify_run.log}
SECONDS_TO_RUN=${TOD_VERIFY_SECONDS:-150}
KEYS=${TOD_VERIFY_KEYS:-"Return:25 Return:6"}
DISPLAY_NUM=${TOD_VERIFY_DISPLAY:-:99}
# Extra engine arguments, e.g. TOD_VERIFY_ARGS="--mission MM010_ErnestoCruz" to
# launch a mission directly instead of driving the frontend menus.
EXTRA_ARGS=${TOD_VERIFY_ARGS:-}

for tool in gdb Xvfb xdotool; do
    command -v "$tool" >/dev/null || { echo "missing $tool" >&2; exit 1; }
done
[[ -x $ENGINE ]] || { echo "build tod_native first: $ENGINE" >&2; exit 1; }
[[ -f $GAME/blocks.naz ]] || { echo "no blocks.naz in game dir: $GAME" >&2; exit 1; }

if ! xdpyinfo -display "$DISPLAY_NUM" >/dev/null 2>&1; then
    Xvfb "$DISPLAY_NUM" -screen 0 1280x720x24 >/tmp/opencode/xvfb.log 2>&1 &
    echo $! >/tmp/opencode/xvfb.pid
    for _ in $(seq 40); do xdpyinfo -display "$DISPLAY_NUM" >/dev/null 2>&1 && break; sleep .25; done
fi

gdbscript=$(mktemp /tmp/opencode/introskip.XXXX.gdb)
cat >"$gdbscript" <<'GDB'
set pagination off
set confirm off
break MoviePlayer::PlayWithStopEventAllocated
commands
silent
if MoviePlayer::BinkHandle != 0
  set MoviePlayer::BinkHandle->Frames = 3
end
continue
end
run
GDB

mkdir -p "$(dirname "$OUT")"
(
    cd "$GAME"
    DISPLAY="$DISPLAY_NUM" SDL_AUDIODRIVER=dummy LIBGL_ALWAYS_SOFTWARE=1 \
        SDL_VIDEODRIVER=x11 timeout "$SECONDS_TO_RUN" \
        gdb -nx -batch -x "$gdbscript" --args "$ENGINE" --engine $EXTRA_ARGS
) >"$OUT" 2>&1 &
runner=$!

# Bare Xvfb has no window manager, so nothing owns _NET_ACTIVE_WINDOW and
# synthetic keys go nowhere until the window is focused explicitly. Focus it,
# then send the confirm presses once the intros have ended.
for _ in $(seq 240); do
    if grep -qa "end of stream" "$OUT" 2>/dev/null; then break; fi
    sleep .5
done
sleep 2
win=$(DISPLAY=$DISPLAY_NUM xdotool search --name "Total Overdose" 2>/dev/null | tail -1 || true)
if [[ -n $win ]]; then
    DISPLAY=$DISPLAY_NUM xdotool windowfocus --sync "$win" || true
    for spec in $KEYS; do
        key=${spec%%:*}; delay=${spec##*:}
        sleep "$delay"
        DISPLAY=$DISPLAY_NUM xdotool key --delay 120 "$key" || true
        echo "sent $key" >&2
    done
else
    echo "engine window not found; no keys sent" >&2
fi

wait $runner || true
echo "log: $OUT"
echo "intro movies skipped: $(grep -ca 'end of stream' "$OUT" 2>/dev/null || echo 0)"
rm -f "$gdbscript"
