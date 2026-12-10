# ![Abrams](docs/abrams/logo.svg)

Abrams is a emulation-focused fork of [JIANT FM](https://github.com/juanjiant-bit/JIANT) by Juan Jiant,
for the M-VAVE FM-1.

[Web flasher](https://drbscl.github.io/abrams/webapp/installer/) · [Browser emulator](https://drbscl.github.io/abrams/emu/) ·
[GitHub releases](https://github.com/drbscl/abrams/releases) · [Build Abrams](BUILDING.md) · [Android USB probe](android/README.md) ·
[Contribute or report a bug](CONTRIBUTING.md)

<table>
  <tr>
    <td><img width="180" src="docs/abrams/tracks.png" alt="Tracks view with six instruments and live waveforms"></td>
    <td><img width="180" src="docs/abrams/sequencer.png" alt="DR-909 drum grid with the kick lane selected"></td>
    <td><img width="180" src="docs/abrams/j106.png" alt="J106 DCO and filter controls for DCO Strings"></td>
    <td><img width="180" src="docs/abrams/pr5.png" alt="PR5 oscillator and Poly-Mod controls for Dual Brass"></td>
  </tr>
</table>

Abrams implements five synths and drum machines:

- **BL-303** — Based on [X0X bass303](https://github.com/charlesvestal/fm1-x0x/blob/512c0daaf25f82c5b70e9eceee195864e7da378c/firmware/src/dsp/bass303.c) and [Open303 via schwung-303](https://github.com/charlesvestal/schwung-303/tree/1c8e20381c1f23cbe20c618f248ac173b72d913e)
- **DR-808** — Based on [X0X drum808](https://github.com/charlesvestal/fm1-x0x/blob/512c0daaf25f82c5b70e9eceee195864e7da378c/firmware/src/dsp/drum808.c) and [8W8](https://github.com/athousanddetails/schwung-8W8/tree/1dbef27e13a6c63cb1fc078dd9b4d86172237c51)
- **DR-909** — Based on [X0X drum909](https://github.com/charlesvestal/fm1-x0x/blob/512c0daaf25f82c5b70e9eceee195864e7da378c/firmware/src/dsp/drum909.c) and [9W9](https://github.com/athousanddetails/schwung-9W9/tree/a9e030d9bad46e3e53aafce92c7104b8e7bba47f)
- **J106** — Based on [FM-106](https://github.com/patttf/fm-106/tree/48ca1b6ccc5d01540e9a36e9dce5f89073701cf6) and [Ultramaster KR-106](https://github.com/kayrockscreenprinting/ultramaster_kr106/tree/bc15caee5843ab238a25d0969e68d57db2b1615f)
- **PR5** — Based on [Melodee’s Prophet-5 engine](https://github.com/keremimo/melodee/blob/165d177a425944f3d30b0b669255a6ed0050c3a5/firmware/src/eng_prophet_test.c)

It also introduces a new waveform based overview "home" screen, and themed pages for each synth's "edit" screen.

## Installing

1. Back up your projects, presets, and settings with tools that support your current firmware.
2. Connect the M-VAVE FM-1 directly to your computer with a USB data cable.
3. Open the [Abrams web flasher](https://drbscl.github.io/abrams/webapp/installer/) in Chrome or Edge, select the latest release, and click **Install**. If the flasher blocks a direct update, follow its instructions to return to official firmware first.
4. Keep the FM-1 powered on and connected until it restarts and the flasher says **Done**. A blank screen during flashing is normal.

Flashing is at your own risk. See the [installation guide](BUILDING.md#install) for local builds, the command-line installer, and recovery.

---

Rest in peace, [Colonel](https://www.youtube.com/watch?v=tSNWeXGZMcU)
