#!/bin/sh
# SPDX-License-Identifier: GPL-2.0-or-later
# Copyright The XCSoar Project
#
# Run XCSoar on a virtual X server while it replays a test flight and
# save screenshots of the flight screen.
#
# Usage: preview-screenshots.sh PATH_TO_XCSOAR OUTPUT_DIRECTORY
#
# Needs Xvfb, xdotool and ImageMagick ("import").

set -u

XCSOAR="$1"
OUT="$2"
REPLAY="${REPLAY:-test/data/01lz1hq1.igc}"

mkdir -p "$OUT"
OUT=$(cd "$OUT" && pwd)

export DISPLAY=:99
export LIBGL_ALWAYS_SOFTWARE=1
Xvfb "$DISPLAY" -screen 0 800x800x24 -nolisten tcp \
  >"$OUT/xvfb.log" 2>&1 &
XVFB_PID=$!
sleep 3

# shot NAME SIZE BORDER_STYLE GEOMETRY [extra arguments]
shot() {
  name="$1"
  size="$2"
  border="$3"
  geometry="$4"
  shift 4

  data=$(mktemp -d)
  {
    echo "HideQuickGuideDialogOnStartup=\"1\""
    echo "AppInfoBoxBorder=\"$border\""
    echo "InfoBoxGeometry=\"$geometry\""
  } >"$data/default.prf"

  "$XCSOAR" -simulator "-$size" "-datapath=$data" \
    "-profile=$data/default.prf" \
    "-replay=$REPLAY" -replay-speed=30 "$@" \
    >"$OUT/$name.log" 2>&1 &
  pid=$!

  # let the replay reach the flight, then a later moment of it
  sleep 40
  import -window root -crop "$size+0+0" +repage "$OUT/$name-1.png" \
    2>>"$OUT/$name.log"
  # close whatever dialog may still be open; without a window manager
  # the keyboard focus follows the pointer
  xdotool mousemove 100 100 key Escape 2>>"$OUT/$name.log"
  sleep 20
  import -window root -crop "$size+0+0" +repage "$OUT/$name-2.png" \
    2>>"$OUT/$name.log"

  if ! kill -0 "$pid" 2>/dev/null; then
    echo "$name: XCSoar exited early" | tee -a "$OUT/$name.log"
  fi
  kill "$pid" 2>/dev/null
  wait "$pid" 2>/dev/null
  cp "$data/xcsoar.log" "$OUT/$name-xcsoar.log" 2>/dev/null
  rm -rf "$data"
}

# InfoBoxSettings::BorderStyle: 2 = Shaded, 4 = Cards
# InfoBoxSettings::Geometry: 27 = 12 Bottom (Portrait) or Left + Right
shot portrait-cards 480x800 4 27
shot landscape-cards 800x480 4 27
shot portrait-shaded 480x800 2 27

kill "$XVFB_PID" 2>/dev/null

ls -l "$OUT"
# fail when no picture was taken at all
ls "$OUT"/*.png >/dev/null 2>&1
