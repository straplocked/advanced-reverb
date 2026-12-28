#!/usr/bin/env bash
# Captures the documentation images in docs/images.
#
# Runs the real editor + processor (tests/DocShotHost.cpp, target
# AdvancedReverbDocShotHost) on private Xvfb displays, feeds it a synthetic
# guitar and snare, drives the mouse with xdotool and grabs the screen with
# ImageMagick `import` (stills, at twice the size) and ffmpeg x11grab (GIFs).
#
# Usage: tools/capture_screenshots.sh [build-dir] [out-dir]
# Needs: a build with -DADVANCED_REVERB_BUILD_TESTS=ON, Xvfb, xdotool,
#        ImageMagick and ffmpeg.
set -euo pipefail
cd "$(dirname "$0")/.."
host="$(realpath "${1:-build}/tests/AdvancedReverbDocShotHost")"
out="${2:-docs/images}"
[ -x "$host" ] || { echo "missing $host (build target AdvancedReverbDocShotHost)"; exit 1; }
mkdir -p "$out"
work="$(mktemp -d)"
W=1000 H=660
trap 'rm -rf "$work"' EXIT

# Each capture has its own display, so that they can run side by side
session() {     # name scale scene -- commands in the function `script_<name>`
    local name=$1 scale=$2 display=$3
    mkdir -p "$work/$name"
    export DISPLAY=":$display" HOME="$work/$name" DOC_SHOT_SECONDS=90 DOC_SHOT_SCALE=$scale DOC_SHOT_APPLY="$work/$name/apply"
    cat > "$work/$name/scene"
    Xvfb "$DISPLAY" -screen 0 $((W * scale))x$((H * scale))x24 -nolisten tcp >/dev/null 2>&1 &
    local xvfb_pid=$!
    sleep 1
    "$host" "$work/$name/scene" >/dev/null 2>&1 &
    local host_pid=$!
    sleep 3
    xdotool mousemove $((500 * scale)) $((52 * scale)); sleep 0.2
    xdotool mousemove $((W * scale - 1)) $((101 * scale)); sleep 2.2      # out of the way; a chord has just been played
    "script_$name"
    kill $host_pid $xvfb_pid; wait $host_pid $xvfb_pid 2>/dev/null || true
}
still() { import -window root "$out/$1.png"; echo "  $out/$1.png"; }
record() {      # name seconds
    ffmpeg -loglevel error -y -f x11grab -draw_mouse 1 -framerate 12 -video_size ${W}x${H} -t "$2" -i "$DISPLAY" \
        -c:v libx264rgb -crf 0 -preset ultrafast "$work/$1.mkv" </dev/null &
    rec_name=$1 rec_pid=$!
    sleep 0.5
}
endrec() {
    wait $rec_pid
    ffmpeg -loglevel error -y -i "$work/$rec_name.mkv" \
        -vf "fps=12,scale=800:-1:flags=lanczos,split[a][b];[a]palettegen=max_colors=96:stats_mode=diff[p];[b][p]paletteuse=dither=none:diff_mode=rectangle" \
        "$out/$rec_name.gif" </dev/null
    echo "  $out/$rec_name.gif ($(du -h "$out/$rec_name.gif" | cut -f1))"
}
glide() { for i in $(seq 1 "$5"); do xdotool mousemove $(( $1 + ($3 - $1) * i / $5 )) $(( $2 + ($4 - $2) * i / $5 )); sleep 0.05; done; }
type_x() { echo $(( 47 + 82 * $1 )); }      # the button of a reverb type

script_main()    { still plugin-screenshot; }
script_tape()    { still tape; }
script_mini()    { still mini-view; convert "$out/mini-view.png" -crop 2000x740+0+0 +repage "$out/mini-view.png"; }
script_presets() { xdotool mousemove 1160 36 click 1; sleep 1.2; still presets; }

# Clicking through the types while the old tails ring out
script_types() {
    record reverb-types 11
    for t in 3 5 7 8 9 10 2; do xdotool mousemove "$(type_x $t)" 70 click 1; sleep 1.35; done
    endrec
}
# Press Freeze on a chord, let it stand, let go
script_freeze() {
    record freeze 9
    xdotool mousemove 782 431; sleep 1.0; xdotool click 1; sleep 4.5; xdotool click 1
    endrec
}
# Dragging the decay, then the highs, in the graph
script_decay() {
    record decay-drag 9
    local x=740 y=273
    xdotool mousemove $x $y; sleep 0.5; xdotool mousedown 1
    glide $x $y $((x + 130)) $y 25; sleep 1; glide $((x + 130)) $y $((x - 60)) $y 35; sleep 1; glide $((x - 60)) $y $x $y 20
    xdotool mouseup 1; xdotool mousemove 999 52
    endrec
}

echo "capturing:"
base=$((100 + RANDOM % 400))
printf 'mode=5\ndecay=6\nmix=50\nsize=65\nlow_cut=120\n'                 | session main 2 $((base + 1)) &
printf 'mode=9\ndecay=6\nmix=50\ntape_time=600\ntape_spacing=2\ndrive=35\ndiffusion=30\n' | session tape 2 $((base + 2)) &
wait
printf 'mode=8\ndecay=4\nmix=45\ncompact_mode=1\n'                        | session mini 2 $((base + 3)) &
printf 'mode=3\ndecay=3\nmix=40\n'                                       | session presets 2 $((base + 4)) &
wait
printf 'mode=2\ndecay=5\nmix=50\n'                                       | session types 1 $((base + 5)) &
printf 'mode=7\ndecay=6\nmix=50\n'                                       | session freeze 1 $((base + 6)) &
wait
printf 'mode=2\ndecay=3\nmix=50\n'                                       | session decay 1 $((base + 7))
echo "done"
