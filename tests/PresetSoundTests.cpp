/*
 * Advanced Reverb - Open-source reverb plugin
 * Copyright (C) 2026 Advanced Reverb contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

// Plays every preset the kind of track it is made for: the reverb must be
// audible and must not drown the track or raise its level much.

#include "PluginProcessor.h"

namespace
{
    constexpr double kRate = 48000.0;
    constexpr double kTwoPi = juce::MathConstants<double>::twoPi;
    using Buffer = juce::AudioBuffer<float>;

    enum class Source { drums, voice, chords };

    Buffer make (Source source)
    {
        Buffer b (2, (int) (8.0 * kRate));
        juce::Random rng (3);
        for (int i = 0; i < b.getNumSamples(); ++i)
        {
            const double t = i / kRate, noise = rng.nextFloat() * 2.0 - 1.0;
            double v = 0.0;
            if (source == Source::drums)
            {
                const double kick = std::fmod (t, 1.0), snare = std::fmod (t + 0.5, 1.0), hat = std::fmod (t, 0.25);
                v = 0.6 * std::exp (-kick * 12.0) * std::sin (kTwoPi * (50.0 * kick + 3.0 * (1.0 - std::exp (-kick * 40.0))))
                    + std::exp (-snare * 16.0) * (0.35 * std::sin (kTwoPi * 190.0 * snare) + 0.25 * noise) + 0.06 * std::exp (-hat * 50.0) * noise;
            }
            else if (source == Source::voice)
            {
                const double at = std::fmod (t, 2.0);
                const double env = at < 1.3 ? std::pow (std::abs (std::sin (kTwoPi * at / 0.52)), 0.5) * std::min (1.0, (1.3 - at) / 0.03) : 0.0;
                for (int h = 1; h <= 16; ++h)
                    v += 0.2 / h * env * std::sin (kTwoPi * 150.0 * h * t);
                v += 0.015 * env * noise;
            }
            else
            {
                const double at = std::fmod (t, 2.0);
                for (double f : { 147.0, 220.0, 294.0, 370.0 })
                    for (int h = 1; h <= 6; ++h)
                        v += 0.09 / h * std::min (1.0, at / 0.005) * std::exp (-at * (1.0 + 0.5 * h)) * std::sin (kTwoPi * f * h * t);
            }
            b.setSample (0, i, (float) v);
            b.setSample (1, i, (float) v);
        }
        return b;
    }

    float level (const Buffer& b)
    {
        double sum = 0.0;
        const int from = b.getNumSamples() / 4;
        for (int i = from; i < b.getNumSamples(); ++i)
            sum += 0.5 * (b.getSample (0, i) * b.getSample (0, i) + b.getSample (1, i) * b.getSample (1, i));
        return (float) (10.0 * std::log10 (sum / (b.getNumSamples() - from) + 1.0e-20));
    }
}

class PresetSoundTests : public juce::UnitTest
{
public:
    PresetSoundTests() : juce::UnitTest ("Presets on their tracks", "AdvancedReverb") {}

    void runTest() override
    {
        beginTest ("The reverb of every preset is audible and fits its track");
        const Buffer tracks[] { make (Source::drums), make (Source::voice), make (Source::chords) };
        AdvancedReverbProcessor p;
        const auto all = p.getPresetManager().getAllPresets();
        for (size_t index = 0; index < all.size(); ++index)
        {
            const auto& preset = all[index];
            const auto source = preset.category == "Drums" || preset.category == "Jams" ? Source::drums
                              : preset.category == "Vocals" || preset.category == "Talk & Comedy" ? Source::voice : Source::chords;
            Buffer b = tracks[(int) source];
            Buffer dry = b;
            p.prepareToPlay (kRate, 512);
            p.getPresetManager().applyPreset ((int) index);
            juce::MidiBuffer midi;
            for (int i = 0; i + 512 <= b.getNumSamples(); i += 512)
            {
                Buffer part (b.getArrayOfWritePointers(), 2, i, 512);
                p.processBlock (part, midi);
            }
            float mix = 30.0f;
            for (const auto& [id, value] : preset.values)
                if (id == ParamIDs::kMix)
                    mix = value;
            const float before = level (dry), after = level (b), peak = b.getMagnitude (0, b.getNumSamples());
            for (int ch = 0; ch < 2; ++ch)
                b.addFrom (ch, 0, dry, ch, 0, b.getNumSamples(), -std::min (1.0f, 2.0f - 0.02f * mix));
            const float wet = level (b);
            logMessage (preset.name.paddedRight (' ', 24) + " wet " + juce::String (wet - before, 1) + " dB, level " + juce::String (after - before, 1)
                        + " dB, peak " + juce::String (juce::Decibels::gainToDecibels (peak), 1));
            expect (wet - before > -30.0f && wet - before < 6.0f, preset.name + ": reverb at " + juce::String (wet - before, 1) + " dB against the track");
            expect (after - before > (mix > 99.0f ? -12.0f : -6.0f) && after - before < 6.0f, preset.name + " changes the level by " + juce::String (after - before, 1) + " dB");
            expect (peak < 2.0f, preset.name + " peaks at " + juce::String (peak));
        }
    }
};

static PresetSoundTests presetSoundTests;
