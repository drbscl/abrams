# Contributing to Abrams

Abrams is custom firmware for the FM-1, forked from JIANT FM by Juan Jiant, which is based on Felucca
by Leo Kuroshita (Hügelton Instruments). Report Abrams bugs and ideas here, not to either upstream project.

| What | Where |
|---|---|
| A bug you can reproduce | [Abrams Issues](https://github.com/drbscl/abrams/issues/new/choose): one issue per bug |
| A feature idea or request | [Abrams Issues](https://github.com/drbscl/abrams/issues/new/choose) with "idea" in the title |
| How to use it, or how something works | the [Abrams README](README.md#abrams), then an issue if it is still unclear |
| Forks, mods, music, demos | share them in an issue |

## Reporting a bug

Please include the Abrams version or commit (**hold HOME → SYSTEM → ABOUT**, using **KNOB 4**, then **OCT+**).
Include your computer's OS and browser if the editor or installer is involved, the steps to reproduce it,
what you expected and what happened. A photo or short video helps.

## Pull requests

Pull requests are welcome, including AI-assisted ones, with the same bar for all:

- keep it small and focused on one thing;
- make sure you understand the change and can explain it;
- test it on a real FM-1;
- run `tests/run_tests.sh` (see [BUILDING.md](BUILDING.md));
- new files carry the GPL-3.0-only SPDX header.

By contributing you agree that your contribution is licensed under GPL-3.0-only.

For bugs reproduced on an upstream firmware, report them to that project:
[JIANT FM](https://github.com/juanjiant-bit/JIANT),
[Felucca firmware](https://github.com/hugelton/Felucca), or
[Felucca's web tools](https://github.com/hugelton/Felucca-WebApp).
