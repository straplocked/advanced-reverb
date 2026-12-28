/*
 * Advanced Reverb - Open-source reverb plugin
 * Copyright (C) 2026 Advanced Reverb contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "NonlinearReverb.h"

namespace reverb
{

float nonlinearEnvelope (int shape, float t) noexcept
{
    auto fadeOut = [t] (float part) { return std::clamp ((1.0f - t) / part, 0.0f, 1.0f); };
    switch (shape)
    {
        case 0:  return std::exp (-0.8f * t) * fadeOut (0.04f);                                 // gate
        case 1:  return std::pow (10.0f, -1.9f * (1.0f - t)) * fadeOut (0.02f);                 // reverse
        case 2:  { const float s = std::sin (kPi * std::pow (t, 1.6f)); return s * s; }         // swoosh
        case 3:  return t * fadeOut (0.12f);                                                    // ramp
        default: { const float s = std::sin (4.0f * kPi * t); return s * s * (1.0f - 0.45f * t); }  // pulse
    }
}

void NonlinearReverb::prepare (double sampleRate)
{
    rate = sampleRate;
    diffuser.prepare (sampleRate, 0.07f, 3, 29);
    left.prepare ((int) (3.1 * sampleRate));
    right.prepare ((int) (3.1 * sampleRate));
    taps.prepare (sampleRate);
    Random random (31);
    for (size_t i = 0; i < kTaps; ++i)
    {
        place[i] = ((float) i + 0.2f + 0.6f * random.next()) / (float) kTaps;
        sign[i] = random.sign();
    }
    length = -1.0f;
    shape = -1;
}

void NonlinearReverb::clear()
{
    diffuser.clear();
    left.clear();
    right.clear();
    dampL.z = dampR.z = 0.0f;
}

void NonlinearReverb::update (const ReverbParameters& p, float, bool)
{
    const float seconds = std::min (p.decay, 3.0f);
    if (taps.isReady() && (shape != p.nonlinearShape || std::abs (seconds / length - 1.0f) > 0.002f))
    {
        shape = p.nonlinearShape;
        length = seconds;
        TapSet<kTaps>::Taps next;
        float energy = 0.0f;
        for (size_t i = 0; i < kTaps; ++i)
        {
            const float g = nonlinearEnvelope (shape, place[i]) * sign[i];
            const float pan = 0.5f + 0.42f * ((i & 1) != 0 ? 1.0f : -1.0f) * ((i & 2) != 0 ? 1.0f : -0.6f);
            next[i] = { std::clamp ((int) (place[i] * seconds * (float) rate), 1, left.getMaxDelay()),
                        g * std::sqrt (1.0f - pan), g * std::sqrt (pan) };
            energy += g * g;
        }
        const float norm = 1.35f / std::sqrt (energy);
        for (auto& t : next)
        {
            t.left *= norm;
            t.right *= norm;
        }
        taps.set (next);
        repeatDelay = std::clamp ((int) (seconds * (float) rate), 1, left.getMaxDelay());
    }
    // Long enough to be dense, short enough to keep the shape
    const float wantedLength = (0.012f + 0.03f * p.size) * (0.3f + p.diffusion);
    const float dense = 4.0f * seconds / (float) kTaps;         // no holes between the taps
    diffuser.setLength (std::min (0.25f * seconds, std::max (wantedLength, dense)));
    repeats.to (0.85f * p.nonlinearRepeats);
    dampL.set (2500.0f + 15000.0f * std::min (1.0f, p.highDecay), rate);
    dampR.coefficient = dampL.coefficient;
}

void NonlinearReverb::process (const float* inL, const float* inR, float* outL, float* outR, int numSamples)
{
    for (int n = 0; n < numSamples; ++n)
    {
        const float back = repeats.next();
        float x[Diffuser::kChannels];
        for (int ch = 0; ch < Diffuser::kChannels; ++ch)
            x[ch] = 0.5f * ((ch & 1) != 0 ? inR[n] : inL[n]);
        diffuser.process (x);
        left.write (dampL.lowpass (0.707f * (x[0] + x[2] - x[4] + x[6]) + back * right.read (repeatDelay)));
        right.write (dampR.lowpass (0.707f * (x[1] - x[3] + x[5] + x[7]) + back * left.read (repeatDelay)));
        taps.process (left, right, outL[n], outR[n]);
    }
}

} // namespace reverb
