# Advanced Reverb

[![License: GPL-3.0](https://img.shields.io/badge/License-GPL--3.0--or--later-blue.svg)](LICENSE)
[![Build](https://github.com/straplocked/advanced-reverb/actions/workflows/build.yml/badge.svg)](https://github.com/straplocked/advanced-reverb/actions/workflows/build.yml)

Twelve reverbs in one plugin, from a small room to a choir that sings your tail, built with [JUCE 8](https://juce.com/). Freeze a tail and play over it, turn it backwards, crush it. A sister of Advanced EQ, Compressor, Limiter, MB, Gate and De-Esser.

![Advanced Reverb with the shimmer](docs/images/plugin-screenshot.png)

*Left: the tail, each ridge a moment further back. Right: how long it lasts, with dots to drag.*

![Changing the reverb type while the old tail rings out](docs/images/reverb-types.gif)

## Reverb types

| Type | What it is |
|---|---|
| **Room** | A real, small space with early reflections |
| **Chamber** | A dense, hard-walled echo chamber |
| **Hall** | A large space, concert or arena |
| **Plate** | A vibrating steel sheet: steel, gold or vintage |
| **Spring** | One to three springs, with drip and boing |
| **Shimmer** | Every pass goes up in pitch, two voices from -12 to +24 semitones |
| **Bloom** | Opens slowly after the note |
| **Cloud** | A huge haze without edges, with a string ensemble inside |
| **Choir** | The tail sings, from ooh to ee, bass to soprano |
| **Tape** | Up to four tape heads that blur into reverb |
| **Nonlinear** | Gated, reversed, swelling or pulsing |
| **Swell** | Every note fades in by itself |

## Features

- **Freeze** holds the tail for ever and lets nothing new in. **Infinite** holds it and keeps adding. **Reverse** plays it backwards in pieces up to 4 s, also in the tempo of the song
- **Tails ring out** when you change the type or the preset
- **Decay from 0.1 to 60 s,** with its own decay for lows and highs
- **Pre-delay up to 2 s,** also as a note length
- **Drive** on the way in or on the tail, never on the dry signal
- **Ducking** keeps the reverb out of the way while you play
- **Tone, low and high cut, width, modulation**
- **No latency**
- **63 presets** for vocals, talk and comedy, drums, guitars, synths, ambient, jams and effects. Save, share and import your own
- **Mix lock** for return tracks, **undo, A/B, MIDI learn, Mini view, resizable window, help on hover**
- **Track link:** shares its spectrum, so Advanced EQ and Advanced MB can show where tracks mask each other
- **[All plugins in one window](https://github.com/straplocked/pfs-core/blob/main/docs/all-plugins.md):** see and change the Advanced plugins of every track from here

| Freeze | Decay |
|---|---|
| ![Freezing a tail](docs/images/freeze.gif) | ![Dragging the decay](docs/images/decay-drag.gif) |

## Formats

VST3, CLAP and Standalone on macOS, Windows and Linux; AU on macOS. AAX if you have the Avid SDK.

## Building

CMake 3.25+ and a C++20 compiler (Clang 14+, GCC 12+, MSVC 2022).

```bash
git clone --recurse-submodules https://github.com/straplocked/advanced-reverb.git
cd advanced-reverb
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

More in [docs/building.md](docs/building.md).

## Documentation

- [Controls](docs/parameters.md)
- [Window and display](docs/ui.md)
- [Presets](docs/presets.md)
- [How the reverbs work](docs/dsp.md)
- [Code overview](docs/architecture.md)

## Contributing

See [CONTRIBUTING.md](CONTRIBUTING.md).

## License

[GNU General Public License v3.0 or later](LICENSE).
