# Abrams on Android

**Abrams Probe** (`android/probe`, 0.4) is built by GitHub Actions (`.github/workflows/android.yml`) on every push that
touches `android/`: the one-screen test of what a phone does with the FM-1's USB audio (channel counts, its own USB
driver, the mic through the FM-1 and back). Kept for diagnosing a phone; see [probe/README.md](probe/README.md).

| | What it is | APK |
|---|---|---|
| **Abrams Probe** (`android/probe`, 0.4) | What a phone does with the FM-1 over USB: the channels Android passes, the stream read directly, the round trip. | `abrams-probe.apk` |

Download it from the [Abrams Pages site](https://drbscl.github.io/abrams/app/abrams-probe.apk) after a Pages build,
or from a branch build: **Actions → Abrams Android Probe → Artifacts → `abrams-probe`**. The old `app/jiant-probe.apk`
path remains available on the same site for older links. Android 10 or later and a USB-C data cable are required.

## On the FM-1

In Abrams, hold **HOME**, open **USB → USB AUDIO**, choose a mode and close Settings to apply it.
On older JIANT firmware look under **MENU → SYSTEM → USB**; unplug and reconnect if the phone does not see the change.

| Mode | Channels to the host |
|---|---|
| **STEMS+IN** | 10: T1–T6, FX L R, VOX (your voice as the last live track mixed it), DRY (your voice as it came); the host's audio comes in as the voice |
| **STEMS** | 8: T1–T6, FX L R |
| STEREO / CONSOLE / IN+OUT | 2: the master |

The tracks are each mono, before the master (no leveler, limiter or MASTER knob): their sum with the FX return is the
mix as the FM-1's buses hear it. USB LEVEL at −6 dB or lower gives headroom.
For upstream JIANT, clean STEMS recordings require firmware **0.9.8** or later.

## Building

JDK 17 and Gradle 8.9 (the workflow's versions):

```sh
gradle -p android/probe assembleDebug
```
