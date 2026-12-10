# Building Abrams

Abrams is an emulation-focused firmware fork for the M-VAVE FM-1. For synth, sequencer,
or UI development, start with the [browser emulator](#browser-emulator); it does not need
an FM-1 or the target toolchain. To build a package for the device, follow the firmware
instructions below. The hosted tools may lag behind this checkout.

## Firmware build

Run the commands from the repository root. A local build produces these files in `build/`:

| File | What |
| --- | --- |
| `felucca.bin` | the firmware app |
| `loader/ota.bin` | the update loader |
| `felucca.fwsc` | the installable package (app + loader) |
| `felucca.fwsc.timestamp` | UTC build timestamp for the package |

### Prerequisites

- Python 3 with Pillow built with Raqm support, and fontTools. The UI font and icons are rasterised
  at build time. Check your interpreter with:
  `python3 -c 'from PIL import features; import fontTools; assert features.check("raqm")'`.
- On macOS, Docker Desktop running Linux x86-64 containers (Rosetta on Apple silicon).
  Keep the source in a Docker-shared folder, e.g. under `/Users`. On Linux x86-64 the
  JieLi tools run natively and Docker is not needed. The container image defaults to
  `debian:bookworm-slim`.
- The JieLi Linux toolchain (clang 4.0.1 for pi32v2, from JieLi's package server):

  ```
  tools/get_toolchain.sh            # installs to ~/.jieli/toolchain
  ```

- The JieLi AC79 SDK (Apache-2.0). The package uses three of its files
  (`cpu/wl82/tools/uboot.boot`, `cfg_tool.bin`, `cfg/eq_cfg_hw.bin`); they are not part of this tree.

  ```
  git clone --depth 1 --branch AC79NN_SDK_V1.2.1_2023-12-13 \
      https://gitee.com/Jieli-Tech/fw-AC79_AIoT_SDK.git ~/fw-AC79_AIoT_SDK
  ```

### Build locally

```
./build.sh
```

`JIELI_TOOLCHAIN` and `AC79_SDK` override the default locations
(`~/.jieli/toolchain`, `~/fw-AC79_AIoT_SDK`). Set `PYTHON` to use a different Python interpreter.
The build prints its UTC timestamp and shows it on the device under **SYSTEM → ABOUT**.
Set `SOURCE_DATE_EPOCH` to a Unix timestamp to pin the build time.

Set `FELUCCA_VERSION` in `firmware/src/felucca.c` to the intended GitHub release tag.
The firmware splash and browser emulator both use that value. Build the release
with the same tag as an explicit check:

```sh
./build.sh --release v0.1.2
(cd build/release-v0.1.2 && shasum -a 256 -c SHA256SUMS)
```

The release build uses package identity `FM-1_900` and updater identity `ota-FM-1_900`.
It writes `Abrams-v0.1.2-FM1.fwsc` and `Abrams-v0.1.2-FM1.fwsc.timestamp` to
`build/` and to `build/release-v0.1.2/`. The release directory also includes
`Abrams-v0.1.2-FM1-app.bin`, `SHA256SUMS` and the licence files.
The hosted flasher takes the package, timestamp sidecar and matching package
checksum from the latest stable Abrams GitHub Release.
See [THIRD_PARTY.md](THIRD_PARTY.md) before distributing a build.

Common build options (environment, `0` or `1`; defaults in the firmware sources):

| Flag | Default | Effect |
| --- | --- | --- |
| `FELUCCA_FLASH` | 1 | settings, presets and projects in flash |
| `FELUCCA_OTA` | 1 | update entry (needs `FELUCCA_FLASH`) |
| `FELUCCA_CDC` | 1 | USB serial console |
| `FELUCCA_CDC_DEFAULT` | 1 | `0`: the console is built in but left out of USB from boot (as MENU > USB SERIAL OFF) |
| `FELUCCA_UAC` | 1 | USB audio input (the master output, stereo, 44.1 or 48 kHz) |
| `FELUCCA_UAC_48K` | 1 | `0`: offer 44.1 kHz only |
| `FELUCCA_UART` | 1 | TRS MIDI IN |
| `FELUCCA_ICONS` | 0 | `1`: show parameter icons on the knob cards |
| `FELUCCA_FM4` | 0 | the retired DIGITAL engine (4-operator FM) instead of its FM6 conversion |

`FELUCCA_USB_LAYOUT` (`0` to `3`, default `0`) picks other USB descriptor layouts for testing; see
`firmware/src/usb.c`.

## Browser emulator

Use Python with Pillow (including Raqm) and fontTools, plus Emscripten (`emcc` on
`PATH`). Node.js is needed only for the smoke test.

```
./build.sh --generate-only
sh web/emu/build.sh
python3 -m http.server -d build/emu 8790     # open http://localhost:8790/
```

`--generate-only` needs no JieLi toolchain, SDK or Docker. To smoke-test the resulting
WASM without opening a browser:

```sh
node web/emu/emu_test.mjs build/emu/felucca.wasm
```

The emulator runs the Abrams firmware UI and audio engine in WebAssembly and keeps
projects, user presets and settings in browser storage. It accepts Web MIDI input
in supported browsers, but does not emulate the FM-1's USB device, firmware updates,
or TRS MIDI. Use a physical FM-1 for those checks.

## Tests

```
./build.sh
tests/run_tests.sh
```

The full suite needs a host C compiler, Python 3 and the local target build above
(`build/felucca.fwsc`, plus the SDK configured as for the build). It covers storage,
MIDI, USB audio, the loader and installer, UI layout, and sound and CPU regressions.
Abrams-specific checks include DR-808/DR-909 behavior, J106 chorus, PR5 Poly-Mod
and a six-track project round trip. Rendered UI PNGs are saved in `build/ui_new/`.
With Node.js it also checks the web tools; with Node.js and Emscripten it compares
emulator audio against a native render and checks stem export.

For the pinned JIANT comparison and the real-device release gate, see
[the Abrams baseline procedure](docs/CLASSIC_BASELINE.md#physical-fm-1-gate).

The regression suite (`tests/regress.c`) renders every engine and preset and compares a
hash of each render with `tests/golden.txt`; it also checks levels, voices and the CPU
cost (`tests/cpu_baseline.txt`, `tests/target_budget.txt`). After an intended change of
the sound, `GOLDEN_UPDATE=1 sh tests/run_tests.sh` rewrites the hashes; `BUDGET_UPDATE=1`
does the same for the cost files.

## Install

To install a released Abrams build, use the [Abrams web flasher](https://drbscl.github.io/abrams/webapp/installer/).
It serves the verified package attached to the latest stable [GitHub Release](https://github.com/drbscl/abrams/releases/latest).
For a local build, use the local web installer recipe below or the command-line installer.
The [upstream JIANT installer](https://juanjiant-bit.github.io/JIANT/webapp/installer/)
serves JIANT releases, not Abrams. Back up your FM-1 before flashing or trying the
Abrams web editor; the editor has not yet been tested on FM-1 hardware.

The command-line installer needs `mido` and `python-rtmidi` in the Python environment:

```
python3 tools/fm1_install.py build/felucca.fwsc
python3 tools/fm1_install.py --info          # identity of the connected FM-1
```

### Local web tools

To run the installer and editor for your own build, serve a local copy of the site
from `localhost` (Web MIDI needs a secure context):

```
python3 web/make_site.py build/felucca.fwsc dev /tmp/felucca-site
cd /tmp/felucca-site && python3 -m http.server 8000
# Open http://localhost:8000/webapp/installer/ or http://localhost:8000/webapp/editor/
```

Installing firmware is at your own risk. If an install fails and the FM-1 no longer
starts, recovery needs [FM-1-transporter](https://github.com/kurogedelic/FM-1-transporter).
