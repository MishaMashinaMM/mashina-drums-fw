# MASHINA DRUMS — FM1 drum performance firmware

**MASHINA DRUMS** turns the M-VAVE FM1 into a dedicated finger-drumming instrument and live percussion sound module. Four tracks, 16 dual-layer pads per track, six sound engines. No sequencer or melodic synthesizer.

![MASHINA DRUMS — six engines, dual-layer pads, live modulation and performance banks](docs/mashina-overview.svg)

**Release candidate for hardware testing.** Core performance and storage functions have passed FM1 testing. Final refined factory kits, newer flash revision testing and the public release are pending. This branch is not a public hardware release.

## Performance features

| Feature | What you can do |
| --- | --- |
| **Six drum engines** | DRUM-X (8 sounds), DRUM-LAB (10), DRUM-AC and DRUM-IND (12 each), DRUM-808 and DRUM-909 (16 each). Choose independently for each layer. |
| **Four tracks × 16 pads × two layers** | Mix engines freely, assign MIDI notes and channels, set independent layer volume, pitch, pan, velocity zones and timing. |
| **Live articulation** | Per-pad choke groups and overlap/restart retrigger, per-layer velocity curve and velocity-to-timbre. |
| **LFO** | Independent layer modulation of level, pan, pitch, tone and FX; five waveforms, free or triggered. Classic pitch modulates at onset. |
| **HUMANIZE** | Per-hit random pitch, velocity, timing and tone variation, independently by layer. |
| **ALTERNATE** | Four independent gain multipliers for two alternating hits of a pad. |
| **BANK MODE** | Three live setups: original, A, B. Set membership per layer; PLAY and OCT−/OCT+ switch all four tracks. |
| **Mixer and effects** | Track and pad levels, track tuning, additive timing, chorus, delay, reverb, distortion and three-band EQ. |
| **External MIDI** | Independent track RX (including ANY), per-pad note/channel and 32 assignable CC macros. Up to two compatible Bluetooth MIDI controllers plus wired MIDI, with independent input routing. |
| **32 kit slots** | 16 USER (001–016) and 16 LIBRARY (017–032). Eight projects × four A–D sections, each referencing one to four kits and retaining mixer, EQ, global FX and macros. |
| **Live recall** | Hold REC and select A–D with FX / SEL / ENV / LFO. GLO + OCT− panic. |
| **Adaptive polyphony** | Shared voice capacity adapts to sound complexity and effects; two cores distribute the work. |
| **RESTORE LAST** | Automatic performance save and restore, including unsaved kit adjustments; SAVE, LOAD and ERASE stop sounding voices before storage. |
| **AUDIO OUT** | Global stereo or clipping-safe averaged mono for the analog output; USB audio stays stereo. |
| **KNOB SPEEDUP** | Fast turns sweep wide parameter ranges and long lists; slow turns remain precise. Circular character selection when naming kits and projects. |
| **Complete panel** | Every function button has a dedicated use; HOME opens the system menu. No song sequencer. |

## User manuals

[English](docs/MASHINA_MANUAL.md) · [Српски](docs/MASHINA_MANUAL.sr.md) · [Español](docs/MASHINA_MANUAL.es.md) · [Русский](docs/MASHINA_MANUAL.ru.md) · [日本語](docs/MASHINA_MANUAL.ja.md) · [हिन्दी](docs/MASHINA_MANUAL.hi.md)

## Try the emulator

Open [the current branch's build workflow](https://github.com/MishaMashinaMM/mashina-drums-fw/actions/workflows/classic-integration.yml?query=branch%3Aweighted-polyphony), choose a successful run, and download **mashina-drums-classic-emulator**. Extract and serve the folder with a local HTTP server (e.g. `python -m http.server 8000`), then open `http://localhost:8000`.

The emulator includes the physical panel, all six engines, kit/project storage and a simulated Bluetooth MIDI panel. Export browser data before changing builds.

## Kits and projects

Create a complete kit with 16 pads and two layers per pad, then save it in USER. Each project section references one to four kit slots; changes to a shared kit affect every referencing section. Save edited kits before saving project sections. The dedicated **DRUMS Web Library** supports portable JSON collections, any USER/LIBRARY destination, project bundles, complete backup/restore and verified write queues. Download the **mashina-drums-web-library** artifact from a successful integrated workflow, extract it, serve it locally with `python -m http.server 8000`, and open `http://localhost:8000`. Use Chrome or Edge with USB MIDI SysEx permission. The 16 factory drafts can be added to collections offline. The original MASHINA Web Editor and 96-slot Web Library are **not compatible**.

## Hardware-test installation

Download **mashina-drums-v1.0-web-installer** from a successful [hardware-test workflow](https://github.com/MishaMashinaMM/mashina-drums-fw/actions/workflows/drums-device-test.yml?query=branch%3Aweighted-polyphony). Extract the artifact, serve it locally and follow the instructions in Chrome or Edge. Both original and newer FM1 flash revisions are recognized; physical testing of the newer revision remains pending. Do not flash an inherited installer. Back up data before any firmware change; incompatible firmware uses a different storage layout.

## Credits and license

MASHINA DRUMS by **Misha Mashina**. Based on [JIANT by Juan Ignacio Antonucci (Juan Jiant)](https://github.com/juanjiant-bit/JIANT) and [Felucca](https://github.com/hugelton/Felucca) by Hügelton Instruments. Classic engines adapted from [X0X by Charles Vestal](https://github.com/charlesvestal/fm1-x0x). Bluetooth MIDI based on [Melodee / Optimist](https://github.com/keremimo/melodee).

[GPL-3.0-only](LICENSE). Source credits and third-party licenses remain intact. Legacy upstream manuals and technical documents are historical references, not DRUMS operating instructions.

**Experimental DRUM-SMP:** the SAMPLES tab prepares up to 16 variable-length audio slots sharing one memory budget. Import, preview, read and replace sample collections via Web Library. Stop external sequencers before writing. FM1 enters PANIC MODE during upload and automatically activates verified samples; no restart required. Save sample collections before writing because an interrupted upload can erase them. This experimental branch is not yet hardware-verified. Export your existing 32+32 backup before moving to the compact kit layout. Import old backups as portable kit/project collections rather than restoring their original slot numbers.

DRUM-SMP uses a shared 228,864-byte sample bank (up to 28.61 s at 8 kHz). New installations start with empty sample slots. Before updating firmware, use SAMPLES → Read FM1 → Save collection, and restore the collection afterward if needed. Firmware updates may erase sample audio; compatible kit and project storage is unchanged.

When upgrading from the earlier dual-bank DRUM-SMP preview, save its sample collection with the matching previous Web Library first. The new single-bank format uses the same portable collection JSON but does not read the old on-device bank.
