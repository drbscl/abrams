# Abrams baseline

The comparison source is [JIANT `ffbe21e8e77b3a53800cc61326f91039993dc5e1`](https://github.com/juanjiant-bit/JIANT/commit/ffbe21e8e77b3a53800cc61326f91039993dc5e1), the V10.7.65 beta candidate this fork starts from. This is a successful build baseline, not a claim that the revision boots on a physical FM-1.

## Reproduce the unchanged build

Set up the prerequisites in [BUILDING.md](../BUILDING.md). The measured build used JieLi `jieli-linux-toolchains-20260730.1`, the three SHA-256-checked files from the AC79NN SDK `AC79NN_SDK_V1.2.1_2023-12-13` tag, Python 3.13 with Pillow 13.0.0 (Raqm enabled) and fontTools 4.68.0, and the `linux/amd64` Debian bookworm-slim image (`sha256:734a72b3d6142a71993b4bc580ca01d8ca687f77a2c422d96a961d3376b179bc`).

```sh
git worktree add --detach ../jiant-baseline ffbe21e8e77b3a53800cc61326f91039993dc5e1
cd ../jiant-baseline
JIELI_DOCKER_IMAGE=debian@sha256:734a72b3d6142a71993b4bc580ca01d8ca687f77a2c422d96a961d3376b179bc ./build.sh > build-baseline.log 2>&1
shasum -a 256 build/felucca.bin build/felucca.fwsc
```

| Metric | Unchanged Jiant | Region or limit |
| --- | ---: | ---: |
| XIP app | 568,436 B | 584,336 B |
| Static data and BSS | 80,324 B | 98,304 B |
| Pool spare after core stacks | 8,864 B | minimum 8,192 B |
| RAM code | 19,464 B | 25,600 B |

The Abrams candidate with all five new engines linked at 530,596 B of XIP
(53,740 B free), with 82,068 B static data/BSS, 13,280 B pool spare, and 19,864 B RAM code.

The measured unchanged app SHA-256 was `8bb14f4575ba816c0de131c21535b57741c30e6f70d24bec499055b2e9f4cd44`; its `.fwsc` package was `ee70ddfa834adfa31b18656a84214164acbfff38fcdd640a1da95124e9ffc3c2`. The unchanged pool has only **672 B above the existing minimum headroom**. Size prospective engine state in the target map, not from native or WASM process memory.

Jiant's six parts already select engines independently. Projects and user presets persist numeric engine IDs;
reserve `5` (VOICE) and `14` (ANIMAL) when retiring them and use the existing retired-engine restore path.
ID `15` is reserved for preferences and calibration in `favorites.factory[15]`.
IDs `16` through `20` are TB-303, TR-808, TR-909, Juno-106 and Prophet-5.
Their preset stars use the last byte of retired rows, beyond the old factory
banks, without changing the PER4 layout.

The six-engine emulator workload plays TR-808, TR-909, TB-303, Juno-106,
Prophet-5 and FM6 with mixer levels and sends. Its mixed output matched the
native build bit for bit for 88,200 frames, and each isolated stem produced
audio. Use `tests/run_tests.sh` to reproduce the software checks. The models
have not been validated for perceptual fidelity against the original instruments.

## Physical FM-1 gate

1. Back up the FM-1 and make sure the documented recovery method is available. Use a USB data cable and `python3 tools/fm1_install.py --info` to identify the unit. Install the unchanged package using [the local install instructions](../BUILDING.md#install). Record the device revision, app hash, build flags, clock, core count and USB mode.
2. After reboot, exercise all six tracks: live notes and recording, pattern playback, ratchets and locks, song transitions, FX sends and punch-ins. Save and reload the project after a power cycle. Keep the project and the note/chord sequence as the comparison workload.
3. Enable USB serial and send `status` in a serial terminal (baud is ignored). Capture it at idle and after sustained playback with all six tracks, FX and punch-ins while navigating menus. Record `cpu_pct`, `audio_max_us`, `audio_late`, `audio_lost`, `voices_shed` and `fx_trips`; for USB audio also record `uac_underruns`. Compare counter deltas, not totals across boots, and listen to the analogue output for clicks. Repeat at the same tempo, clock, core count and USB mode for each candidate.

No FM-1 was present for the comparison build. Flash, CPU, and audio deadline measurements from an actual unit are still required; an emulator pass does not substitute for them.

Development may proceed emulator-first; before release, measure both the pinned
unchanged build and the release candidate on the same physical unit.
