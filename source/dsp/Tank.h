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

/** How a tank is built. Times are in ms at a size scale of 1. */
struct TankShape
{
    float shortestMs, longestMs;            // the sixteen loops
    float allpassMs;                        // the longest allpass inside a loop
    float modulationMs;                     // at full depth
    uint32_t seed;
};

/** What changes while it plays. */
struct TankSettings
{
    float scale     = 1.0f;
    float decay     = 2.0f;                 // seconds to -60 dB in the mids
    float lowDecay  = 1.0f;                 // factors for the lows and highs
    float highDecay = 0.5f;
    float lowCrossover  = 250.0f;
    float highCrossover = 3500.0f;
    float diffusion = 0.7f;
    float modDepth  = 0.3f;
    float modRate   = 0.6f;
    float hold      = 0.0f;                 // 1: nothing gets lost, the tail stays
    bool  limit     = false;                // with hold: makes room when sound keeps coming in
};

/**
 * The tail: sixteen delay loops of different length that all feed each other
 * (a feedback delay network). Because the mix between them keeps the energy
 * exactly, the decay time is what the settings say, at three frequencies.
 */
class Tank
{
public:
    static constexpr int kLines = 16;

    void prepare (double sampleRate, const TankShape& s)
    {
        rate = sampleRate;
        shape = s;
        Random random (s.seed);
        const float perMs = 0.001f * (float) sampleRate;
        for (int i = 0; i < kLines; ++i)
        {
            const auto n = (size_t) i;
            const float position = ((float) i + 0.7f * random.next()) / (float) kLines;
            lengthMs[n] = s.shortestMs * std::pow (s.longestMs / s.shortestMs, position);
            allpassLengthMs[n] = s.allpassMs * (0.35f + 0.65f * random.next());
            lines[n].prepare ((int) ((lengthMs[n] * kLargestScale + s.modulationMs) * perMs) + 8);
            allpasses[n].prepare ((int) (allpassLengthMs[n] * kLargestScale * perMs) + 4);
            phase[n] = kPi * random.bipolar();
            rateFactor[n] = 0.7f + 0.6f * random.next();
        }
        // The loops are fed from left and right in turn; mix the lengths up
        for (int i = kLines - 1; i > 0; --i)
        {
            const auto a = (size_t) i, b = (size_t) (random.next() * (float) (i + 1));
            std::swap (lengthMs[a], lengthMs[b]);
            std::swap (lines[a], lines[b]);
        }
        slew = 1.0f - std::exp (-(float) kTick / (float) (0.15 * sampleRate));
        snap = true;
        energy = 0.0f;
        limiter.clear();
        clearFilters();
    }

    void clear()
    {
        for (auto& l : lines) l.clear();
        for (auto& a : allpasses) a.clear();
        clearFilters();
        energy = 0.0f;
        limiter.clear();
        snap = true;
    }

    void restart() noexcept { snap = true; }

    /** Extra delay in a loop (from a pitch shifter), so that the decay stays right. */
    void setExtraDelay (int line, float seconds) noexcept { extraSeconds[(size_t) line] = seconds; dirty = true; }

    /** Once per tick. */
    void update (const TankSettings& t) noexcept
    {
        const float perMs = 0.001f * (float) rate;
        const float depth = t.modDepth * (1.0f - t.hold) * shape.modulationMs * perMs;
        const float phaseStep = 2.0f * kPi * t.modRate * (float) kTick / (float) rate;

        for (size_t i = 0; i < kLines; ++i)
        {
            const float target = std::floor (lengthMs[i] * t.scale * perMs);
            float& current = length[i];
            if (snap || std::abs (target - current) < 0.02f) current = target;
            else current += (target - current) * slew;

            phase[i] += phaseStep * rateFactor[i];
            if (phase[i] > kPi)
                phase[i] -= 2.0f * kPi;
            const float d = std::max (3.0f, current - depth * 0.5f * (1.0f + fastSin (phase[i])));
            if (snap) delay[i].snap (d); else delay[i].to (d);

            const float allpassTarget = std::max (1.0f, std::floor (allpassLengthMs[i] * t.scale * perMs));
            float& allpass = allpassLength[i];
            if (snap || std::abs (allpassTarget - allpass) < 0.02f) allpass = allpassTarget;
            else allpass += (allpassTarget - allpass) * slew;
            if (snap) allpassDelay[i].snap (allpass); else allpassDelay[i].to (allpass);
        }
        allpassGain = 0.65f * t.diffusion;

        if (snap || dirty || ! same (t, last))
        {
            for (size_t i = 0; i < kLines; ++i)
            {
                const float seconds = (lengthMs[i] * t.scale + allpassLengthMs[i] * t.scale) * 0.001f + extraSeconds[i];
                const float mid = loopGain (seconds, t.decay);
                const float low = loopGain (seconds, t.decay * t.lowDecay) / mid;
                const float high = loopGain (seconds, t.decay * t.highDecay) / mid;
                gain[i] = mid + t.hold * (1.0f - mid);
                lowGain[i] = (low - 1.0f) * (1.0f - t.hold);
                highLoss[i] = (1.0f - high) * (1.0f - t.hold);
            }
            lowCoefficient = OnePole::coefficientFor (t.lowCrossover, rate);
            highCoefficient = OnePole::coefficientFor (t.highCrossover, rate);
            last = t;
            dirty = false;
        }

        limiter.update (energy / (float) (kTick * kLines), kInfiniteLevel, t.limit ? t.hold : 0.0f);
        energy = 0.0f;
        snap = false;
    }

    /** First half of a sample: what comes out of the loops. Change it in place to put an effect into a loop. */
    void read (float* x) noexcept
    {
        for (size_t i = 0; i < kLines; ++i)
            x[i] = lines[i].readCubic (delay[i].next());
        for (size_t i = 0; i < kLines; ++i)
        {
            const float z = allpasses[i].readLinear (allpassDelay[i].next());
            const float w = x[i] + allpassGain * z;
            allpasses[i].write (w);
            x[i] = z - allpassGain * w;
        }
        const float room = limiter.next();
        for (size_t i = 0; i < kLines; ++i)
        {
            const float in = x[i];
            lowState[i] += lowCoefficient * (in - lowState[i]);
            const float shelved = in + lowGain[i] * lowState[i];
            highState[i] += highCoefficient * (shelved - highState[i]);
            x[i] = gain[i] * room * (shelved - highLoss[i] * (shelved - highState[i]));
        }
        float sum = 0.0f;
        for (size_t i = 0; i < kLines; ++i)
            sum += x[i] * x[i];
        energy += sum;
    }

    /** Second half: mixes the loops and adds the input. Changes `x`. */
    void write (float* x, const float* input) noexcept
    {
        hadamard<kLines> (x);
        for (size_t i = 0; i < kLines; ++i)
            lines[i].write (x[i] + input[i]);
    }

private:
    static constexpr float kLargestScale = 2.0f;
    static constexpr float kInfiniteLevel = 0.02f;      // mean square per loop

    void clearFilters()
    {
        lowState.fill (0.0f);
        highState.fill (0.0f);
    }
    static bool same (const TankSettings& a, const TankSettings& b) noexcept
    {
        return a.scale == b.scale && a.decay == b.decay && a.lowDecay == b.lowDecay && a.highDecay == b.highDecay
            && a.lowCrossover == b.lowCrossover && a.highCrossover == b.highCrossover && a.hold == b.hold;
    }

    double rate = 48000.0;
    TankShape shape {};
    TankSettings last;
    std::array<DelayLine, kLines> lines, allpasses;
    std::array<Ramp, kLines> delay, allpassDelay;
    std::array<float, kLines> lengthMs {}, allpassLengthMs {}, extraSeconds {}, length {}, allpassLength {}, phase {}, rateFactor {};
    alignas (16) std::array<float, kLines> gain {}, lowGain {}, highLoss {}, lowState {}, highState {};
    float lowCoefficient = 0.0f, highCoefficient = 1.0f, allpassGain = 0.0f, slew = 0.01f;
    float energy = 0.0f;
    LoopLimiter limiter;
    bool snap = true, dirty = true;
};

} // namespace reverb
