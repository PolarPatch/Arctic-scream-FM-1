#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 PolarPatch
"""(2.2.1) PLAY from power-on holds four drones (arctic.c pl_jk), after FM1 Dark's PLAY that plays at once:
  - from power-on (four empty patterns, ICE WRAITH): PLAY: four drones, one a track (SARVVIS, GODDI, LUOVOS,
    EALLU), PLAY again lets them go, PLAY once more holds them again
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


# from power-on (four tracks on ICE WRAITH): PLAY holds four drones, one a track: SARVVIS, GODDI, LUOVOS, EALLU
pr, jk, pk = run("drones", [(6000, f"btn {PLAY}"), (6100, "probe"), (20000, "probe"), (21000, f"btn {PLAY}"),
                            (21100, "probe"), (30000, "probe"), (31000, f"btn {PLAY}"), (31100, "probe"),
                            (40000, "probe")], 40100)
check("from power-on, PLAY: T1 SARVVIS, the sequencer not playing, no piece",
      pr[6100]["snd"] == "SARVVIS" and pr[6100]["play"] == 0 and jk[6100]["go"] == 0, (pr[6100], jk[6100]))
check("four drones, one on each track, all four heard", min(jk[20000]["tpk"]) > 1000, jk[20000]["tpk"])
check("PLAY again: they let go (their tails fade)", pk(29, 30) < pk(15, 20) / 4, (pk(15, 20), pk(29, 30)))
check("PLAY once more: the four held again", min(jk[40000]["tpk"]) > 1000, jk[40000]["tpk"])

# a sound of your own on T1 (PRESETS turned): PLAY keeps the tracks' sounds, and holds the four notes all the same
pr, jk, pk = run("own", [(5900, "probe"), (5000, "enc 6 3"), (6000, f"btn {PLAY}"), (6100, "probe"), (20000, "probe")], 20100)
check("a sound of your own on T1: PLAY keeps it", pr[6100]["snd"] == pr[5900]["snd"] != "SARVVIS", (pr[5900], pr[6100]))
check("... and all four tracks still sound (2.2.1: each holds its note, whatever its sound)",
      min(jk[20000]["tpk"]) > 1000, jk[20000]["tpk"])
pr, jk, pk = run("boot", [(6000, "probe")], 6100)
check("power-on (2.2.1): T1 SARVVIS already, before PLAY", pr[6000]["snd"] == "SARVVIS", pr[6000])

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
