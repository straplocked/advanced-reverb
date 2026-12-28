/*
 * Advanced Reverb - Open-source reverb plugin
 * Copyright (C) 2026 Advanced Reverb contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "../dsp/ReverbTypes.h"

/**
 * Every parameter in one place: its range, its text, and the engine setting it
 * controls. The layout, the audio thread and the controls all read these lists.
 *
 * New parameters go to the end of a list, new choices to the end of theirs.
 */
namespace ParameterTable
{
    enum class Unit { percent, seconds, milliseconds, hertz, frequency, decibels, semitones, factor, tone };

    struct Float
    {
        const char* id;
        const char* name;
        float minimum, maximum;
        float centre;                       // value at the middle of the knob, 0 = straight
        float defaultValue;
        Unit unit;
        float ReverbParameters::* target;
        float scale;                        // from the parameter to the engine
    };
    struct Choice
    {
        const char* id;
        const char* name;
        juce::StringArray items;
        int defaultValue;
        int ReverbParameters::* target;     // null for those handled in read()
    };
    struct Switch
    {
        const char* id;
        const char* name;
        bool ReverbParameters::* target;    // null for those the engine does not need
    };

    const std::vector<Float>& floats();
    const std::vector<Choice>& choices();
    const std::vector<Switch>& switches();

    juce::StringArray getModeNames();
    juce::String toText (Unit, float value);

    /** Note lengths for the tempo switches; the first entry is "Free". */
    juce::StringArray getSyncNames();
    /** Quarter notes for an entry of that list. */
    float getSyncBeats (int index);
}

/** Reads all parameters without locks, on any thread. */
class ParameterReader
{
public:
    void init (juce::AudioProcessorValueTreeState&);
    ReverbParameters read (double bpm) const;

private:
    using Raw = std::atomic<float>*;
    std::vector<Raw> floats, choices, switches;
    Raw preDelaySync {}, tapeSync {}, reverseSync {}, mode {}, drivePlace {};
};
