#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 PolarPatch
"""(2.2.1) PLAY with nothing to sequence starts JIEHKKI (arctic.c pl_jk), after FM1 Dark's PLAY that plays at once:
  - from power-on (four empty patterns, ICE WRAITH): PLAY: a piece runs, its own notes heard, the PLAY LED on,
    the sequencer not playing; PLAY again: the piece stopped, the notes let go (their tails fade)
  - a pattern with a note in it: PLAY plays the sequencer as ever, no piece
  - HOME's DISTANCE (2.2.1): a held drone further back as it turns, never gone
    python3 tests/play_piece_test.py build/host/arctic"""
import re
import struct
import subprocess
import sys
import wave
from pathlib import Path

BIN = sys.argv[1] if len(sys.argv) > 1 else "build/host/arctic"
OUT = Path("build/playpiece")
OUT.mkdir(parents=True, exist_ok=True)
PLAY, REC = 12, 13                              # buttons (platform.c)
fails = 0


def check(name, ok, info=""):
    global fails
    print(("  ok    " if ok else "  FAIL  ") + "play: " + name + ("" if ok else f"   {info}"))
    fails += not ok


def run(name, ev, end):
    s = OUT / f"{name}.txt"
    s.write_text("".join(f"{t} {l}\n" for t, l in sorted(ev, key=lambda e: e[0])) + f"{end} end\n")
    out = subprocess.run([BIN, str(OUT / name), str(s)], capture_output=True, text=True, check=True).stdout
    pr, jk = {}, {}
    for ln in out.splitlines():
        if ln.startswith("probe "):
            t = int(ln.split()[1])
            pr[t] = {"play": int(re.search(r" play (\d+)", ln).group(1)), "lit": re.search(r" lit (\S+)", ln).group(1),
                     "snd": re.search(r" snd1 (.*?) drift ", ln).group(1)}
        elif ln.startswith("jkprobe "):
            t = int(ln.split()[1])
            jk[t] = {"run": int(re.search(r" run (\d+)", ln).group(1)), "go": int(re.search(r" go (-?\d+)", ln).group(1))}
        elif ln.startswith("tpkprobe "):
            jk[int(ln.split()[1])]["tpk"] = [int(x) for x in ln.split()[2].split(",")]
    w = wave.open(str(OUT / f"{name}.wav"))
    r, f = w.getframerate(), w.readframes(w.getnframes())
    a = struct.unpack("<%dh" % (len(f) // 2), f)
    return pr, jk, (lambda t0, t1: max(abs(x) for x in a[int(t0 * r) * 2:int(t1 * r) * 2]))


pr, jk, pk = run("piece", [(6000, f"btn {PLAY}"), (6100, "probe"), (20000, "probe"), (100000, "probe"),
                           (101000, f"btn {PLAY}"), (101100, "probe"), (110000, "probe")], 110100)
check("from power-on, PLAY: a piece runs, the sequencer not playing",
      jk[6100]["run"] == 1 and jk[6100]["go"] == 1 and pr[6100]["play"] == 0, (jk[6100], pr[6100]))
check("the piece heard (its own notes)", pk(15, 20) > 300, pk(15, 20))
check("the tracks as at power-on: the piece's own four sounds (T1 PERMAFROST)", pr[6100]["snd"] == "PERMAFROST", pr[6100])
check("all four tracks heard by its second minute, none far under the others",
      min(jk[20000]["tpk"]) > 0 and min(jk[100000]["tpk"]) > max(jk[100000]["tpk"]) / 3, (jk[20000]["tpk"], jk[100000]["tpk"]))
check("PLAY again: the piece stopped", jk[101100]["run"] == 0 and jk[101100]["go"] == 0, jk[101100])
check("its notes let go: the tails fade", pk(109, 110) < pk(15, 20) / 4, (pk(15, 20), pk(109, 110)))

# a sound of your own on T1 (PRESETS turned): PLAY (a piece, or its DEMO part) keeps the tracks' sounds as they are
pr, jk, pk = run("own", [(5000, "enc 6 3"), (6000, f"btn {PLAY}"), (6100, "probe")], 6200)
check("a sound of your own on T1: PLAY keeps it", pr[6100]["snd"] not in ("PERMAFROST", "ICE WRAITH"),
      (pr[6100], jk[6100]))

# a note in T1's pattern (step record: REC, a key, REC): PLAY plays it, no piece
pr, jk, pk = run("seq", [(5000, f"btn {REC}"), (5200, "keys 128"), (5300, "keys 0"), (5500, f"btn {REC}"),
                         (6000, f"btn {PLAY}"), (6100, "probe")], 6200)
check("a pattern with a note: PLAY plays the sequencer, no piece", pr[6100]["play"] == 1 and jk[6100]["go"] == 0,
      (pr[6100], jk[6100]))

# (2.2.1) HOME's DISTANCE (KNOB 4, after FM1 Dark's): ICE WRAITH held, DISTANCE 0 / 64 / 127: further back each time,
# quieter in front but never gone (dry to 45 %, more into SPACE and DELAY)
lv = []
for d in (0, 64, 127):
    _, _, pk = run(f"dist{d}", [(6000, "keys 128"), (6300, "keys 0"), (7000, f"enc 5 {d}")], 20000)
    lv.append(pk(14, 19))
check("HOME DISTANCE 0 -> 64 -> 127: the drone further back each step, never gone",
      lv[0] > lv[1] > lv[2] > lv[0] / 6, lv)
print("play test: " + ("passed" if not fails else "FAILED"))
sys.exit(1 if fails else 0)
