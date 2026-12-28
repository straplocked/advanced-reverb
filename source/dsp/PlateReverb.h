/*
 * Advanced Reverb - Open-source reverb plugin
 * Copyright (C) 2026 Advanced Reverb contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include "Algorithm.h"
#include <array>

namespace reverb
{

/**
 * Plate: the figure-of-eight tank from Jon Dattorro's "Effect Design, Part 1"
 * (1997), fed in stereo, with the decay in seconds. In front of it, a chain
 * of filters lets the highs arrive first, as they do in a steel sheet.
 */
class PlateReverb : public Algorithm
{
public:
    void prepare (double sampleRate) override;
    void clear() override;
    void restart() override { snap = true; }
    void update (const ReverbParameters&, float hold, bool limit) override;
    void process (const float* inL, const float* inR, float* outL, float* outR, int numSamples) override;

private:
    static constexpr float kOriginalRate = 29761.0f;
    static constexpr int kSheetStages = 40;

    struct Allpass
    {
        void prepare (float length, double sampleRate);
        /** Once per tick. */
        void update (float scale, float modulation, bool snap) noexcept;
        float process (float x, float gain) noexcept;

        DelayLine line;
        Ramp delay;
        float samples = 1.0f, current = 1.0f;
    };
    struct Damping
    {
        float process (float x) noexcept
        {
            low += lowCoefficient * (x - low);
            const float shelved = x + lowGain * low;
            high += highCoefficient * (shelved - high);
            return shelved - highLoss * (shelved - high);
        }
        float low = 0.0f, high = 0.0f;
        float lowCoefficient = 0.0f, highCoefficient = 1.0f, lowGain = 0.0f, highLoss = 0.0f;
    };
    struct Half
    {
        std::array<Allpass, 4> input;
        Allpass modulated, second;
        DelayLine first, last;
        float firstSamples = 1.0f, lastSamples = 1.0f, firstCurrent = 1.0f, lastCurrent = 1.0f;
        Ramp firstDelay, lastDelay;
        Damping damping;
        OnePole bandwidth;
        std::array<float, kSheetStages * 4> sheet {};
    };

    float tap (const DelayLine&, float originalSamples) const noexcept;
    float runSheet (Half&, float x) noexcept;

    double rate = 48000.0;
    std::array<Half, 2> halves;
    std::array<float, 2> phase { 0.0f, 1.9f };
    float feedback[2] {};
    Ramp gain, level, sheetGain;
    float tapScale = 1.0f, diffusion = 1.0f, energy = 0.0f, slew = 0.01f;
    LoopLimiter limiter;
    int sheetStretch = 1, sheetPosition = 0;
    bool snap = true;
};

} // namespace reverb
