/*
 * Advanced Reverb - Open-source reverb plugin
 * Copyright (C) 2026 Advanced Reverb contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * Small building blocks shared by all reverb types.
 */
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace reverb
{

/** Settings are read and smoothed once per this many samples, on a grid that
    does not depend on the host's buffer size. Never process more at once. */
constexpr int kTick = 16;
constexpr float kPi = 3.14159265358979f;

/** Sine for -pi..pi, good to 0.001. */
inline float fastSin (float x) noexcept
{
    const float y = 1.27323954f * x - 0.405284735f * x * std::abs (x);
    return 0.225f * (y * std::abs (y) - y) + y;
}

inline float dbToGain (float db) noexcept { return std::pow (10.0f, db * 0.05f); }

/** Gain per pass of a loop of `seconds`, for a decay of 60 dB in `decay` seconds. */
inline float loopGain (float seconds, float decay) noexcept { return std::pow (10.0f, -3.0f * seconds / decay); }

/** The same sequence on every run and every platform. */
class Random
{
public:
    explicit Random (uint32_t seed) : state (seed * 2654435761u + 12345u) {}
    float next() noexcept               // 0..1
    {
        state ^= state << 13;
        state ^= state >> 17;
        state ^= state << 5;
        return (float) (state >> 8) * (1.0f / 16777216.0f);
    }
    float bipolar() noexcept            { return 2.0f * next() - 1.0f; }
    float sign() noexcept               { return next() < 0.5f ? -1.0f : 1.0f; }

private:
    uint32_t state;
};

/** Moves towards a target, one step per tick, and arrives. */
class Smoother
{
public:
    void prepare (double sampleRate, float timeMs)
    {
        coefficient = 1.0f - std::exp (-(float) kTick / (float) (sampleRate * timeMs * 0.001));
    }
    void snap (float v) noexcept        { value = target = v; }
    void setTarget (float v) noexcept   { target = v; }
    /** True while it moves. */
    bool tick() noexcept
    {
        if (value == target)
            return false;
        const float step = (target - value) * coefficient;
        value += step;
        if (std::abs (target - value) <= 1.0e-4f * std::max (1.0f, std::abs (target)))
            value = target;
        return true;
    }
    float get() const noexcept          { return value; }
    float getTarget() const noexcept    { return target; }

private:
    float value = 0.0f, target = 0.0f, coefficient = 1.0f;
};

/** A value that changes in a straight line between two ticks. */
struct Ramp
{
    void snap (float v) noexcept        { value = v; step = 0.0f; end = v; }
    void to (float v) noexcept          { value = end; step = (v - end) / (float) kTick; end = v; }
    float next() noexcept               { return value += step; }

    float value = 0.0f, step = 0.0f, end = 0.0f;
};

/** Sound on sound without end: what is in a loop gives way to what comes in. */
class LoopLimiter
{
public:
    void clear() noexcept { level = 0.0f; gain.snap (1.0f); }

    /** Once per tick. `meanSquare` is what went round since the last one, `ceiling` where it starts to turn down. */
    void update (float meanSquare, float ceiling, float amount) noexcept
    {
        level += 0.1f * (meanSquare - level);
        float target = 1.0f;
        if (level > ceiling)
            target = 1.0f - 0.25f * std::min (1.0f, level / ceiling - 1.0f) * amount;
        // Never needed so far, but a loop must not be able to run away
        if (level > 16.0f)
            target = 0.7f;
        gain.to (gain.end + 0.05f * (target - gain.end));       // slowly, or it would be heard as distortion
    }
    float next() noexcept { return gain.next(); }

private:
    float level = 0.0f;
    Ramp gain { 1.0f, 0.0f, 1.0f };
};

class DelayLine
{
public:
    void prepare (int maxDelay)
    {
        int size = 16;
        while (size < maxDelay + 8)
            size *= 2;
        data.assign ((size_t) size, 0.0f);
        mask = size - 1;
        writePos = 0;
        longest = maxDelay;
    }
    void clear()                        { std::fill (data.begin(), data.end(), 0.0f); }
    int getMaxDelay() const noexcept    { return longest; }

    void write (float x) noexcept       { data[(size_t) writePos] = x; writePos = (writePos + 1) & mask; }

    /** The sample written `delay` writes ago, at least 1. */
    float read (int delay) const noexcept { return data[(size_t) ((writePos - delay) & mask)]; }

    float readLinear (float delay) const noexcept
    {
        const int whole = (int) delay;
        const float part = delay - (float) whole;
        const float a = read (whole);
        return a + part * (read (whole + 1) - a);
    }

    /** For loops, where linear interpolation would eat the highs. At least 2. */
    float readCubic (float delay) const noexcept
    {
        const int whole = (int) delay;
        const float t = delay - (float) whole;
        const float a = read (whole - 1), b = read (whole), c = read (whole + 1), d = read (whole + 2);
        const float c1 = 0.5f * (c - a), c2 = a - 2.5f * b + 2.0f * c - 0.5f * d, c3 = 0.5f * (d - a) + 1.5f * (b - c);
        return ((c3 * t + c2) * t + c1) * t + b;
    }

private:
    std::vector<float> data { std::vector<float> (16, 0.0f) };
    int mask = 15, writePos = 0, longest = 8;
};

/** Second-order filter (Zavalishin's state variable form). */
class Svf
{
public:
    void set (float frequency, float q, double sampleRate) noexcept
    {
        const float g = std::tan (kPi * std::min (frequency, 0.47f * (float) sampleRate) / (float) sampleRate);
        k = 1.0f / q;
        a1 = 1.0f / (1.0f + g * (g + k));
        a2 = g * a1;
        a3 = g * a2;
    }
    void reset() noexcept               { ic1 = ic2 = 0.0f; }

    float lowpass (float x) noexcept    { run (x); return v2; }
    float highpass (float x) noexcept   { run (x); return x - k * v1 - v2; }
    /** 0 dB at the centre. */
    float bandpass (float x) noexcept   { run (x); return k * v1; }

private:
    void run (float x) noexcept
    {
        const float v3 = x - ic2;
        v1 = a1 * ic1 + a2 * v3;
        v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.0f * v1 - ic1;
        ic2 = 2.0f * v2 - ic2;
    }
    float k = 1.0f, a1 = 1.0f, a2 = 0.0f, a3 = 0.0f, ic1 = 0.0f, ic2 = 0.0f, v1 = 0.0f, v2 = 0.0f;
};

struct OnePole
{
    static float coefficientFor (float frequency, double sampleRate) noexcept
    {
        return 1.0f - std::exp (-2.0f * kPi * std::min (frequency, 0.49f * (float) sampleRate) / (float) sampleRate);
    }
    void set (float frequency, double sampleRate) noexcept { coefficient = coefficientFor (frequency, sampleRate); }
    float lowpass (float x) noexcept    { return z += coefficient * (x - z); }
    float highpass (float x) noexcept   { return x - lowpass (x); }

    float coefficient = 1.0f, z = 0.0f;
};

/** tanh with first-order antiderivative antialiasing, so that loud highs do not fold back. */
class Saturator
{
public:
    void reset() noexcept               { last = 0.0; lastIntegral = 0.0; }
    float process (float x) noexcept
    {
        const double in = x;
        const double integral = logCosh (in);
        const double difference = in - last;
        const double y = std::abs (difference) > 1.0e-3 ? (integral - lastIntegral) / difference
                                                        : std::tanh (0.5 * (in + last));
        last = in;
        lastIntegral = integral;
        return (float) y;
    }

private:
    static double logCosh (double x) noexcept
    {
        const double a = std::abs (x);
        return a + std::log1p (std::exp (-2.0 * a)) - 0.6931471805599453;
    }
    double last = 0.0, lastIntegral = 0.0;
};

/** Mixes N signals (a power of two) so that every one ends up in all of them, at the same total energy. */
template <int N>
inline void hadamard (float* x) noexcept
{
    for (int half = 1; half < N; half *= 2)
        for (int i = 0; i < N; i += 2 * half)
            for (int j = i; j < i + half; ++j)
            {
                const float a = x[j], b = x[j + half];
                x[j] = a + b;
                x[j + half] = a - b;
            }
    const float norm = 1.0f / std::sqrt ((float) N);
    for (int i = 0; i < N; ++i)
        x[i] *= norm;
}

} // namespace reverb
