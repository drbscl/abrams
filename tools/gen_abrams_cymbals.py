#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Generate Abrams' original 909-style cymbal PCM, without recordings or external inputs."""
import math
import sys
from pathlib import Path

FS = 11025


def cymbal(length, seed, freqs, decay, noise_mix):
    noise = bright = body = 0.0
    phases = [0.0] * len(freqs)
    pcm = []
    for i in range(length):
        t = i / FS
        seed = (1664525 * seed + 1013904223) & 0xFFFFFFFF
        noise += 0.46 * ((seed / 2**31 - 1) - noise)
        partials = 0.0
        for k, hz in enumerate(freqs):
            phases[k] += math.tau * hz / FS
            partials += math.sin(phases[k]) * math.exp(-t * (3 + 1.7 * k) * decay) / (1 + k / 2)
        raw = partials + noise_mix * noise * math.exp(-t * 24 * decay)
        bright += 0.56 * (raw - bright)
        body += 0.13 * (raw - body)
        tail = min(1.0, (length - 1 - i) / 170)
        pcm.append(round(127 * math.tanh((bright - body) * 2.75) * tail))
    return pcm


def main(path):
    samples = {
        "AB_CYM_HAT": cymbal(2200, 17, (1531, 2192, 2863, 3477, 3923, 4741), 2.8, 1.4),
        "AB_CYM_CRASH": cymbal(6615, 37, (732, 1199, 1817, 2513, 2977, 3851, 4523), 1.35, 2.7),
        "AB_CYM_RIDE": cymbal(7718, 73, (1021, 1699, 2011, 2437, 3251, 4391), 0.9, 1.1),
    }
    with path.open("w", encoding="ascii", newline="\n") as out:
        out.write("/* SPDX-License-Identifier: GPL-3.0-only */\n/* Original PCM from tools/gen_abrams_cymbals.py; 11025 Hz, signed 8-bit. */\n#pragma once\n")
        for name, pcm in samples.items():
            out.write(f"static const int8_t {name}[] = {{\n")
            for i in range(0, len(pcm), 24):
                out.write("    " + ", ".join(map(str, pcm[i:i + 24])) + ",\n")
            out.write("};\n")


if __name__ == "__main__":
    main(Path(sys.argv[1]))
