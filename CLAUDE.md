# CLAUDE.md -- Advanced Reverb

JUCE 8 reverb plugin (VST3/AU/CLAP/Standalone). Sister of the other Advanced plugins; the skeleton comes from the gate.

![Advanced Reverb](docs/images/plugin-screenshot.png)

## Shared code (pfs-core)

Fonts, value formatting, the help overlay, presets, MIDI learn, the scaled window and the track link live in the JUCE module `libs/pfs-core` (submodule, repo straplocked/pfs-core), namespace `pfs`. Change shared code there and keep all Advanced plugins building.

`tests/ConformanceTests.cpp` runs the shared conformance tests (`libs/pfs-core/test/README.md`): buffer sizes, latency, bypass, bad input, state, allocations, clicks.

## Build and test

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release -DADVANCED_REVERB_BUILD_TESTS=ON -DADVANCED_REVERB_INSTALL=OFF && cmake --build build
./build/tests/AdvancedReverbTests            # or with the start of a name, such as Engine, to run a part
```

Groups by name can run side by side. Docs images: `tools/capture_screenshots.sh` (Linux, Xvfb).

## Rules

- The audio thread never allocates, locks or does I/O.
- `source/dsp` is free of JUCE. Settings change every 16 samples (`kTick`) and are ramped in between.
- `ParameterTable.cpp` is the only list of parameters: range, text and target in one line. New types go to the end of `ReverbMode`, so that sessions keep working.
- A type that cannot hold its own tail returns false from `canHold()`; the engine then holds it in a tank of its own.
- After changing the sound of a type, run the Engine tests: they check decay time, level against the others, freeze, infinite and spillover.
- Presets never touch the parameters in `PresetManager::isGlobal()`: bypass, freeze, infinite, view, and the mix while it is locked.
- Never `git commit -a`: it can commit changes inside the submodules.

## Where things are

See [docs/architecture.md](docs/architecture.md). Adding a parameter, type or preset: [CONTRIBUTING.md](CONTRIBUTING.md).
