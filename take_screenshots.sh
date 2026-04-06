#!/usr/bin/env bash
# Screenshots: each screen, each platform.
# Run from the project root after `pebble build`.

set -euo pipefail

PROJ="/Users/chris/Library/Mobile Documents/com~apple~CloudDocs/hobby/pebblifx"
OUT="$PROJ/screenshots"
mkdir -p "$OUT"

if [[ $# -gt 0 ]]; then
  PLATFORMS=("$@")
else
  PLATFORMS=(aplite basalt chalk diorite emery flint gabbro)
fi

btn()  { pebble emu-button click "$@" 2>/dev/null; }
shot() { pebble screenshot "$OUT/$1" --no-open 2>/dev/null && echo "  -> $1"; }
wait_ms() { sleep "$(echo "scale=3; $1/1000" | bc)"; }

for PLATFORM in "${PLATFORMS[@]}"; do
  echo ""
  echo "=== $PLATFORM ==="

  # Kill any previous emulator and start fresh
  pebble kill 2>/dev/null || true
  sleep 1

  # Install launches the emulator
  if ! PEBBLE_EMULATOR=$PLATFORM pebble install 2>/dev/null; then
    echo "  SKIP: emulator not supported"
    continue
  fi
  sleep 4   # wait for app to fully load

  # ── 1. Main window: Brightness active (default state)
  PEBBLE_EMULATOR=$PLATFORM shot "${PLATFORM}_1_main_brightness.png"

  # ── 2. Main window: Warmth active
  PEBBLE_EMULATOR=$PLATFORM btn select
  wait_ms 400
  PEBBLE_EMULATOR=$PLATFORM shot "${PLATFORM}_2_main_warmth.png"

  # Press select again to get back to brightness active for consistent state
  PEBBLE_EMULATOR=$PLATFORM btn select
  wait_ms 200

  # ── 3. Actions menu (long-press select, 800ms)
  PEBBLE_EMULATOR=$PLATFORM btn select --duration 800
  wait_ms 600
  PEBBLE_EMULATOR=$PLATFORM shot "${PLATFORM}_3_actions_menu.png"

  # ── 4. No-token / target picker: press select on "Select Target"
  PEBBLE_EMULATOR=$PLATFORM btn select
  wait_ms 1200   # give JS time to respond
  PEBBLE_EMULATOR=$PLATFORM shot "${PLATFORM}_4_target_or_notoken.png"

  # Back to main
  PEBBLE_EMULATOR=$PLATFORM btn back
  wait_ms 400

  # ── 5. Color window: long-press select → down to "Color Mode" → select
  PEBBLE_EMULATOR=$PLATFORM btn select --duration 800
  wait_ms 600
  PEBBLE_EMULATOR=$PLATFORM btn down
  wait_ms 300
  PEBBLE_EMULATOR=$PLATFORM btn select
  wait_ms 500
  PEBBLE_EMULATOR=$PLATFORM shot "${PLATFORM}_5_color_picker.png"

  # Back to main
  PEBBLE_EMULATOR=$PLATFORM btn back
  wait_ms 400

  # ── 6. Main window showing color mode (select Red from color picker)
  PEBBLE_EMULATOR=$PLATFORM btn select --duration 800
  wait_ms 600
  PEBBLE_EMULATOR=$PLATFORM btn down
  wait_ms 300
  PEBBLE_EMULATOR=$PLATFORM btn select   # into color picker
  wait_ms 500
  PEBBLE_EMULATOR=$PLATFORM btn select   # pick Red (first item)
  wait_ms 500
  PEBBLE_EMULATOR=$PLATFORM shot "${PLATFORM}_6_main_colormode.png"

  # ── 7. Help window: long-press select → down, down to "How to Use" → select
  PEBBLE_EMULATOR=$PLATFORM btn select --duration 800
  wait_ms 600
  PEBBLE_EMULATOR=$PLATFORM btn down
  wait_ms 300
  PEBBLE_EMULATOR=$PLATFORM btn down
  wait_ms 300
  PEBBLE_EMULATOR=$PLATFORM btn select
  wait_ms 500
  PEBBLE_EMULATOR=$PLATFORM shot "${PLATFORM}_7_help.png"

  # Back to main
  PEBBLE_EMULATOR=$PLATFORM btn back
  wait_ms 300
done

pebble kill 2>/dev/null || true

echo ""
echo "Done. Screenshots saved to: $OUT"
ls -1 "$OUT"/*.png 2>/dev/null | sed 's|.*/||'
