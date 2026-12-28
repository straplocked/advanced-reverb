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

/** Many echoes from a stereo delay line. A new pattern fades in over the old one. */
template <int N>
class TapSet
{
public:
    struct Tap { int delay = 1; float left = 0.0f, right = 0.0f; };      // each tap hears one side
    using Taps = std::array<Tap, (size_t) N>;

    void prepare (double sampleRate)
    {
        fadeStep = 1.0f / (float) (0.05 * sampleRate);
        fade = 1.0f;
        filled = false;
    }
    /** Free for the next pattern? Ask before working one out. */
    bool isReady() const noexcept { return fade >= 1.0f; }
    void set (const Taps& taps) noexcept
    {
        if (! filled)
        {
            sets[0] = sets[1] = taps;
            filled = true;
            return;
        }
        active = 1 - active;
        sets[(size_t) active] = taps;
        fade = 0.0f;
    }

    /** Even taps read the left line, odd ones the right. */
    void process (const DelayLine& l, const DelayLine& r, float& outL, float& outR) noexcept
    {
        sum (sets[(size_t) active], l, r, outL, outR);
        if (fade < 1.0f)
        {
            float oldL, oldR;
            sum (sets[(size_t) (1 - active)], l, r, oldL, oldR);
            outL = oldL + fade * (outL - oldL);
            outR = oldR + fade * (outR - oldR);
            fade = std::min (1.0f, fade + fadeStep);
        }
    }

private:
    static void sum (const Taps& taps, const DelayLine& l, const DelayLine& r, float& outL, float& outR) noexcept
    {
        float a = 0.0f, b = 0.0f;
        for (size_t i = 0; i < N; i += 2)
        {
            const float x = l.read (taps[i].delay), y = r.read (taps[i + 1].delay);
            a += taps[i].left * x + taps[i + 1].left * y;
            b += taps[i].right * x + taps[i + 1].right * y;
        }
        outL = a;
        outR = b;
    }

    std::array<Taps, 2> sets;
    int active = 0;
    float fade = 1.0f, fadeStep = 0.001f;
    bool filled = false;
};

} // namespace reverb
