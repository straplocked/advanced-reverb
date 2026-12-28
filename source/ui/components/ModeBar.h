/*
 * Advanced Reverb - Open-source reverb plugin
 * Copyright (C) 2026 Advanced Reverb contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <array>

class AdvancedReverbProcessor;

/** The twelve reverb types, always one click away. */
class ModeBar : public juce::Component
{
public:
    explicit ModeBar (AdvancedReverbProcessor&);

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    class Tile : public juce::Button
    {
    public:
        explicit Tile (int modeIndex);
        void paintButton (juce::Graphics&, bool over, bool down) override;
    private:
        const int mode;
    };

    std::vector<std::unique_ptr<Tile>> tiles;
    juce::ParameterAttachment attachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ModeBar)
};
