#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Checks the screens of tests/roll.txt (run: sh tests/run_host.sh tests/roll.txt; python3 tests/roll_check.py).
# The roll is drawn at y 120..320 of the 480 x 480 PNG (a pixel of the screen is two): a note bar is brighter than anything the grid shows (R >= 125, G >= 62; the playhead is 90, 58).
import sys
from PIL import Image
D = "build/host/cultbox-%d.png"
def notes(ms):                                   # columns (of 16) that hold a note bar, and the red cells of the metronome
    im = Image.open(D % ms).convert("RGB")
    cols = set(); red = 0
    for x in range(52, 468):
        for y in range(132, 320):
            r, g, b = im.getpixel((x, y))
            if r >= 125 and g >= 62: cols.add((x - 52) // 26)
    for x in range(52, 468):
        r, g, b = im.getpixel((x, 124))
        if r > 200 and g < 90 and b < 90: red += 1
    return cols, red
fails = 0
def check(c, m):
    global fails
    print(("ok   " if c else "FAIL ") + m)
    fails += 0 if c else 1
c0, r0 = notes(700); c1, r1 = notes(1700); c2, r2 = notes(2900); c3, r3 = notes(3300)
check(len(c0) == 0, "the roll opens empty")
check(len(c1) == 3, "notes played in time while PLAY runs are written, a chord on one step (%d steps)" % len(c1))
check(len(c2) == 4, "a note played with REC off is not written, one with REC on is (%d steps)" % len(c2))
check(len(c3) == 0, "HOME + REC clears the bar (%d left)" % len(c3))
check(r1 > 0, "the metronome runs red while it records")
sys.exit(1 if fails else 0)
