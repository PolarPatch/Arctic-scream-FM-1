#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 PolarPatch
"""Record the FM-1's USB audio on a computer, through CoreAudio / WASAPI / ALSA (PortAudio), 48 kHz stereo 16-bit.

    pip install sounddevice
    python3 tools/fm1_record.py OUT.wav --minutes 45 [--device "Arctic Scream"]

Not ffmpeg's avfoundation (macOS): measured 2026-11-27, it lost ~10 % of the audio (43,000 frames a second of 48,000,
the recording full of small jumps), from the FM-1 and from other USB audio alike, while the FM-1 sent every packet
(tools/fm1_cpu.py: USB AUDIO, UAC). Through PortAudio: 48,011 frames a second, no jumps. Ctrl-C stops early (the
file is kept)."""
import argparse
import queue
import sys
import time
import wave


def main():
    ap = argparse.ArgumentParser(description="Record the FM-1's USB audio.")
    ap.add_argument("out")
    ap.add_argument("--minutes", type=float, default=10.0)
    ap.add_argument("--device", default="Arctic Scream", help="the input's name (part of it)")
    a = ap.parse_args()
    try:
        import sounddevice as sd
    except ImportError:
        sys.exit("needs sounddevice: pip install sounddevice")
    names = [(i, d["name"]) for i, d in enumerate(sd.query_devices()) if d["max_input_channels"] >= 2]
    dev = next((i for i, n in names if n == a.device), None)
    if dev is None:
        dev = next((i for i, n in names if a.device.lower() in n.lower()), None)
    if dev is None:
        sys.exit(f"no input {a.device!r}; inputs: " + ", ".join(n for _, n in names))
    q, flags = queue.Queue(), [0]

    def cb(data, frames, t, status):
        if status:
            flags[0] += 1
        q.put(bytes(data))

    w = wave.open(a.out, "wb")
    w.setnchannels(2), w.setsampwidth(2), w.setframerate(48000)
    end, n = time.time() + a.minutes * 60, 0
    try:
        with sd.RawInputStream(device=dev, channels=2, samplerate=48000, dtype="int16", callback=cb, blocksize=4800):
            while time.time() < end:
                try:
                    b = q.get(timeout=0.5)
                except queue.Empty:
                    continue
                w.writeframes(b)
                n += len(b) // 4
    except KeyboardInterrupt:
        pass
    while not q.empty():
        b = q.get()
        w.writeframes(b)
        n += len(b) // 4
    w.close()
    print(f"{a.out}: {n / 48000 / 60:.1f} min" + (f", {flags[0]} overflows" if flags[0] else ", no overflow"))


if __name__ == "__main__":
    main()
