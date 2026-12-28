#!/usr/bin/env bash
# Captures the documentation images in docs/images.
#
# Runs the real editor + processor (tests/DocShotHost.cpp, target
# AdvancedReverbDocShotHost) on a private Xvfb display, feeds it a
# synthetic snare mic with bleed, drives the mouse with xdotool and grabs
# the screen with ImageMagick `import` (stills) and ffmpeg x11grab (GIFs).
#
# Usage: tools/capture_screenshots.sh [build-dir] [out-dir]
# Needs: a build with -DADVANCED_REVERB_BUILD_TESTS=ON (then
#        `cmake --build <build-dir> --target AdvancedReverbDocShotHost`),
#        Xvfb, xdotool, ImageMagick and ffmpeg.
set -euo pipefail
cd "$(dirname "$0")/.."
host="${1:-build}/tests/AdvancedReverbDocShotHost"
out="${2:-docs/images}"
[ -x "$host" ] || { echo "missing $host (build target AdvancedReverbDocShotHost)"; exit 1; }
mkdir -p "$out"
work="$(mktemp -d)"
W=960 H=620

export DISPLAY=:$((90 + RANDOM % 100)) HOME="$work" DOC_SHOT_SECONDS=120
export DOC_SHOT_APPLY="$work/apply.scene"
Xvfb "$DISPLAY" -screen 0 ${W}x${H}x24 -nolisten tcp >/dev/null 2>&1 &
xvfb_pid=$!
host_pid=
trap 'kill $host_pid $xvfb_pid 2>/dev/null || true; rm -rf "$work"' EXIT
sleep 1

park() { xdotool mousemove $((W - 1)) 45; }
start() { "$host" "$1" >/dev/null 2>&1 & host_pid=$!; sleep 4; }
stop() { kill $host_pid; wait $host_pid 2>/dev/null || true; host_pid=; }
apply() { cat > "$work/apply.tmp"; mv "$work/apply.tmp" "$DOC_SHOT_APPLY"; sleep 0.6; }
shot() { park; sleep "${2:-1.5}"; import -window root "$out/$1.png"; echo "  $out/$1.png"; }
record() {
    rec_name=$1
    ffmpeg -loglevel error -y -f x11grab -framerate 12 -video_size ${W}x${H} -t "$2" -i "$DISPLAY" \
        -c:v libx264rgb -crf 0 -preset ultrafast "$work/$1.mkv" &
    rec_pid=$!
    sleep 0.3
}
endrec() {
    wait $rec_pid
    ffmpeg -loglevel error -y -i "$work/$rec_name.mkv" \
        -vf "fps=12,scale=800:-1:flags=lanczos,split[a][b];[a]palettegen=max_colors=96:stats_mode=diff[p];[b][p]paletteuse=dither=none:diff_mode=rectangle" \
        "$out/$rec_name.gif"
    echo "  $out/$rec_name.gif ($(du -h "$out/$rec_name.gif" | cut -f1))"
}
glide() { for i in $(seq 1 "$5"); do xdotool mousemove $(( $1 + ($3 - $1) * i / $5 )) $(( $2 + ($4 - $2) * i / $5 )); sleep 0.05; done; }

# Tab buttons sit in the middle of the window, at the top of the bottom panel
tab() { xdotool mousemove $(( W / 2 - 80 + 80 * $1 )) "$2" click 1; park; sleep 1; }
BASIC_Y=434             # tab bar with the low panel
SIDECHAIN_Y=304         # and with the high one

HISTORY_LINE_Y=128      # -14 dB in the scrolling display

cat > "$work/main.scene" <<'S'
threshold=-14
ratio=20
range=48
attack=0.5
hold=60
release=180
sc_lc_on=1
sc_lc_freq=120
sc_lc_slope=2
sc_band_freq=200
sc_band_gain=6
sc_band2_freq=2500
sc_band2_gain=-4
sc_band2_q=1.6
sc_hc_on=1
sc_hc_freq=7000
S

echo "capturing:"
start "$work/main.scene"
shot plugin-screenshot 2
tab 1 $BASIC_Y;     shot advanced-tab
tab 2 $BASIC_Y;     shot sidechain-tab

# Dragging the line where the gate opens down into the bleed and back
tab 0 $SIDECHAIN_Y
record threshold-drag 8
sleep 1
line_x=560 line_y=$HISTORY_LINE_Y
xdotool mousemove $line_x $line_y; sleep 0.4; xdotool mousedown 1
glide $line_x $line_y $line_x $((line_y + 135)) 30; sleep 1.5
glide $line_x $((line_y + 135)) $line_x $line_y 25; xdotool mouseup 1; park
endrec
tab 2 $BASIC_Y

# Moving a band while the gate works
record sidechain-eq 6
sleep 0.5
dot_x=600 dot_y=472
xdotool mousemove $dot_x $dot_y; sleep 0.4; xdotool mousedown 1
glide $dot_x $dot_y $((dot_x - 130)) $((dot_y - 60)) 25; sleep 0.4
glide $((dot_x - 130)) $((dot_y - 60)) $((dot_x + 60)) $((dot_y + 40)) 30; sleep 0.4
glide $((dot_x + 60)) $((dot_y + 40)) $dot_x $dot_y 20; xdotool mouseup 1; park
endrec

# Pulses in the tempo of the song
apply <<'S'
host_sync=1
sync_div=3
threshold=-20
ratio=10
hold=0
attack=2
release=60
S
record host-sync 5
endrec
shot host-sync
stop

echo "compact_mode=1" >> "$work/main.scene"
start "$work/main.scene"
xdotool mousemove 5 $((H - 5)); sleep 2         # below the small window
import -window root "$out/compact-mode.png"
convert "$out/compact-mode.png" -crop ${W}x270+0+0 +repage "$out/compact-mode.png"

echo "done"
