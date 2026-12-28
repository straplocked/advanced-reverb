/*
 * Advanced Reverb - Open-source reverb plugin
 * Copyright (C) 2026 Advanced Reverb contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include "Basics.h"

namespace reverb
{

/** Plays what just happened backwards, one stretch after the other. */
class TailReverser
{
public:
    void prepare (double sampleRate, float maxSeconds)
    {
        rate = sampleRate;
        crossfade = std::max (1, (int) (0.03 * sampleRate));
        maxLength = (int) (maxSeconds * sampleRate);
        left.prepare (2 * (maxLength + crossfade) + 8);
        right.prepare (2 * (maxLength + crossfade) + 8);
        clear();
    }
    void clear()
    {
        left.clear();
        right.clear();
        position = 0;
        old = -1;
        amount = 0.0f;
    }

    void process (float& l, float& r, bool on, float seconds) noexcept
    {
        left.write (l);
        right.write (r);
        if (! on && amount <= 0.0f)
        {
            position = 0;
            old = -1;
            return;
        }
        if (position == 0)
            length = std::clamp ((int) (seconds * (float) rate), 4 * crossfade, maxLength);

        const int delay = 1 + 2 * position;
        float a = left.read (delay), b = right.read (delay);
        if (position < crossfade)
        {
            const float in = (float) position / (float) crossfade;
            a *= in;
            b *= in;
            if (old >= 0)       // the end of the stretch before
            {
                const int before = 1 + 2 * (old + position);
                a += (1.0f - in) * left.read (before);
                b += (1.0f - in) * right.read (before);
            }
        }
        if (++position >= length)
        {
            old = length;
            position = 0;
        }

        amount = std::clamp (amount + (on ? 1.0f : -1.0f) / (float) crossfade, 0.0f, 1.0f);
        l += amount * (a - l);
        r += amount * (b - r);
    }

private:
    double rate = 48000.0;
    DelayLine left, right;
    int crossfade = 1, length = 1, maxLength = 1, position = 0, old = -1;
    float amount = 0.0f;
};

/** A volume pedal that starts over with every note. */
class SwellPedal
{
public:
    void prepare (double sampleRate)
    {
        rate = sampleRate;
        fastUp = step (1.0f);
        fastDown = step (60.0f);
        slowUp = step (45.0f);
        slowDown = step (250.0f);
        smooth = step (4.0f);
        clear();
    }
    void clear()
    {
        fast = slow = position = gain = 0.0f;
        wait = 0;
    }

    float process (float level, float riseMs) noexcept
    {
        fast += (level > fast ? fastUp : fastDown) * (level - fast);
        const bool onset = wait <= 0 && fast > kFloor && fast > 2.2f * slow;
        slow += (level > slow ? slowUp : slowDown) * (level - slow);
        if (onset)
            wait = (int) (0.09 * rate);
        --wait;
        if (onset || fast < 0.5f * kFloor)
            position = 0.0f;
        else
            position = std::min (1.0f, position + 1000.0f / (riseMs * (float) rate));
        gain += smooth * (position * position * (3.0f - 2.0f * position) - gain);
        return gain;
    }

private:
    static constexpr float kFloor = 0.002f;
    float step (float ms) const noexcept { return 1.0f - std::exp (-1000.0f / (ms * (float) rate)); }

    double rate = 48000.0;
    float fastUp = 0, fastDown = 0, slowUp = 0, slowDown = 0, smooth = 0;
    float fast = 0, slow = 0, position = 0, gain = 0;
    int wait = 0;
};

} // namespace reverb
