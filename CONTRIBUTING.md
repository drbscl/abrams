# Contributing to Abrams

Abrams is an emulation-focused firmware fork for the M-VAVE FM-1. It builds on JIANT FM
by Juan Jiant, which is based on Felucca by Leo Kuroshita (Hügelton Instruments).
Report Abrams bugs and ideas here, not to either upstream project.

| What | Where |
|---|---|
| A bug you can reproduce | [Abrams Issues](https://github.com/drbscl/abrams/issues/new/choose): one issue per bug |
| A feature idea or request | [Abrams Issues](https://github.com/drbscl/abrams/issues/new/choose) with "idea" in the title |
| How to use or build Abrams | [README](README.md) and [build guide](BUILDING.md), then an issue if it is still unclear |

I'll try my best to respond / implement, but unfortunately I have limited free time to pick things up. 

Of course, you're free to make a fork!

## Reporting a bug

Include the Abrams version or commit and where you saw the problem: the browser emulator,
a web tool, or a physical FM-1. On hardware, hold **HOME**, select **SYSTEM** with **KNOB 4**,
then open **ABOUT** with **OCT+**. For a hosted tool, include the page URL and your OS and browser.

Give the steps to reproduce it, what you expected, and what happened. For a synth or
sequencer bug, include the engine, preset and any pattern or settings needed to reproduce it.
A short audio clip or screenshot can help.

## Pull requests

Pull requests are welcome, including AI-assisted ones, with the same bar for all:

- Keep the PR focused. Explain the behavior change and how you verified it.
- For synth, sequencer or UI changes, start with the [browser emulator](BUILDING.md#browser-emulator)
  and run the checks that cover the change. [The full suite](BUILDING.md#tests) requires a target build.
- Report what you tested on a physical FM-1, if anything. An emulator pass does not
  verify flashing, device USB or timing on hardware. Follow the
  [physical FM-1 gate](docs/CLASSIC_BASELINE.md#physical-fm-1-gate) before release.
- Use `SPDX-License-Identifier: GPL-3.0-only` in new Abrams source files. Preserve
  upstream notices and document the source and licence of any imported code or assets
  in [THIRD_PARTY.md](THIRD_PARTY.md). Do not add uncleared recordings, ROMs, factory
  patches or vendor artwork.

By contributing you agree that your contribution is licensed under GPL-3.0-only.

For bugs reproduced on an upstream firmware, report them to that project:
[JIANT FM](https://github.com/juanjiant-bit/JIANT),
[Felucca firmware](https://github.com/hugelton/Felucca), or
[Felucca's web tools](https://github.com/hugelton/Felucca-WebApp).
