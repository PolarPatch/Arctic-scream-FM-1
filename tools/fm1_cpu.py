#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 GR!MM
"""Where the FM-1's audio time goes: the editor's command 25 (CPU; the 24), read over USB about every second.

  py tools\\fm1_cpu.py              every ~1 s until Ctrl+C
  py tools\\fm1_cpu.py --once       one reading

Each line: NOW and PEAK as SYSTEM 2 shows them (percent of the 5.8 ms a 256-frame block has), then NOW split:
VOICES (the sources), MIX (the tracks' filters, levels and sends), GRAIN, DELAY, SPACE, TAPE, PERFORM, MASTER (its
filter), DRIVE (its distortion and limiter), SCAN (the key scan's timer interrupts that land inside the audio) and REST
(the rest of the audio callback). Each is the average of the same ~0.5 s as NOW. From Arctic Scream 1.5.2 a second line
says how deep the two stacks have gone since power-on (the main loop's and the interrupts', of their sizes). Needs mido and python-rtmidi (py -m pip install mido python-rtmidi), as tools\\fm1_install.py.
"""
import argparse
import sys
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from fm1_sample_upload import Link  # noqa: E402  (the FM-1's MIDI ports)

CPU = 25
TICKS_US = 24                              # (the timer ticks per microsecond: FM1_TICKS_PER_US)
NAMES = ["VOICES", "MIX", "GRAIN", "DELAY", "SPACE", "TAPE", "PERFORM", "MASTER", "DRIVE", "SCAN"]


def rd35(b):
    return sum(x << (7 * k) for k, x in enumerate(b[:5]))


def reading(link):
    r = link.req(CPU, [], 1.5)
    n = r[0]
    v = [rd35(r[1 + 5 * k:6 + 5 * k]) for k in range(3 + n)]
    budget, now, peak, st = v[0], v[1], v[2], v[3:]
    pct = lambda t: 100.0 * t / budget
    names = NAMES[:n] + [f"STAGE{k}" for k in range(len(NAMES), n)]
    rest = now - sum(st)
    parts = "  ".join(f"{nm} {pct(t):4.1f}" for nm, t in zip(names, st))
    line = f"NOW {pct(now):5.1f}%  PEAK {pct(peak):5.1f}%  |  {parts}  REST {pct(rest):4.1f}"
    if len(r) >= 1 + 5 * (3 + n + 4):           # (1.5.2) the stacks: deepest, size; deepest, size (bytes)
        mu, ms, iu, isz = (rd35(r[1 + 5 * k:6 + 5 * k]) for k in range(3 + n, 3 + n + 4))
        if ms and isz:
            line += (f"\nSTACK main {mu} of {ms} B ({100.0 * mu / ms:.0f}%)"
                     f"  interrupts {iu} of {isz} B ({100.0 * iu / isz:.0f}%)")
    k0 = 3 + n + 4
    if len(r) >= 1 + 5 * (k0 + 25):           # (2.2) the health (platform.c hl_read)
        h = [rd35(r[1 + 5 * k:6 + 5 * k]) for k in range(k0, k0 + 25)]
        tk = lambda t: f"{t / TICKS_US / 1000:.2f} ms"
        line += (f"\nUSB AUDIO  ring dry {h[0]}  ring full {h[1]}  no packet ready {h[2]}  host stopped {h[3]}"
                 f"   USB resets {h[4]} suspends {h[5]} frozen {h[6]}"
                 f"\nTIMER  longest gap {tk(h[8])}  late >0.2 ms {h[9]}  >1 ms {h[10]}  >10 ms {h[11]}"
                 f"   FLASH irq off max {tk(h[13])}  >1 ms {h[14]}   up {h[24] / 1000:.0f} s")
    if len(r) >= 1 + 5 * (k0 + 34):
        u = [rd35(r[1 + 5 * k:6 + 5 * k]) for k in range(k0 + 25, k0 + 34)]
        line += (f"\nUAC  packets {u[0]}  frames {u[1]} ({u[1] / max(1, u[0]):.2f} a packet)  +1 {u[2]}  -1 {u[3]}"
                 f"  rate {'48k' if u[4] & 1 else '44.1k'} ring {'48k' if u[4] & 2 else '44.1k'} alt {u[4] >> 2 & 1}"
                 f" flowing {u[4] >> 3 & 1}  SET_CUR {u[5]}  fill {u[6]}..{u[7]}  SOFs {u[8]}")
    return line


def main():
    ap = argparse.ArgumentParser(description="Where the FM-1's audio time goes.",
                                 formatter_class=argparse.RawDescriptionHelpFormatter, epilog=__doc__)
    ap.add_argument("--once", action="store_true", help="one reading, then stop")
    a = ap.parse_args()
    link = Link()
    for _ in range(3):                          # (the first message after opening a port can be lost)
        try:
            print(reading(link))
            break
        except TimeoutError:
            pass
    else:
        sys.exit("no answer to CPU (25): an Arctic Scream before 1.3?")
    while not a.once:
        time.sleep(1.0)
        print(reading(link))


if __name__ == "__main__":
    try:
        main()
    except KeyboardInterrupt:
        pass
    except TimeoutError as e:
        sys.exit(f"{e}: is Arctic Scream running, and no other app using the FM-1's MIDI port?")
