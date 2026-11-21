# Abrams third-party inventory

This fork is GPL-3.0-only. For the inherited inventory, copyright owners, file paths and terms, see [LICENSING.md](LICENSING.md) and [LICENSES/](LICENSES/). This includes the Apache-2.0 msfa/Dexed port used by FM6, the font and icon licences, the bundled emulator lineage, and the three external JieLi SDK files included in `.fwsc` packages. The starting revision and build inputs are recorded in [the baseline procedure](docs/CLASSIC_BASELINE.md).

## Behavioural references (no source or assets copied from these projects)

| Model | Pinned reference and files reviewed for intake | Provenance and release constraints |
| --- | --- | --- |
| TR-808 | [X0X `512c0da`](https://github.com/charlesvestal/fm1-x0x/tree/512c0daaf25f82c5b70e9eceee195864e7da378c), `firmware/src/dsp/drum808.[ch]` | X0X GPL-3.0-only; upstream credits [8W8 `1dbef27`](https://github.com/athousanddetails/schwung-8W8/tree/1dbef27e13a6c63cb1fc078dd9b4d86172237c51), sc808 (Yoshinosuke Horiuchi and Sam Aaron), and Optimist (henri/hdavid). Audit the selected files and helpers and carry forward their notices. |
| TR-909 | Same X0X revision, `firmware/src/dsp/drum909.[ch]`, `drum909_dsp.h`, `assets/909/README.txt` | X0X GPL-3.0-only port of [9W9 `a9e030d`](https://github.com/athousanddetails/schwung-9W9/tree/a9e030d9bad46e3e53aafce92c7104b8e7bba47f), after [ER-99 `aac7a58`](https://github.com/matthewcieplak/er-99/tree/aac7a58056dff994177d1087e93764c1d27c0eef). The original README identifies `hh.wav`, `ride.wav` and `crash.wav` as sampled audio, but does not identify the recordings’ source. All three files match byte for byte across ER-99, 9W9 and X0X. Do not ship the recordings without clearance. |
| Juno-106 | [FM-106 `48ca1b6`](https://github.com/patttf/fm-106/tree/48ca1b6ccc5d01540e9a36e9dce5f89073701cf6), `firmware/src/fm106_{engine,osc,vcf,adsr,chorus,tables}.h`, `tools/gen_fm106_data.py` | The listed files declare GPL-3.0-only. FM-106 credits Melodee and [Ultramaster KR-106 `bc15cae`](https://github.com/kayrockscreenprinting/ultramaster_kr106/tree/bc15caee5843ab238a25d0969e68d57db2b1615f), which declares GPLv3 and lists third-party licences separately. Follow the measured `kV4Hz` table to `J106DACHzTable.h` and audit the specific inputs before porting. Do not copy logos or patch banks. |
| Prophet-5 | [Melodee `165d177`](https://github.com/keremimo/melodee/tree/165d177a425944f3d30b0b669255a6ed0050c3a5), `firmware/src/eng_prophet_test.c`, `assets/prophet5-factory/README.md` | Engine file GPL-3.0-only, Kerem Kilic (Ellic Studio). It relies on a generated header of Sequential factory programmes; upstream explicitly does not relicense those. Exclude the `.syx`, generated factory data and copied patch artwork. |

Any future source import from 8W8 or 9W9 must account for their GPLv3 §7
attribution and origin terms, including in-device credits where applicable.

## Integrated engines

- **TB-303:** `firmware/src/eng_tb303.c` is an original Abrams fixed-point model
  using inherited Jiant primitives. [X0X `512c0da`](https://github.com/charlesvestal/fm1-x0x/tree/512c0daaf25f82c5b70e9eceee195864e7da378c)
  (`firmware/src/dsp/bass303.c`) and Robin Schmidt’s Open303 model (as used in
  [schwung-303 `1c8e203`](https://github.com/charlesvestal/schwung-303/tree/1c8e20381c1f23cbe20c618f248ac173b72d913e))
  were behavioural references; no reference source or factory patch data is shipped.
- **TR-808 and TR-909:** `firmware/src/eng_abrams_drums.c` is an original fixed-point
  implementation with original kits. `tools/gen_abrams_cymbals.py` creates the
  909's cymbal PCM from oscillator and noise models at build time.
  It does not read or redistribute any recordings or ROM data.
- **Juno-106 and Prophet-5:** `firmware/src/eng_juno106.c` and
  `firmware/src/eng_prophet5.c` are original Abrams models based on the
  behaviours described above. No vendor presets, response tables or panel artwork are included.

When importing material, replace candidate entries with the exact revision, installed files, authors, file-specific licence texts, changes and asset clearance evidence. Do not distribute a build containing an unattributed binary, uncleared recording, factory patch, manufacturer logo or copied panel artwork.

For any distributed build, publish its exact complete corresponding source, including the build scripts, generated-input sources and notices. Supply the applicable GPLv3 installation information for covered device distributions. Keep JieLi toolchain acquisition instructions with the source; do not bundle or publish the toolchain without redistribution rights.
