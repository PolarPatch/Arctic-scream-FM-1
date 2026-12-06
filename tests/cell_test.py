#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 PolarPatch
"""(2.2) Luovos boazu's CELL in host mode (tests/host.c; deep.c, arctic.c cl_*):
  - DEPTH past DARK RUB: CELL (128), CELL SUB, CELL 2 SUBS, as the screen says
  - C3 held (the anchor): one voice, C3 heard; E3 struck while it holds: still one voice, E3 heard in it;
    E3 let go: it fades, C3 sounds on; C3 let go: all of it goes
  - CELL SUB: the anchor an octave under (C2)
  - the anchor alone about as loud as DEPTH's other settings; three woken never clip
    python3 tests/cell_test.py build/host/arctic"""
import math
import os
import re
import struct
import subprocess
import sys
import wave
from pathlib import Path

import numpy as np

BIN = sys.argv[1] if len(sys.argv) > 1 else "build/host/arctic"
OUT = Path("build/celltest")
OUT.mkdir(parents=True, exist_ok=True)
fails = 0
EDIT = 6                                        # buttons (platform.c)
K1, K2, K3, K4 = 2, 3, 4, 5                     # encoders
C3, E3, G3, B3 = 7, 11, 14, 18                  # keys (F2 = 0)


def check(name, ok, info=""):
    global fails
    print(("  ok    " if ok else "  FAIL  ") + name + ("" if ok else f"   {info}"))
    fails += not ok


def run(name, ev, end, plain=True):
    s = OUT / f"{name}.txt"
    s.write_text("".join(f"{t} {l}\n" for t, l in sorted(ev, key=lambda e: e[0])) + f"{end} end\n")
    out = subprocess.run([BIN, str(OUT / name), str(s)], capture_output=True, text=True, check=True,
                         env=dict(os.environ, ARCTIC_PLAIN="1") if plain else dict(os.environ)).stdout
    w = wave.open(str(OUT / f"{name}.wav"))
    n = w.getnframes()
    a = np.array(struct.unpack("<%dh" % (2 * n), w.readframes(n)), float).reshape(-1, 2).mean(1)
    w.close()
    jk = {int(m.group(1)): dict(zip(m.group(2).split()[::2], m.group(2).split()[1::2]))
          for m in re.finditer(r"^jkprobe (\d+) (.*?) bg ", out, re.M)}
    vo = {int(m.group(1)): m.group(2).split() for m in re.finditer(r"^probe (\d+) .* voices (.*)$", out, re.M)}
    return out, a, jk, vo


def seg(a, t0, t1):
    return a[int(t0 * 44100):int(t1 * 44100)]


def rms(a, t0, t1):
    return float(np.sqrt((seg(a, t0, t1) ** 2).mean()))


def band(a, t0, t1, f, w=0.03):                 # the share of the power within f (1 +- w)
    s = seg(a, t0, t1)
    p = np.abs(np.fft.rfft(s * np.hanning(len(s)))) ** 2
    fr = np.fft.rfftfreq(len(s), 1 / 44100)
    return p[(fr > f * (1 - w)) & (fr < f * (1 + w))].sum() / p.sum()


def sounding(v):                                # voices not off
    return sum(1 for x in v if x.split("/")[0] != "0")


P = lambda *ts: [(t, "probe") for t in ts]
LB = [(5000, f"btn {EDIT}"), (5300, f"btn {EDIT}"), (5600, f"enc {K1} 10"), (5800, f"btn {EDIT}")]   # T1: Luovos boazu
FC3, FE3 = 130.81, 164.81

# DEPTH's names past DARK RUB (85 at power-on: + 43 = 128)
out, a, jk, vo = run("names", LB + [(6200, f"enc {K1} 43")] + P(6500) + [(6700, f"enc {K1} 10")] + P(7000) +
                     [(7200, f"enc {K1} 10")] + P(7500) + [(7700, f"enc {K1} 30")] + P(8000), 8500)
check("DEPTH: CELL at 128, CELL SUB at 138, CELL 2 SUBS from 148, 157 its top",
      [jk[t]["lb0"] for t in (6500, 7000, 7500, 8000)] == ["128", "138", "148", "157"],
      [jk[t]["lb0"] for t in (6500, 7000, 7500, 8000)])

# CELL: C3 the anchor from 7 s; E3 from 10 s to 13 s; C3 let go at 18 s
ev = LB + [(6200, f"enc {K1} 43"), (7000, f"keys {1 << C3}"), (10000, f"keys {1 << C3 | 1 << E3}"),
           (13000, f"keys {1 << C3}"), (18000, "keys 0")] + P(9000, 11500, 16000, 24000)
out, a, jk, vo = run("cell", ev, 25000)
check("the anchor: one voice, C3 heard", sounding(vo[9000]) == 1 and band(a, 8, 10, FC3) > 0.3,
      (vo[9000], round(band(a, 8, 10, FC3), 3)))
check("E3 struck: still one voice, E3 heard in it (as much as C3, within x 4)",
      sounding(vo[11500]) == 1 and band(a, 11, 13, FE3) > 0.25 * band(a, 11, 13, FC3) and band(a, 8, 10, FE3) < 0.02,
      (vo[11500], round(band(a, 11, 13, FE3), 3), round(band(a, 11, 13, FC3), 3), round(band(a, 8, 10, FE3), 3)))
check("E3 let go: it fades out, C3 sounds on", band(a, 16, 18, FE3) < 0.2 * band(a, 11, 13, FE3) and
      band(a, 16, 18, FC3) > 0.3 and rms(a, 16, 18) > 100,
      (round(band(a, 16, 18, FE3), 3), round(band(a, 16, 18, FC3), 3), round(rms(a, 16, 18))))
check("C3 let go: all of it goes", rms(a, 23, 25) < 0.05 * rms(a, 16, 18), (round(rms(a, 23, 25)), round(rms(a, 16, 18))))

# as loud as DEPTH's others: the anchor alone against TWO SUBS (power-on) and SUB, FIFTH
out, ar, jk, vo = run("ref", LB + [(7000, f"keys {1 << C3}"), (12000, "keys 0")], 13000)
db = 20 * math.log10(rms(a, 8, 10) / rms(ar, 8, 11))
check("the anchor alone about as loud as TWO SUBS (within 6 dB)", abs(db) < 6, round(db, 1))

# (2.2) heard on a small speaker: the CELL generators' octave and twelfth put as much above 250 Hz as DEPTH's others
def above(x, t0, t1, f0):
    s = seg(x, t0, t1)
    p = np.abs(np.fft.rfft(s)) ** 2
    fr = np.fft.rfftfreq(len(s), 1 / 44100)
    return float(np.sqrt(p[fr > f0].sum() / p.sum())) * rms(x, t0, t1)
check("the anchor: as much above 250 Hz as TWO SUBS (within 6 dB)",
      abs(20 * math.log10(above(a, 8, 10, 250) / above(ar, 8, 11, 250))) < 6,
      (round(above(a, 8, 10, 250)), round(above(ar, 8, 11, 250))))

# three woken over the anchor, struck hard and together: never clipping, still one voice
ev = LB + [(6200, f"enc {K1} 43"), (7000, f"keys {1 << C3}"), (8000, f"keys {1 << C3 | 1 << E3 | 1 << G3 | 1 << B3}"),
           (12000, "keys 0")] + P(10000)
out, a, jk, vo = run("cell3", ev, 13000)
check("three woken: one voice, never clipping, heard", sounding(vo[10000]) == 1 and np.abs(a).max() < 32000 and
      rms(a, 9, 11) > 200, (vo[10000], np.abs(a).max(), round(rms(a, 9, 11))))

# CELL SUB: the anchor an octave under
ev = LB + [(6200, f"enc {K1} 53"), (7000, f"keys {1 << C3}"), (11000, "keys 0")]
out, a, jk, vo = run("cellsub", ev, 12000)
check("CELL SUB: the anchor an octave under (C2; C3 its octave, weaker)", band(a, 8, 10.5, FC3 / 2) > 0.3 and
      band(a, 8, 10.5, FC3) < 0.5 * band(a, 8, 10.5, FC3 / 2),
      (round(band(a, 8, 10.5, FC3 / 2), 3), round(band(a, 8, 10.5, FC3), 3)))

# EALLU (the factory's, PRESETS + 4 from SARVVIS, T1's first sound since 2.2.1), LATCH on: C3 tapped (the anchor, latched), E3 tapped (woken),
# E3 tapped again (it goes), C3 tapped again (all of it goes)
tap = lambda t, k: [(t, f"keys {1 << k}"), (t + 200, "keys 0")]
ev = [(6000, "enc 6 4")] + tap(7000, C3) + tap(10000, E3) + tap(14000, E3) + tap(20000, C3) + P(6500, 12000)
out, a, jk, vo = run("eallu", ev, 27000, plain=False)
check("EALLU: its name; CELL (128)", "EALLU" in out and jk[6500]["lb0"] == "128", jk[6500].get("lb0"))
check("EALLU: C3 and E3 tapped, both sound on (one voice), E3 heard", sounding(vo[12000]) == 1 and
      band(a, 11.5, 13.5, FE3) > 0.05, (vo[12000], round(band(a, 11.5, 13.5, FE3), 3)))
check("E3 tapped again: it goes, the anchor sounds on", band(a, 18, 20, FE3) < 0.3 * band(a, 11.5, 13.5, FE3) and
      rms(a, 18, 20) > 100, (round(band(a, 18, 20, FE3), 3), round(rms(a, 18, 20))))
check("C3 tapped again: all of it goes", rms(a, 26, 27) < 0.1 * rms(a, 18, 20), (round(rms(a, 26, 27)), round(rms(a, 18, 20))))

if fails:
    sys.exit(1)
print("cell: Luovos boazu's CELL ok")
