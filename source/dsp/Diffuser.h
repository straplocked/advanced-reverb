/*
 * Advanced Reverb - Open-source reverb plugin
 * Copyright (C) 2026 Advanced Reverb contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include "Basics.h"
#include <array>

namespace reverb
{

/**
 * Turns every click into a dense, bell-shaped cloud of echoes that lasts about
 * as long as set, without colouring the sound: a few steps of eight different
 * delays, each followed by a mix of all channels.
 *
 * Short, it smooths the start of a room. Long, it makes the reverb rise slowly.
 */
class Diffuser
{
public:
    static constexpr int kChannels = 8;

    void prepare (double sampleRate, float maxSeconds, int numSteps, uint32_t seed)
    {
        rate = sampleRate;
        steps.resize ((size_t) numSteps);
        Random random (seed);
        const int maxSamples = (int) (maxSeconds / (float) numSteps * (float) sampleRate) + 4;
        for (auto& step : steps)
            for (int ch = 0; ch < kChannels; ++ch)
            {
                auto& c = step[(size_t) ch];
                c.line.prepare (maxSamples);
                // One delay in each eighth of the range, in a random order below
                c.fraction = ((float) ch + 0.1f + 0.8f * random.next()) / (float) kChannels;
                c.sign = random.sign();
            }
        for (auto& step : steps)
            for (int ch = kChannels - 1; ch > 0; --ch)
                std::swap (step[(size_t) ch].fraction, step[(size_t) (random.next() * (float) (ch + 1))].fraction);
        slew = 1.0f - std::exp (-(float) kTick / (float) (0.12 * sampleRate));
        snap = true;
    }

    void clear()
    {
        for (auto& step : steps)
            for (auto& c : step)
                c.line.clear();
        snap = true;
    }

    void restart() noexcept { snap = true; }

    /** Once per tick. */
    void setLength (float seconds) noexcept
    {
        const float perStep = seconds / (float) steps.size() * (float) rate;
        for (auto& step : steps)
            for (auto& c : step)
            {
                const float target = std::floor (std::clamp (perStep * c.fraction, 1.0f, (float) c.line.getMaxDelay()));
                if (snap)
                    c.delay.snap (target);
                else if (std::abs (target - c.delay.end) < 0.01f)
                    c.delay.to (target);
                else
                    c.delay.to (c.delay.end + (target - c.delay.end) * slew);
            }
        snap = false;
    }

    void process (float* x) noexcept
    {
        for (auto& step : steps)
        {
            for (int ch = 0; ch < kChannels; ++ch)
            {
                auto& c = step[(size_t) ch];
                c.line.write (x[ch]);
                x[ch] = c.sign * c.line.readLinear (c.delay.next());
            }
            hadamard<kChannels> (x);
        }
    }

private:
    struct Channel
    {
        DelayLine line;
        Ramp delay;
        float fraction = 0.5f, sign = 1.0f;
    };
    std::vector<std::array<Channel, kChannels>> steps;
    double rate = 48000.0;
    float slew = 0.01f;
    bool snap = true;
};

} // namespace reverb
