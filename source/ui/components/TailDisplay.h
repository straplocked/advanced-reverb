/*
 * Advanced Reverb - Open-source reverb plugin
 * Copyright (C) 2026 Advanced Reverb contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <array>

class AdvancedReverbProcessor;

/** The tail as a landscape: every ridge is the spectrum of the reverb at one
    moment, and they drift away as it dies. */
class TailDisplay : public juce::Component,
                    private juce::Timer
{
public:
    explicit TailDisplay (AdvancedReverbProcessor&);

    void paint (juce::Graphics&) override;

private:
    static constexpr int kRidges = 34, kPoints = 88;
    static constexpr float kFramesPerRidge = 3.0f;

    void timerCallback() override;
    void readSpectrum();

    AdvancedReverbProcessor& processor;
    using Ridge = std::array<float, kPoints>;       // 0..1
    std::array<Ridge, kRidges> ridges {};
    Ridge current {};
    int newest = 0, frame = 0, quietFrames = 0;
    bool frozen = false, infinite = false;
    int mode = -1;
    float glow = 0.0f, level = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TailDisplay)
};
