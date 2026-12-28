/*
 * Advanced Reverb - Open-source reverb plugin
 * Copyright (C) 2026 Advanced Reverb contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "PlateReverb.h"

namespace reverb
{

namespace
{
    constexpr float kExcursion = 12.0f;     // samples at the original rate
    constexpr float kLargest = kMaxSizeScale;

    float approach (float current, float target, float slew, bool snap) noexcept
    {
        return snap || std::abs (target - current) < 0.02f ? target : current + (target - current) * slew;
    }
}

void PlateReverb::Allpass::prepare (float length, double sampleRate)
{
    samples = length * (float) sampleRate / kOriginalRate;
    line.prepare ((int) (samples * kLargest + 2.0f * kExcursion * (float) sampleRate / kOriginalRate) + 8);
}

void PlateReverb::Allpass::update (float scale, float modulation, bool snap) noexcept
{
    current = approach (current, std::floor (samples * scale), 0.003f, snap);
    const float d = std::max (3.0f, current + modulation);
    if (snap) delay.snap (d); else delay.to (d);
}

float PlateReverb::Allpass::process (float x, float g) noexcept
{
    const float z = line.readCubic (delay.next());
    const float w = x - g * z;
    line.write (w);
    return z + g * w;
}

void PlateReverb::prepare (double sampleRate)
{
    rate = sampleRate;
    const float ratio = (float) sampleRate / kOriginalRate;
    static constexpr float kInput[2][4] { { 142, 107, 379, 277 }, { 151, 113, 367, 293 } };
    static constexpr float kLoop[2][4] { { 672, 4453, 1800, 3720 }, { 908, 4217, 2656, 3163 } };
    for (size_t h = 0; h < 2; ++h)
    {
        auto& half = halves[h];
        for (size_t i = 0; i < 4; ++i)
            half.input[i].prepare (kInput[h][i], sampleRate);
        half.modulated.prepare (kLoop[h][0], sampleRate);
        half.second.prepare (kLoop[h][2], sampleRate);
        half.firstSamples = kLoop[h][1] * ratio;
        half.lastSamples = kLoop[h][3] * ratio;
        half.first.prepare ((int) (half.firstSamples * kLargest) + 8);
        half.last.prepare ((int) (half.lastSamples * kLargest) + 8);
    }
    sheetStretch = std::clamp ((int) std::lround (sampleRate / 48000.0), 1, 4);
    slew = 1.0f - std::exp (-(float) kTick / (float) (0.15 * sampleRate));
    clear();
}

void PlateReverb::clear()
{
    for (auto& half : halves)
    {
        for (auto& a : half.input) a.line.clear();
        half.modulated.line.clear();
        half.second.line.clear();
        half.first.clear();
        half.last.clear();
        half.damping.low = half.damping.high = 0.0f;
        half.bandwidth.z = 0.0f;
        half.sheet.fill (0.0f);
    }
    feedback[0] = feedback[1] = 0.0f;
    energy = 0.0f;
    limiter.clear();
    snap = true;
}

void PlateReverb::update (const ReverbParameters& p, float hold, bool limit)
{
    // A plate is smaller than its tank: at the middle of the size range the original lengths
    const float scale = sizeToScale (p.size) * 1.1f;
    tapScale = approach (tapScale, std::min (scale, kLargest), slew, snap);
    const float ratio = (float) rate / kOriginalRate;
    const float depth = kExcursion * ratio * p.modDepth * (1.0f - hold);
    const float step = 2.0f * kPi * p.modRate * (float) kTick / (float) rate;

    // steel, gold, vintage
    constexpr float kBandwidth[] { 11000.0f, 16000.0f, 5200.0f }, kHighs[] { 1.0f, 1.45f, 0.7f }, kLows[] { 1.0f, 0.85f, 1.2f };
    const auto type = (size_t) std::clamp (p.plateType, 0, 2);

    const float shared = std::min (scale, kLargest);
    // One trip through a half, allpasses included; the gain is applied twice in it
    const float seconds = 0.5f * (672.0f + 4453.0f + 1800.0f + 3720.0f + 908.0f + 4217.0f + 2656.0f + 3163.0f) / kOriginalRate * shared;
    const float mid = loopGain (0.5f * seconds, p.decay);
    const float low = loopGain (seconds, p.decay * p.lowDecay * kLows[type]) / (mid * mid);
    const float high = loopGain (seconds, p.decay * std::min (2.0f, p.highDecay * kHighs[type])) / (mid * mid);

    for (size_t h = 0; h < 2; ++h)
    {
        auto& half = halves[h];
        phase[h] += step * (h == 0 ? 1.0f : 1.13f);
        if (phase[h] > kPi)
            phase[h] -= 2.0f * kPi;
        const float wave = depth * fastSin (phase[h]);
        for (auto& a : half.input)
            a.update (std::min (1.0f, shared), 0.0f, snap);
        half.modulated.update (tapScale, wave, snap);
        half.second.update (tapScale, 0.0f, snap);
        half.firstCurrent = approach (half.firstCurrent, std::floor (half.firstSamples * shared), slew, snap);
        half.lastCurrent = approach (half.lastCurrent, std::floor (half.lastSamples * shared), slew, snap);
        if (snap)
        {
            half.firstDelay.snap (half.firstCurrent);
            half.lastDelay.snap (half.lastCurrent);
        }
        else
        {
            half.firstDelay.to (half.firstCurrent);
            half.lastDelay.to (half.lastCurrent);
        }
        auto& d = half.damping;
        d.lowCoefficient = OnePole::coefficientFor (250.0f, rate);
        d.highCoefficient = OnePole::coefficientFor (4000.0f, rate);
        d.lowGain = (low - 1.0f) * (1.0f - hold);
        d.highLoss = (1.0f - high) * (1.0f - hold);
        half.bandwidth.set (kBandwidth[type], rate);
    }

    limiter.update (energy / (float) (2 * kTick), 0.05f, limit ? hold : 0.0f);
    energy = 0.0f;

    gain.to (mid + hold * (1.0f - mid));
    level.to (levelForDecay (p.decay));
    sheetGain.to (-0.78f * std::sqrt (p.plateMetal));
    diffusion = p.diffusion;
    snap = false;
}

float PlateReverb::runSheet (Half& half, float x) noexcept
{
    const float a = sheetGain.end;
    for (int i = 0; i < kSheetStages; ++i)
    {
        float& state = half.sheet[(size_t) (i * 4 + sheetPosition)];
        const float y = a * x + state;
        state = x - a * y;
        x = y;
    }
    return x;
}

float PlateReverb::tap (const DelayLine& line, float originalSamples) const noexcept
{
    return line.readLinear (std::max (1.0f, originalSamples * (float) rate / kOriginalRate * tapScale));
}

void PlateReverb::process (const float* inL, const float* inR, float* outL, float* outR, int numSamples)
{
    // Full diffusion is the original
    const float input1 = 0.75f * diffusion, input2 = 0.68f * diffusion;
    const float decay1 = 0.7f * std::min (1.0f, 0.3f + 0.8f * diffusion), decay2 = 0.55f * diffusion;

    for (int n = 0; n < numSamples; ++n)
    {
        const float g = gain.next() * limiter.next(), lv = level.next();
        sheetGain.next();
        float x[2] { inL[n] * lv, inR[n] * lv };
        for (size_t h = 0; h < 2; ++h)
        {
            auto& half = halves[h];
            float v = half.bandwidth.lowpass (x[h]);
            v = runSheet (half, v);
            v = half.input[0].process (v, input1);
            v = half.input[1].process (v, input1);
            v = half.input[2].process (v, input2);
            x[h] = half.input[3].process (v, input2);
        }
        sheetPosition = sheetPosition + 1 >= sheetStretch ? 0 : sheetPosition + 1;

        float next[2];
        for (size_t h = 0; h < 2; ++h)
        {
            auto& half = halves[h];
            float v = x[h] + feedback[1 - h];
            v = half.modulated.process (v, -decay1);
            half.first.write (v);
            v = half.damping.process (half.first.readCubic (half.firstDelay.next() + 1.0f)) * g;
            v = half.second.process (v, decay2);
            half.last.write (v);
            next[h] = half.last.readCubic (half.lastDelay.next() + 1.0f) * g;
        }
        feedback[0] = next[0];
        feedback[1] = next[1];
        energy += next[0] * next[0] + next[1] * next[1];

        const auto &a = halves[0], &b = halves[1];
        outL[n] = 0.6f * (tap (b.first, 266) + tap (b.first, 2974) - tap (b.second.line, 1913) + tap (b.last, 1996)
                          - tap (a.first, 1990) - tap (a.second.line, 187) - tap (a.last, 1066));
        outR[n] = 0.6f * (tap (a.first, 353) + tap (a.first, 3627) - tap (a.second.line, 1228) + tap (a.last, 2673)
                          - tap (b.first, 2111) - tap (b.second.line, 335) - tap (b.last, 121));
    }
}

} // namespace reverb
