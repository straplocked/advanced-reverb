/*
 * Advanced Reverb - Open-source reverb plugin
 * Copyright (C) 2026 Advanced Reverb contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "ParameterTable.h"
#include "ParameterIDs.h"
#include "ParameterLayout.h"
#include "../utils/Constants.h"
#include <pfs_core/pfs_core.h>

namespace ParameterTable
{

juce::StringArray getModeNames()
{
    return { "Room", "Chamber", "Hall", "Plate", "Spring", "Shimmer", "Bloom", "Cloud", "Choir", "Tape", "Nonlinear", "Swell" };
}

namespace
{
    struct Division { const char* name; float beats; };
    constexpr Division kDivisions[] {
        { "Free", 0.0f }, { "1/64", 0.0625f }, { "1/32", 0.125f }, { "1/16T", 1.0f / 6.0f }, { "1/16", 0.25f }, { "1/16.", 0.375f },
        { "1/8T", 1.0f / 3.0f }, { "1/8", 0.5f }, { "1/8.", 0.75f }, { "1/4T", 2.0f / 3.0f }, { "1/4", 1.0f }, { "1/4.", 1.5f },
        { "1/2", 2.0f }, { "1/1", 4.0f }
    };
}

juce::StringArray getSyncNames()
{
    juce::StringArray names;
    for (const auto& d : kDivisions)
        names.add (d.name);
    return names;
}
float getSyncBeats (int index) { return kDivisions[juce::jlimit (0, (int) std::size (kDivisions) - 1, index)].beats; }

const std::vector<Float>& floats()
{
    using namespace ParamIDs;
    using P = ReverbParameters;
    using U = Unit;
    static const std::vector<Float> list {
        { kDecay,      "Decay",      Constants::kMinDecay, Constants::kMaxDecay, 3.0f, 2.0f, U::seconds, &P::decay, 1.0f },
        { kPreDelay,   "Pre-delay",  0.0f, Constants::kMaxPreDelayMs, 150.0f, 0.0f, U::milliseconds, &P::preDelayMs, 1.0f },
        { kSize,       "Size",       0.0f, 100.0f, 0.0f, 50.0f, U::percent, &P::size, 0.01f },
        { kDiffusion,  "Diffusion",  0.0f, 100.0f, 0.0f, 70.0f, U::percent, &P::diffusion, 0.01f },
        { kLowDecay,   "Low Decay",  0.25f, 2.0f, 1.0f, 1.0f, U::factor, &P::lowDecay, 1.0f },
        { kHighDecay,  "High Decay", 0.1f, 2.0f, 0.5f, 0.5f, U::factor, &P::highDecay, 1.0f },
        { kModDepth,   "Mod Depth",  0.0f, 100.0f, 0.0f, 30.0f, U::percent, &P::modDepth, 0.01f },
        { kModRate,    "Mod Rate",   0.05f, 8.0f, 0.8f, 0.6f, U::hertz, &P::modRate, 1.0f },
        { kTone,       "Tone",       -100.0f, 100.0f, 0.0f, 0.0f, U::tone, &P::tone, 0.01f },
        { kLowCut,     "Low Cut",    Constants::kMinLowCut, Constants::kMaxLowCut, 200.0f, 20.0f, U::frequency, &P::lowCut, 1.0f },
        { kHighCut,    "High Cut",   Constants::kMinHighCut, Constants::kMaxHighCut, 5000.0f, 20000.0f, U::frequency, &P::highCut, 1.0f },
        { kWidth,      "Width",      0.0f, 200.0f, 0.0f, 100.0f, U::percent, &P::width, 0.01f },
        { kDrive,      "Drive",      0.0f, 100.0f, 0.0f, 0.0f, U::percent, &P::drive, 0.01f },
        { kDuck,       "Duck",       0.0f, 100.0f, 0.0f, 0.0f, U::percent, &P::duck, 0.01f },
        { kDuckRelease, "Duck Release", 20.0f, 2000.0f, 250.0f, 250.0f, U::milliseconds, &P::duckRelease, 1.0f },
        { kReverseTime, "Reverse Time", 100.0f, Constants::kMaxReverseMs, 1000.0f, 1000.0f, U::milliseconds, &P::reverseMs, 1.0f },
        { kMix,        "Mix",        0.0f, 100.0f, 0.0f, 30.0f, U::percent, &P::mix, 0.01f },
        { kOutputGain, "Output",     -24.0f, 24.0f, 0.0f, 0.0f, U::decibels, &P::outputGainDb, 1.0f },

        { kDistance,       "Distance",         0.0f, 100.0f, 0.0f, 50.0f, U::percent, &P::distance, 0.01f },
        { kPlateMetal,     "Plate Metal",      0.0f, 100.0f, 0.0f, 30.0f, U::percent, &P::plateMetal, 0.01f },
        { kSpringDwell,    "Spring Dwell",     0.0f, 100.0f, 0.0f, 30.0f, U::percent, &P::springDwell, 0.01f },
        { kSpringTension,  "Spring Tension",   0.0f, 100.0f, 0.0f, 50.0f, U::percent, &P::springTension, 0.01f },
        { kShimmerAmount,  "Shimmer Amount",   0.0f, 100.0f, 0.0f, 50.0f, U::percent, &P::shimmerAmount, 0.01f },
        { kShimmerPitch1,  "Shimmer Pitch 1", -12.0f, 24.0f, 0.0f, 12.0f, U::semitones, &P::shimmerPitch1, 1.0f },
        { kShimmerPitch2,  "Shimmer Pitch 2", -12.0f, 24.0f, 0.0f, 7.0f, U::semitones, &P::shimmerPitch2, 1.0f },
        { kShimmerBalance, "Shimmer Balance",  0.0f, 100.0f, 0.0f, 25.0f, U::percent, &P::shimmerBalance, 0.01f },
        { kBloomTime,      "Bloom Time",       0.1f, 3.0f, 0.9f, 0.8f, U::seconds, &P::bloomTime, 1.0f },
        { kBloomHarmonics, "Bloom Harmonics",  0.0f, 100.0f, 0.0f, 0.0f, U::percent, &P::bloomHarmonics, 0.01f },
        { kCloudHaze,      "Cloud Haze",       0.0f, 100.0f, 0.0f, 50.0f, U::percent, &P::cloudHaze, 0.01f },
        { kCloudEnsemble,  "Cloud Ensemble",   0.0f, 100.0f, 0.0f, 40.0f, U::percent, &P::cloudEnsemble, 0.01f },
        { kChoirVowel,     "Choir Vowel",      0.0f, 100.0f, 0.0f, 50.0f, U::percent, &P::choirVowel, 0.01f },
        { kChoirIntensity, "Choir Intensity",  0.0f, 100.0f, 0.0f, 60.0f, U::percent, &P::choirIntensity, 0.01f },
        { kChoirMotion,    "Choir Motion",     0.0f, 100.0f, 0.0f, 30.0f, U::percent, &P::choirMotion, 0.01f },
        { kTapeTime,       "Tape Time",        40.0f, Constants::kMaxTapeMs, 400.0f, 400.0f, U::milliseconds, &P::tapeMs, 1.0f },
        { kNonlinearRepeats, "Nonlinear Repeats", 0.0f, 100.0f, 0.0f, 0.0f, U::percent, &P::nonlinearRepeats, 0.01f },
        { kSwellRise,      "Swell Rise",       50.0f, 5000.0f, 700.0f, 600.0f, U::milliseconds, &P::swellRiseMs, 1.0f },
    };
    return list;
}

const std::vector<Choice>& choices()
{
    using namespace ParamIDs;
    using P = ReverbParameters;
    static const std::vector<Choice> list {
        { kMode,          "Type",           getModeNames(), (int) ReverbMode::hall, nullptr },
        { kPreDelaySync,  "Pre-delay Sync", getSyncNames(), 0, nullptr },
        { kDrivePlace,    "Drive Place",    { "Input", "Tail" }, 0, nullptr },
        { kReverseSync,   "Reverse Sync",   getSyncNames(), 0, nullptr },
        { kWalls,         "Walls",          { "Soft", "Wood", "Tile" }, 1, &P::walls },
        { kHallType,      "Hall Type",      { "Concert", "Arena" }, 0, &P::hallType },
        { kPlateType,     "Plate Type",     { "Steel", "Gold", "Vintage" }, 0, &P::plateType },
        { kSpringCount,   "Springs",        { "One", "Two", "Three" }, 2, &P::springCount },
        { kShimmerSource, "Shimmer Source", { "Input", "Feedback", "Both" }, 1, &P::shimmerSource },
        { kChoirRegister, "Choir Register", { "Bass", "Tenor", "Alto", "Soprano" }, 1, &P::choirRegister },
        { kTapeSync,      "Tape Sync",      getSyncNames(), 0, nullptr },
        { kTapeHeads,     "Tape Heads",     { "One", "Two", "Three", "Four" }, 3, &P::tapeHeads },
        { kTapeSpacing,   "Tape Spacing",   { "Even", "Swing", "Golden", "Cluster" }, 0, &P::tapeSpacing },
        { kNonlinearShape, "Nonlinear Shape", { "Gate", "Reverse", "Swoosh", "Ramp", "Pulse" }, 0, &P::nonlinearShape },
    };
    return list;
}

const std::vector<Switch>& switches()
{
    using namespace ParamIDs;
    using P = ReverbParameters;
    static const std::vector<Switch> list {
        { kFreeze,   "Freeze",    &P::freeze },
        { kInfinite, "Infinite",  &P::infinite },
        { kReverse,  "Reverse",   &P::reverse },
        { kSwellDry, "Swell Dry", &P::swellDry },
        { kCompact,  "Mini View", nullptr },
    };
    return list;
}

juce::String toText (Unit unit, float v)
{
    using pfs::ValueText::fixed;
    switch (unit)
    {
        case Unit::percent:      return juce::String (juce::roundToInt (v)) + " %";
        case Unit::seconds:      return fixed (v, v < 9.95f ? 2 : 1) + " s";
        case Unit::milliseconds: return v >= 999.5f ? fixed (v * 0.001f, 2) + " s" : fixed (v, v < 9.95f ? 1 : 0) + " ms";
        case Unit::hertz:        return fixed (v, 2) + " Hz";
        case Unit::frequency:    return v >= 999.5f ? fixed (v * 0.001f, 1) + " kHz" : fixed (v, 0) + " Hz";
        case Unit::decibels:     return fixed (v, 1) + " dB";
        case Unit::semitones:    { const auto t = fixed (v, std::abs (v - std::round (v)) < 0.005f ? 0 : 2); return (v > 0.0f ? "+" : "") + t + " st"; }
        case Unit::factor:       return "x " + fixed (v, 2);
        case Unit::tone:         { const int n = juce::roundToInt (v); return n == 0 ? juce::String ("Flat") : (n > 0 ? "Bright " : "Dark ") + juce::String (std::abs (n)); }
    }
    return {};
}

namespace
{
    float fromText (Unit unit, const juce::String& text)
    {
        const auto t = text.trim().toLowerCase();
        float v = t.retainCharacters ("0123456789.-").getFloatValue();
        if (unit == Unit::frequency && t.containsChar ('k'))
            v *= 1000.0f;
        if (unit == Unit::milliseconds && t.containsChar ('s') && ! t.contains ("ms"))
            v *= 1000.0f;
        if (unit == Unit::seconds && t.contains ("ms"))
            v *= 0.001f;
        if (unit == Unit::tone && t.startsWith ("dark"))
            v = -std::abs (v);
        return v;
    }
}

} // namespace ParameterTable

juce::AudioProcessorValueTreeState::ParameterLayout ParameterLayout::createLayout()
{
    using namespace ParameterTable;
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    // The type comes first, so that hosts list it first
    auto addChoice = [&layout] (const Choice& c)
    {
        layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { c.id, 1 }, c.name, c.items, c.defaultValue));
    };
    addChoice (choices().front());

    for (const auto& f : floats())
    {
        juce::NormalisableRange<float> range (f.minimum, f.maximum);
        if (f.centre > 0.0f)
            range.setSkewForCentre (f.centre);
        const auto unit = f.unit;
        layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { f.id, 1 }, f.name, range, f.defaultValue,
            juce::AudioParameterFloatAttributes()
                .withStringFromValueFunction ([unit] (float v, int) { return toText (unit, v); })
                .withValueFromStringFunction ([unit] (const juce::String& text) { return fromText (unit, text); })));
    }
    for (size_t i = 1; i < choices().size(); ++i)
        addChoice (choices()[i]);
    for (const auto& s : switches())
        layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { s.id, 1 }, s.name, false));
    layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { ParamIDs::kBypass, 1 }, "Bypass", false));
    return layout;
}

void ParameterReader::init (juce::AudioProcessorValueTreeState& state)
{
    auto raw = [&state] (const char* id)
    {
        auto* value = state.getRawParameterValue (id);
        jassert (value != nullptr);
        return value;
    };
    for (const auto& f : ParameterTable::floats())   floats.push_back (raw (f.id));
    for (const auto& c : ParameterTable::choices())  choices.push_back (raw (c.id));
    for (const auto& s : ParameterTable::switches()) switches.push_back (raw (s.id));
    mode = raw (ParamIDs::kMode);
    drivePlace = raw (ParamIDs::kDrivePlace);
    preDelaySync = raw (ParamIDs::kPreDelaySync);
    tapeSync = raw (ParamIDs::kTapeSync);
    reverseSync = raw (ParamIDs::kReverseSync);
}

ReverbParameters ParameterReader::read (double bpm) const
{
    ReverbParameters p;
    const auto& f = ParameterTable::floats();
    for (size_t i = 0; i < f.size(); ++i)
    {
        float value = floats[i]->load (std::memory_order_relaxed);
        // On Apple silicon a range that is centred on 0 returns -0.0000008 for it
        if (std::abs (value) < 1.0e-5f * (f[i].maximum - f[i].minimum))
            value = 0.0f;
        p.*(f[i].target) = value * f[i].scale;
    }
    const auto& c = ParameterTable::choices();
    for (size_t i = 0; i < c.size(); ++i)
        if (c[i].target != nullptr)
            p.*(c[i].target) = (int) choices[i]->load (std::memory_order_relaxed);
    const auto& s = ParameterTable::switches();
    for (size_t i = 0; i < s.size(); ++i)
        if (s[i].target != nullptr)
            p.*(s[i].target) = switches[i]->load (std::memory_order_relaxed) >= 0.5f;

    p.mode = (ReverbMode) juce::jlimit (0, kNumModes - 1, (int) mode->load (std::memory_order_relaxed));
    p.driveAfter = drivePlace->load (std::memory_order_relaxed) >= 0.5f;

    auto applyTempo = [bpm] (Raw sync, float& ms, float limit)
    {
        const float beats = ParameterTable::getSyncBeats ((int) sync->load (std::memory_order_relaxed));
        if (beats > 0.0f)
            ms = juce::jmin (limit, beats * (float) (60000.0 / juce::jlimit (20.0, 999.0, bpm)));
    };
    applyTempo (preDelaySync, p.preDelayMs, Constants::kMaxPreDelayMs);
    applyTempo (tapeSync, p.tapeMs, Constants::kMaxTapeMs);
    applyTempo (reverseSync, p.reverseMs, Constants::kMaxReverseMs);
    return p;
}
