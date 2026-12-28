# Contributing to Advanced Reverb

Thank you for your interest in contributing! This guide will help you get started.

## Code of Conduct

This project follows the [Contributor Covenant Code of Conduct](CODE_OF_CONDUCT.md). By participating, you are expected to uphold this code.

## Getting Started

### Prerequisites

- CMake 3.25+
- C++20 compiler (Clang 14+, GCC 12+, MSVC 2022+)
- Git

### Building from Source

```bash
git clone --recurse-submodules https://github.com/straplocked/advanced-reverb.git
cd advanced-reverb
cmake -B build
cmake --build build
```

On Linux, install dependencies first:

```bash
sudo apt-get install libasound2-dev libfreetype6-dev libfontconfig1-dev libx11-dev libxrandr-dev libxcursor-dev libxinerama-dev libgl1-mesa-dev libxcomposite-dev
```

### Running the Plugin

After building, the Standalone app is in `build/AdvancedReverb_artefacts/`. On macOS, AU and VST3 are copied to your plugin folders (`-DADVANCED_REVERB_INSTALL=OFF` turns that off).

## Code Style

- **Indentation**: 4 spaces (no tabs)
- **Braces**: Allman-ish style (opening brace on new line for functions/classes)
- **Spacing**: A space before an opening parenthesis: `foo (bar, baz)`
- **File naming**: PascalCase matching class names (`PlateReverb.h`, `PlateReverb.cpp`)
- **Includes**: JUCE headers via module includes, project headers via relative paths

### DSP

`source/dsp` uses no JUCE, so that it can be built and measured alone. Every reverb type is a `reverb::Algorithm`: `update()` gets the settings every 16 samples, `process()` makes sound. Anything that changes during playback goes through a `Ramp` or a fade.

### Audio Thread Safety

Never allocate memory, lock mutexes, or perform I/O on the audio thread. `ParameterReader` reads the parameters from atomics.

## How to Add Things

### Adding a Parameter

1. Add its ID to `source/parameters/ParameterIDs.h`
2. Add a field to `ReverbParameters` in `source/dsp/ReverbTypes.h`
3. Add a line to the table in `source/parameters/ParameterTable.cpp`: range, default, unit, field. The host parameter, the text and the reading all follow from it
4. Add a control in `source/ui/components/ControlPanel.cpp` and its text in `source/ui/help/HelpTextDatabase.h`
5. If it changes the sound smoothly, add it to the list in the constructor of `ReverbEngine`

### Adding a Reverb Type

1. Add it at the end of `ReverbMode`, so that sessions keep their type, and raise `kNumModes`
2. Write a `reverb::Algorithm`, or a new shape for `TankReverb`, and create it in `ReverbEngine.cpp`
3. Run `AdvancedReverbTests Engine`: it prints the level of every type. Set `kModeLevel` so that the new one matches
4. Name, colour (`ColourPalette::forMode`), icon (`ModeBar`), controls (`controlsFor`) and help text

### Adding a Factory Preset

Add it to `source/presets/FactoryPresets.cpp` with a category and a hint (see `docs/presets.md`).

## Pull Request Process

1. **Fork** the repository and create a feature branch from `main`
2. **Make your changes** following the code style above
3. **Test** your changes:
   - Build successfully on your platform
   - Test in at least one DAW (or standalone)
   - Verify no audio glitches or crashes
4. **Commit** with clear, descriptive messages
5. **Open a PR** against `main` with a description of what changed and why

### What Makes a Good PR

- Focused on a single change or feature
- Includes a clear description of the problem and solution
- Follows existing code style and patterns
- Does not introduce new compiler warnings
- Has been tested with real audio

## Reporting Issues

Use [GitHub Issues](https://github.com/straplocked/advanced-reverb/issues) to report bugs or request features. Please include:

- **Bug reports**: OS, DAW, plugin format, sample rate, buffer size, steps to reproduce
- **Feature requests**: Use case description and proposed solution

## Questions?

Open a [Discussion](https://github.com/straplocked/advanced-reverb/discussions) for questions about the codebase, architecture, or development.
