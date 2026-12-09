#!/usr/bin/env bash
# Renders the README showcase GIFs from the engine itself (no screen capture):
#   docs/demo.gif     a scripted session over a mock UI: idle, movement, hover,
#                     click, hold, release, text, grab, drag, loading
#   docs/gallery.gif  every cursor shape's idle loop
# Needs: ImageMagick (magick), ffmpeg, fontconfig. Run via `make gifs`.
set -euo pipefail
here="$(cd "$(dirname "$0")/.." && pwd)"
cd "$here"

TOOL="${TOOL:?set TOOL to the preview binary}"
TITLE="${TITLE:?set TITLE}"
SIZE="${SIZE:-44}"
W=640 H=360

font() { fc-match -f '%{file}' "$1"; }
SANS="$(font 'sans')"
BOLD="$(font 'sans:bold')"

tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
mkdir -p docs

# --- demo -----------------------------------------------------------------
# the mock UI: the same rectangles as the zones in tools/showcase.inc
magick -size ${W}x${H} xc:'#16131d' \
  -font "$BOLD" -pointsize 19 -fill '#f1ecf7' -annotate +24+38 "$TITLE" \
  -font "$SANS" -pointsize 13 -fill '#8d8499' -annotate +24+60 "a live Hyprland cursor: every frame is drawn as you use it" \
  -fill '#2c2439' -stroke '#4a3d5e' -strokewidth 2 -draw "roundrectangle 60,110 250,170 12,12" \
  -fill '#efebe5' -stroke '#cfc8bf' -draw "roundrectangle 330,110 590,170 8,8" \
  -fill '#21303f' -stroke '#3a5066' -draw "roundrectangle 60,220 250,310 12,12" \
  -fill '#1f1a28' -stroke '#3b3249' -draw "roundrectangle 330,220 590,310 12,12" \
  -stroke none -font "$BOLD" -pointsize 15 \
  -fill '#f1ecf7' -annotate +105+146 'Hover / click me' \
  -fill '#d6e6f5' -annotate +118+270 'Drag me' \
  -fill '#b7adc4' -annotate +350+270 'Working...' \
  -font "$SANS" -fill '#8f877d' -annotate +348+146 'Type something here' \
  -fill '#0e0c13' -draw "rectangle 0,326 $W,$H" \
  -depth 8 rgba:"$tmp/bg.rgba"

"$TOOL" demo "$tmp/bg.rgba" $W $H "$tmp/demo" --size "$SIZE"
while read -r n cap; do
  f="$tmp/demo/$(printf 'f%03d.png' "$n")"
  magick "$f" -font "$BOLD" -pointsize 15 -fill '#ffd27a' -annotate +24+349 "$cap" "$f"
done <"$tmp/demo/captions.txt"
ffmpeg -loglevel error -y -framerate 20 -i "$tmp/demo/f%03d.png" \
  -vf "split[a][b];[a]palettegen=max_colors=192:stats_mode=full[p];[b][p]paletteuse=dither=sierra2_4a" \
  -loop 0 docs/demo.gif

# --- gallery --------------------------------------------------------------
"$TOOL" gallery "$tmp/gal" --size "${GSIZE:-38}" --frames 30
read -r GW GH <"$tmp/gal/size.txt"
args=()
while read -r cx cy name; do
  args+=(-annotate "+$((cx - ${#name} * 7 / 2))+$((cy + 5))" "$name")
done <"$tmp/gal/labels.txt"
magick -size "${GW}x${GH}" xc:none -font "$SANS" -pointsize 12 -fill '#a79fb3' "${args[@]}" "$tmp/labels.png"
ffmpeg -loglevel error -y -framerate 10 -i "$tmp/gal/f%03d.png" -i "$tmp/labels.png" \
  -filter_complex "[0][1]overlay,split[a][b];[a]palettegen=max_colors=192:stats_mode=full[p];[b][p]paletteuse=dither=sierra2_4a" \
  -loop 0 docs/gallery.gif

ls -la docs/*.gif
