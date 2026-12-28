# Building

## Requirements

| Requirement | Version |
|-------------|---------|
| CMake | 3.25+ |
| C++ Standard | C++20 |
| JUCE | 8.0.18 (included as submodule) |

### Platform-Specific

**macOS**: Xcode Command Line Tools or Xcode IDE. Deployment target: macOS 10.13+. Builds universal binary (arm64 + x86_64).

**Windows**: Visual Studio 2022 with C++ workload.

**Linux**: GCC 12+ or Clang 14+. Additional packages: `libasound2-dev`, `libfreetype6-dev`, `libx11-dev`, `libxrandr-dev`, `libxcursor-dev`, `libxinerama-dev`, `libgl1-mesa-dev`, `libxcomposite-dev`.

## Quick Start

```bash
git clone --recurse-submodules https://github.com/straplocked/advanced-reverb.git
cd advanced-reverb
cmake -B build
cmake --build build
```

## Build Configuration

### CMake Options

| Option | Default | Description |
|--------|---------|-------------|
| `ADVANCED_REVERB_BUILD_TESTS` | OFF | Build test suite |
| `ADVANCED_REVERB_INSTALL` | ON | Copy the plugins to your plugin folders after building |
| `AAX_SDK_PATH` | (unset) | Path to AAX SDK for Pro Tools format |
| `CLAP_JUCE_EXTENSIONS_DIR` | `libs/clap-juce-extensions` | Path to CLAP extensions |

### Running the tests

```bash
cmake -B build -DADVANCED_REVERB_BUILD_TESTS=ON
cmake --build build --target AdvancedReverbTests
./build/tests/AdvancedReverbTests             # all tests (exit code 1 on failure)
./build/tests/AdvancedReverbTests Engine      # only those whose name starts with this
```

Tests are JUCE `UnitTest`s in `tests/` that link the plugin's shared-code library.

### Validating with pluginval (Linux, headless)

```bash
xvfb-run -a pluginval --strictness-level 10 --validate-in-process \
  "build/AdvancedReverb_artefacts/Release/VST3/Advanced Reverb.vst3"
```

### Plugin Formats

Formats are selected automatically based on platform and available SDKs:

| Format | Condition |
|--------|-----------|
| Standalone | Always |
| VST3 | Always |
| AU | macOS only |
| CLAP | If `libs/clap-juce-extensions` submodule present |
| AAX | If `AAX_SDK_PATH` is set |

### Compiler Flags

- `-ffast-math` (GCC/Clang) or `/fp:fast` (MSVC) for DSP performance
- `-Wall -Wextra -Wpedantic` (GCC/Clang) or `/W4 /permissive-` (MSVC)
- `-Wno-unused-parameter` to suppress common JUCE warnings

### Preprocessor Definitions

| Define | Value | Purpose |
|--------|-------|---------|
| `JUCE_WEB_BROWSER` | 0 | Disable web browser component |
| `JUCE_USE_CURL` | 0 | Disable curl networking |
| `JUCE_VST3_CAN_REPLACE_VST2` | 0 | Don't replace VST2 plugins |
| `JUCE_DISPLAY_SPLASH_SCREEN` | 0 | No splash screen |
| `ADVANCED_REVERB_VERSION` | "0.1.0" | Version string |

## Build Artifacts

After building, plugins are located in `build/AdvancedReverb_artefacts/`:

```
build/AdvancedReverb_artefacts/
├── Standalone/
│   └── Advanced Reverb.app          (macOS)
├── VST3/
│   └── Advanced Reverb.vst3
└── AU/
    └── Advanced Reverb.component    (macOS only)
```

With `ADVANCED_REVERB_INSTALL` on (default), plugins are automatically installed to system plugin directories:

| Format | macOS Install Path |
|--------|--------------------|
| AU | `~/Library/Audio/Plug-Ins/Components/` |
| VST3 | `~/Library/Audio/Plug-Ins/VST3/` |

## CLAP Support

CLAP format requires the `clap-juce-extensions` submodule:

```bash
git submodule update --init libs/clap-juce-extensions
cmake -B build
cmake --build build
```

CLAP features: `audio-effect`, `reverb`.

## AAX Support (Pro Tools)

Requires the Avid AAX SDK (not publicly distributed):

```bash
cmake -B build -DAAX_SDK_PATH=/path/to/aax-sdk
cmake --build build
```

## Release Build

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

JUCE recommended LTO flags are applied automatically.

## Troubleshooting

**"JUCE not found"**: Ensure submodules are initialized: `git submodule update --init --recursive`

**AU not loading in DAW**: The AU and VST3 are ad-hoc signed when they are copied to your plugin folders. With `ADVANCED_REVERB_INSTALL` off, sign them yourself: `codesign --force --deep --sign - <bundle>`. For distribution, code-sign with a Developer ID certificate.

**High CPU usage**: Try increasing buffer size in your DAW.
