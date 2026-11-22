# Abrams FM1 Firmware — Product & Technical Design Specification

**Project:** Abrams  
**Status:** Draft v0.1 — design baseline, not an implementation claim  
**Date:** 16 November 2026  
**Platform:** M-VAVE FM1  
**Foundation:** Jiant firmware (GPL-3.0-only)

> **Product thesis:** Preserve Jiant’s fast, playable groovebox workflow and effects while adding faithful classic instrument engines and a more restrained, hardware-inspired visual identity.

## 1. Executive summary

Create an open-source Jiant-based firmware for the M-VAVE FM1. Retain Jiant’s sequencer, flexible tracks, core synthesis capabilities, performance controls, existing effects and punch-ins. Remove unwanted animal/voice-themed synthesis engines and purely decorative animations. Add TR-808, TR-909, TB-303, Juno-106 and Prophet-5 emulations; retain Jiant’s FM6 engine. Provide a minimal system UI with selectable colour variants inspired by FM1 hardware models, plus instrument-specific pages inspired by their real-world front panels (Guitar Rig-style module identity). Keep GPL-3.0-only compatibility and independently clear all third-party assets.

## 2. Product principles

1. **Jiant first.** Preserve its button/encoder mappings, sequencing and performance character wherever practical.
2. **Authentic sound first.** Port existing, appropriately licensed DSP models instead of substituting generic presets.
3. **Conservative scope.** Retain existing FX rather than porting Araminta’s reorderable chain in v1.
4. **Simplify, do not gut.** Remove only specifically unwanted engines/animations initially; profile before pruning anything else.
5. **Readable at FM1 scale.** Static, high-contrast screen design with functional feedback rather than decorative motion.
6. **Personality without inconsistency.** Instrument skins change visual grouping and palette, not core navigation conventions.
7. **Reproducible and redistributable.** Build scripts, source provenance, third-party notices and licence tracking from day one.

## 3. Scope and priorities

### P0 — Required for first release

- Fork a pinned, tested Jiant commit; boot and operate on actual FM1 hardware.
- Preserve Jiant sequencer, existing FX, punch-ins, song/performance functionality and flexible track-to-engine assignment unless a specific incompatibility is documented.
- Retain Jiant FM6 and useful existing engines, including DRUM-X and ANALOG.
- Remove ANIMAL and VOICE engines (subject to identifying exact implementation names and dependencies).
- Remove decorative animations; retain functional metering, selection/playhead/parameter feedback.
- Add faithful TR-808, TR-909, TB-303, Juno-106 and Prophet-5 DSP engines.
- Global UI themes: default neutral scheme plus colour variants reflecting verified FM1 hardware colourways; allow manual selection.
- Distinctive instrument edit skins for 808, 909, 303, Juno, Prophet and FM6.
- Licence/provenance inventory, source publication policy and asset audit.

### P1 — Target improvements, if supported by profiling

- 808 and 909 drum-voice mixing inside a kit or sensible cross-kit routing without consuming one full sequencer track per individual drum sound.
- Patch browser with factory-safe original presets and user preset save/load.
- Preset format migrations and versioned project compatibility.
- CPU-load, drop-out and peak meters in development diagnostics.
- Optimised voice limits and resource reuse with per-engine presets.

### Deferred / out of scope for v1

- JX-8P (explicitly deferred).
- Araminta FX-chain port and arbitrary reorderable chains.
- New group-bus FX topology beyond whatever Jiant already exposes.
- Pixel-perfect reproduction of trademarked hardware artwork or official factory preset redistribution without rights.
- Hardcoded one-engine-per-track restrictions.
- Removing other Jiant synthesis engines without benchmark evidence.

## 4. Instrument roster and integration

| Engine | Role | Proposed reference | Acceptance criterion |
|---|---|---|---|
| TR-808 | Analogue-style drums | X0X / 8W8 | Characterful per-drum modelling and controllable voice parameters |
| TR-909 | Hybrid drum machine | X0X / 9W9 | Modelled drums plus correctly licensed cymbal/hat assets |
| TB-303 | Monophonic acid bass | Open303 via X0X | Authentic slide/accent timing, filter and envelope behaviour |
| Juno-106 | Six-voice DCO polysynth | FM-106 / KR-106 | DCO/HPF/VCF/VCA, envelopes, chorus and voice handling |
| Prophet-5 | Vintage poly synth | Melodee Prophet implementation | Dual oscillator, Poly-Mod, envelope/filter character; programme compatibility when lawful |
| FM6 | Six-operator digital FM | Existing Jiant implementation | Preserve compatibility, algorithms and editing workflow |
| Other Jiant engines | Existing synthesis palette | Jiant | Kept by default except identified animal/vocal engines |

### Emulation requirements

- Prefer independently documented DSP code provenance and verified licensing; no unreviewed binary blobs.
- Each engine must implement a common note/event, parameter, preset and block-render adapter without flattening unique synthesis controls.
- Preserve native idiosyncrasies: 303 slides and accents, drum choke groups, Juno chorus, Prophet Poly-Mod, FM algorithms.
- Avoid claiming bit-perfect emulation: validate perceptual similarity and feature fidelity against references.
- Polyphony and simultaneous engine counts remain measurement-driven, not fixed promises.

## 5. Jiant workflow and interaction model

- Preserve six flexible sequencer tracks as the working assumption; confirm against the pinned Jiant revision.
- Retain steps, live recording, parameter locks, probability, ratchets, pattern/song navigation, punch-ins and existing transport behaviour where supported upstream.
- One consistent control grammar across sound engines: track select → engine page → parameter group → parameter edit.
- All instrument-specific controls should be accessible through existing buttons/encoders, with context labels on screen.
- Preserve seamless pattern playback during page navigation; UI must not block DSP or transport scheduling.
- Instrument selection is per track; the default project can showcase the roster, but not impose fixed track identities.

## 6. UI/UX specification

### 6.1 System shell

- Simple layout: status strip (project/pattern/BPM/transport), central page body, contextual encoder/button hints.
- Flat panels, restrained dividers, strong type hierarchy and clear selection focus.
- No mascots, decorative instrument animation or busy transitions.
- Keep real-time information: level/clip meters, step playhead, active automation, note/parameter confirmation.
- Prefer shared widgets for numerical values, sliders, tab selectors, tiny envelopes, operator diagrams and step grids.

### 6.2 Global FM1-colour themes

- Theme tokens: background, surface, text, muted text, accent, active, warning, border and optional panel tint.
- Ship a neutral default, then variants mapped to *verified* retail FM1 enclosure colours. Example palettes (provisional until hardware colourways are confirmed): charcoal/amber, slate/cyan, cream/orange, olive/lime.
- User theme is manually selectable; no assumption that firmware can reliably detect the enclosure colour.
- Maintain readable contrast and visible focus states for every variant.
- Global themes affect shell, sequencer, mixer and status chrome; instrument skins remain recognisable.

### 6.3 Instrument-specific skins

| Instrument | Visual language | Prioritised edit groups |
|---|---|---|
| TR-808 | Dark panel, warm orange/red/yellow accents, compact drum lanes | Voice select, tune, decay, level, accent, mix |
| TR-909 | Light grey instrument panel, orange highlights, crisp blocks | Drum select, tune, decay, attack, level, accent |
| TB-303 | Silver/grey panel, bright control accents, slide/accent badges | Wave, cutoff, resonance, env mod, decay, accent |
| Juno-106 | Dark control strip, coloured section divisions, slider-inspired value bars | DCO, HPF, VCF, VCA, ENV, LFO, chorus |
| Prophet-5 | Warm cream/black with subtle wood-tone frame, vintage group typography | Osc A/B, mixer, Poly-Mod, filter, envelopes, glide |
| FM6 | Technical digital panel, operator-level diagram, clean algorithm view | Algorithm, operators, levels, envelopes, modulation |

Inspired-by skins must not embed original manufacturer logos or copied panel artwork by default. They are navigation- and readability-adapted to the FM1 display, not miniature replicas.

## 7. Audio, mixing and effects

### 7.1 Retained architecture

```text
Jiant Sequencer / MIDI / Performance Control
                 |
    Track 1 ... Track 6 (flexible engine assignment)
                 |
       Per-track engine adapters / voice state
                 |
          Jiant's existing mixer / FX / punch-ins
                 |
                Master output
```

- **Existing Jiant FX are authoritative for v1.** Do not import Araminta routing or invent unverified send/bus capability.
- Ensure all new engines respect Jiant gain staging, FX sends/controls as actually implemented, transport clock and sample-block requirements.
- Test the effects engine with worst-case 808/909 percussion, 303 resonance, poly synth chords and FM transients.
- Keep the output limiter/safety path, if present in the pinned base, and prevent overflow or runaway feedback.

### 7.2 Performance strategy

- Track flash, static RAM, heap/high-water marks, per-engine CPU, audio callback duration and audio underruns.
- Prefer no per-audio-block allocation; preallocate voice and effect state.
- Lazy-initialise nonactive engine runtime state where safe; this does **not** reduce linked firmware flash by itself.
- Avoid asserting full six-voice Juno + Prophet + FM polyphony alongside all drums until measured.
- Define quality/polphony fallbacks and deterministic voice stealing only after profiling.

## 8. Proposed software architecture

```text
firmware/
  app/                  Jiant transport, tracks, pattern/song state
  engines/
    common/             Engine ABI, parameters, voice/event types
    fm6/                Retained Jiant FM
    tr808/              Licensed 8W8 adapter + DSP
    tr909/              Licensed 9W9 adapter + DSP + cleared assets
    tb303/              Open303 adapter + DSP
    juno106/            KR-106 adapter + DSP
    prophet5/           Licensed Melodee-derived adapter + DSP
  audio/                Jiant mixer, existing FX, gain staging
  ui/
    core/               Reusable controls, fonts, navigation
    themes/             FM1 model colour token sets
    skins/              Instrument-specific panel descriptors
  storage/              Presets, schema versions, projects
  diagnostics/          Profiling, audio timing, resource reports
  third_party/          Imported provenance and licences
```

Conceptual layout only; adjust to actual Jiant source tree to minimise patch churn. Maintain clear upstream imports and adapters instead of a wholesale cross-project code merge.

## 9. Licensing and asset policy

**Intended combined firmware licence: GPL-3.0-only, consistent with Jiant's declared licence.** This is a design constraint, not a substitute for checking every actual imported file and transitive dependency.

| Source | Preliminary status | Required action before inclusion |
|---|---|---|
| Jiant | GPL-3.0-only base | Pin commit; keep notices, source and build instructions |
| X0X / 8W8 / 9W9 | Reported GPLv3-compatible | Check original headers, engine files, samples and any dependencies |
| Open303 | Reported MIT | Preserve MIT notice and authorship, verify exact source revision |
| FM-106 / KR-106 | Reported GPLv3-compatible | Check actual engine files and licence variants |
| Melodee Prophet engine | GPLv3-compatible project, potentially mixed third-party content | Review all transplanted files, third-party licences and presets |
| Jiant FM6 / Dexed lineage | Mixed upstream notices | Keep Jiant's existing attribution; audit imported upgrades separately |

**Hard asset rule:** Code, samples, presets, fonts and skins have separate rights. Exclude any ambiguous original manufacturer patches, recordings, logos and panel scans from distributable images. Create original artwork and clean-room presets, or import assets only with explicit redistribution permission. Preserve licence texts and generate `THIRD_PARTY.md` with source URL, commit, file list, author and licence.

Distribution checklist: source availability, install/build information where required by GPLv3, copyright notices, modified-file notices, repository licence, and asset provenance. Confirm legal status before release; current licence assessments are preliminary.

## 10. Milestones and acceptance gates

| Milestone | Deliverable | Gate |
|---|---|---|
| M0 — Baseline | Pinned Jiant build, hardware test harness, resource snapshot | Reproducible flash; no audio regressions |
| M1 — Clean UI | Static shell, themes, removed animal/vocal engines | Input navigation parity; legible on device |
| M2 — Drum machines | 808 and 909 selectable; kits and voice parameters | Stable sequencing and FX; no clipped samples |
| M3 — Bass engine | 303 with slide/accent and patch editor | Correct event timing across BPM changes |
| M4 — Poly synths | Juno-106 and Prophet-5 integrated | No deadline misses in agreed load scenarios |
| M5 — UX completion | Engine skins, presets, project compatibility | Cross-theme accessibility/readability review |
| M6 — Release | Source/licences, CI artifact, user instructions, tests | Full hardware soak and licence/asset audit |

### Functional acceptance tests

- Every engine selectable on any eligible Jiant track.
- Patterns with mixed engines save, reload, and maintain parameters after reboot.
- Note-off, choke, slides, accents and voice-stealing behave correctly.
- Existing FX and punch-ins work with every new engine.
- Stable audio during UI page changes, pattern transitions and sustained multi-engine loads.
- Theme changes do not alter sequencer state or audio behaviour.
- Screen remains readable at real display resolution; no required control depends solely on colour.
- Licence files and source provenance cover every distributed binary and asset.

## 11. Risks and decisions to validate

| Risk / open decision | Impact | Plan |
|---|---|---|
| Actual Jiant source/branch API and memory layout | Port complexity | Inspect pinned commit and establish baseline first |
| CPU budget under mixed modelled voices + effects | Dropouts | Measure worst-case blocks; tune voice allocation |
| Flash budget with all engines | Link failure / trim pressure | Map linker output; remove only targeted/unused code |
| Imported DSP assumptions (sample rate, block size, threading) | Distortion / glitches | Build adapter tests before merging into audio loop |
| Original preset/sample licensing | Distribution risk | Exclude unclear assets until cleared |
| Exact retail FM1 colour variants | Theme mismatch | Verify supported variants before naming final themes |
| Drum kit model and 808/909 intermixing | UX complexity | Prototype kit voice routing after basic ports |
| Preset compatibility across upstream revisions | Data loss | Version schemas and migration tests |

## 12. References and upstream tracking

- Jiant — https://github.com/juanjiant-bit/JIANT
- FM1 X0X (808, 909, 303) — https://github.com/charlesvestal/fm1-x0x
- FM-106 (Juno-106) — https://github.com/patttf/fm-106
- Melodee (Prophet-5 reference) — https://github.com/keremimo/melodee
- Araminta (FX routing reference only, deferred) — https://github.com/Wulgaren/Araminta

**Next engineering action:** Select a known-good Jiant commit, complete a source/dependency/licence inventory, then benchmark the unchanged firmware on actual FM1 hardware before importing any DSP engines.
