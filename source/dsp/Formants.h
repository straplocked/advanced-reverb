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

/** Five resonances that make a reverb sing: ooh, oh, ah, eh, ee and anything in between. */
class FormantFilter
{
public:
    void prepare (double sampleRate)
    {
        rate = sampleRate;
        clear();
    }
    void clear()
    {
        for (auto& side : filters)
            for (auto& f : side)
                f.reset();
        for (auto& l : low)
            l.z = 0.0f;
    }

    /** Once per tick. vowel 0..1, scale moves all resonances. */
    void update (float vowel, float scale, float motion, float intensity) noexcept
    {
        // Two slow, unrelated waves per side
        const float seconds = (float) kTick / (float) rate;
        for (size_t i = 0; i < drift.size(); ++i)
        {
            drift[i] += 2.0f * kPi * kDriftHz[i] * seconds;
            if (drift[i] > kPi)
                drift[i] -= 2.0f * kPi;
        }
        for (size_t side = 0; side < 2; ++side)
        {
            const float moved = vowel + motion * 0.3f * (fastSin (drift[side]) + 0.5f * fastSin (drift[side + 2]));
            const float position = std::clamp (moved, 0.0f, 1.0f) * (float) (kVowels - 1);
            const int index = std::min (kVowels - 2, (int) position);
            const float part = position - (float) index;
            const auto &a = table()[(size_t) index], &b = table()[(size_t) index + 1];
            for (size_t i = 0; i < kFormants; ++i)
            {
                const float frequency = scale * (a.frequency[i] + part * (b.frequency[i] - a.frequency[i]));
                const float db = a.db[i] + part * (b.db[i] - a.db[i]);
                filters[side][i].set (frequency, frequency / (kWidth * scale * (70.0f + 15.0f * (float) i)), rate);
                gains[side][i].to (3.2f * dbToGain (0.75f * db));
            }
            low[side].set (220.0f * scale, rate);
        }
        keep.to (std::sqrt (1.0f - intensity));
        sing.to (std::sqrt (intensity));
    }

    void process (float& l, float& r) noexcept
    {
        const float k = keep.next(), s = sing.next();
        l = k * l + s * voice (0, l);
        r = k * r + s * voice (1, r);
    }

private:
    static constexpr int kVowels = 5;
    static constexpr size_t kFormants = 5;
    static constexpr float kWidth = 1.7f;               // wider than a real throat: it is a crowd
    static constexpr std::array<float, 4> kDriftHz { 0.11f, 0.13f, 0.29f, 0.23f };

    struct Vowel { std::array<float, kFormants> frequency, db; };
    static const std::array<Vowel, kVowels>& table()
    {
        static const std::array<Vowel, kVowels> vowels { {
            { { 350, 600, 2700, 2900, 3300 },  { 0, -14, -17, -14, -26 } },     // ooh
            { { 400, 800, 2600, 2800, 3000 },  { 0, -10, -12, -12, -26 } },     // oh
            { { 650, 1080, 2650, 2900, 3250 }, { 0, -6, -7, -8, -22 } },        // ah
            { { 400, 1700, 2600, 3200, 3580 }, { 0, -11, -12, -14, -20 } },     // eh
            { { 290, 1870, 2800, 3250, 3540 }, { 0, -13, -16, -18, -26 } },     // ee
        } };
        return vowels;
    }

    float voice (size_t side, float x) noexcept
    {
        float y = 0.25f * low[side].lowpass (x);        // some chest
        for (size_t i = 0; i < kFormants; ++i)
            y += gains[side][i].next() * filters[side][i].bandpass (x);
        return y;
    }

    double rate = 48000.0;
    std::array<std::array<Svf, kFormants>, 2> filters;
    std::array<std::array<Ramp, kFormants>, 2> gains;
    std::array<OnePole, 2> low;
    std::array<float, 4> drift { 0.0f, 2.0f, -1.0f, 1.0f };
    Ramp keep, sing;
};

} // namespace reverb
