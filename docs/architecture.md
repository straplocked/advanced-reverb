# Code overview

```
in ─┬───────────────────────────────────────────────────────────────── dry ─┐
    └ swell pedal ─ pre-delay ─ drive ─ reverb type(s) ─ hold ─ drive ─ reverse ─ tilt, cuts ─ width ─ ducking ─ mix ─ out
```

Every type that still has a tail keeps running until it is silent, so a change of type never cuts anything off. Silent ones cost nothing.

| Path | Purpose |
|---|---|
| `source/PluginProcessor` | Host interface, state, A/B, bypass, track link |
| `source/PluginEditor` | Window layout |
| `source/dsp/ReverbEngine` | The whole path above |
| `source/dsp/Algorithm.h` | What a reverb type has to offer |
| `source/dsp/TankReverb` | Room, Chamber, Hall, Shimmer, Bloom, Cloud, Choir, Swell |
| `source/dsp/PlateReverb`, `SpringReverb`, `TapeReverb`, `NonlinearReverb` | One type each |
| `source/dsp/Tank.h` | Sixteen delay loops that feed each other: the tail |
| `source/dsp/Diffuser.h`, `TapSet.h`, `PitchShifter.h`, `Formants.h` | Parts of the types |
| `source/dsp/TailTools.h` | Reverse and the swell pedal |
| `source/dsp/Basics.h` | Ramps, delay lines, filters, saturation |
| `source/parameters/ParameterTable` | All parameters in one table |
| `source/presets/FactoryPresets.cpp` | The factory presets |
| `source/ui/components/ModeBar` | The twelve buttons |
| `source/ui/components/TailDisplay`, `DecayGraph` | The two displays |
| `source/ui/components/ControlPanel` | All controls |
| `source/ui/help/HelpTextDatabase.h` | Help on hover |

## Tests

| File | Checks |
|---|---|
| `EngineTests` | Decay time, damping, level of the types, freeze, infinite, spillover, reverse, dry signal, pre-delay, ducking, width, sample rates, silence |
| `PresetSoundTests` | Every preset on drums, a voice or chords: audible, not too loud |
| `ConformanceTests` | The shared kit of pfs-core, track link, presets |
| `ProcessorTests` | State, undo, A/B, mix lock, tempo, MIDI learn, layouts |
