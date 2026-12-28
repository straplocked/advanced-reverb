/*
 * Advanced Reverb - Open-source reverb plugin
 * Copyright (C) 2026 Advanced Reverb contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include "Basics.h"

namespace reverb
{

/**
 * Changes the pitch with two read heads that move through a delay line and
 * fade into each other. Never louder than its input, so it is safe in a loop.
 */
class PitchShifter
{
public:
    void prepare (double sampleRate, uint32_t seed)
    {
        rate = sampleRate;
        random = Random (seed);
        // Lows longer than the grain would not shift but add up in a loop
        bass.set (110.0f, 0.7071f, sampleRate);
        line.prepare ((int) (0.001 * (kGrainMs * 3.0f + kJitterMs) * sampleRate) + 8);
        phase = random.next();
        setSemitones (0.0f);
        clear();
    }
    void clear()
    {
        line.clear();
        filter.reset();
        bass.reset();
    }

    /** Call when it changes, not for every sample. */
    void setSemitones (float semitones) noexcept
    {
        if (semitones == current)
            return;
        current = semitones;
        ratio = std::pow (2.0f, semitones / 12.0f);
        const float speed = std::abs (ratio - 1.0f);
        window = 0.001f * kGrainMs * std::clamp (speed, 0.5f, 3.0f) * (float) rate;
        step = speed / window;
        filter.set (std::min (12000.0f, 0.42f * (float) rate / std::max (1.0f, ratio)), 0.6f, rate);
    }
    float getDelaySeconds() const noexcept { return 0.5f * window / (float) rate; }

    float process (float x) noexcept
    {
        line.write (filter.lowpass (bass.highpass (x)));
        phase += step;
        if (phase >= 1.0f)
        {
            phase -= 1.0f;
            jitter[0] = random.next() * 0.001f * kJitterMs * (float) rate;
        }
        float other = phase + 0.5f;
        if (other >= 1.0f)
            other -= 1.0f;
        if (other < step)
            jitter[1] = random.next() * 0.001f * kJitterMs * (float) rate;
        return head (phase, jitter[0]) + head (other, jitter[1]);
    }

private:
    static constexpr float kGrainMs = 75.0f, kJitterMs = 8.0f;

    float head (float p, float offset) const noexcept
    {
        const float s = fastSin (kPi * p);
        const float position = ratio > 1.0f ? 1.0f - p : p;
        return s * s * line.readCubic (2.0f + position * window + offset);
    }

    double rate = 48000.0;
    Random random { 1 };
    DelayLine line;
    Svf filter, bass;
    float current = 1.0e9f, ratio = 1.0f, window = 100.0f, step = 0.0f, phase = 0.0f;
    float jitter[2] {};
};

} // namespace reverb
