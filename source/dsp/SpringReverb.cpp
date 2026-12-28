/*
 * Advanced Reverb - Open-source reverb plugin
 * Copyright (C) 2026 Advanced Reverb contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "SpringReverb.h"

namespace reverb
{

namespace
{
    // Three springs per side, all a little different
    constexpr float kTripMs[6]  { 36.0f, 43.5f, 52.0f, 38.2f, 41.1f, 55.3f };
    constexpr float kCurve[6]   { 0.0f, 0.02f, -0.03f, 0.012f, -0.015f, -0.022f };
}

void SpringReverb::prepare (double sampleRate)
{
    rate = sampleRate;
    stretch = std::max (1, (int) std::lround (sampleRate / (2.0 * kTransitionHz)));
    splashStretch = std::max (1, (int) std::lround (sampleRate / 48000.0));
    chirp.assign ((size_t) (kStages * stretch), {});
    splash.assign ((size_t) (kSplashStages * splashStretch), {});
    for (size_t s = 0; s < kSprings; ++s)
    {
        lines[s].prepare ((int) (0.001 * kTripMs[s] * 2.2 * sampleRate) + 16);
        splashLines[s].prepare ((int) (0.001 * kTripMs[s] * 2.2 * sampleRate) + 16);
        levels[s].prepare (sampleRate, 30.0f);
    }
    for (auto& side : bandLimit)
    {
        // Sixth-order Butterworth: above the transition the chirp would come back mirrored
        side[0].set (0.92f * kTransitionHz, 0.5176f, rate);
        side[1].set (0.92f * kTransitionHz, 0.7071f, rate);
        side[2].set (0.92f * kTransitionHz, 1.9319f, rate);
    }
    // Keeps the end of the chirp from ringing on
    for (auto& f : loopLimit) f.set (3500.0f, 0.7071f, rate);
    for (auto& f : splashInput) f.set (3800.0f, rate);
    for (auto& f : rumble) f.set (90.0f, rate);
    slew = 1.0f - std::exp (-(float) kTick / (float) (0.12 * sampleRate));
    clear();
}

void SpringReverb::clear()
{
    std::fill (chirp.begin(), chirp.end(), Lanes {});
    std::fill (splash.begin(), splash.end(), Lanes {});
    for (auto& l : lines) l.clear();
    for (auto& l : splashLines) l.clear();
    for (auto& side : bandLimit)
        for (auto& f : side)
            f.reset();
    for (auto& f : loopLimit) f.reset();
    for (auto& f : splashInput) f.z = 0.0f;
    for (auto& f : rumble) f.z = 0.0f;
    for (auto& d : dwell) d.reset();
    lowState = highState = splashLow = {};
    snap = true;
}

void SpringReverb::update (const ReverbParameters& p, float, bool)
{
    const float scale = 0.65f + 0.7f * p.size;
    const int springs = std::clamp (p.springCount, 0, 2) + 1;
    const float bend = 0.52f + 0.2f * p.springTension;
    const float rad = 2.0f * kPi / (float) rate;

    for (size_t s = 0; s < kSprings; ++s)
    {
        const float a = std::clamp (bend + kCurve[s], 0.3f, 0.8f);
        coefficient.v[s] = a;
        splashCoefficient.v[s] = -0.55f - kCurve[s];

        const float target = std::floor (kTripMs[s] * scale * 0.001f * (float) rate);
        current[s] = snap || std::abs (target - current[s]) < 0.02f ? target : current[s] + (target - current[s]) * slew;
        // Springs are never still: a slow random wobble
        wobble[s] += 0.004f * (random.bipolar() - 0.5f * wobble[s]);
        const float d = std::max (4.0f, current[s] + wobble[s] * p.modDepth * 0.0025f * (float) rate);
        if (snap) delay[s].snap (d); else delay[s].to (d);

        // The chain delays the lows by this much too
        const float chain = (float) (kStages * stretch) * (1.0f - a) / (1.0f + a) / (float) rate;
        const float seconds = target / (float) rate + chain;
        // Alternating signs, as in a real spring that is fixed at both ends
        feedback.v[s] = -loopGain (seconds, p.decay);
        damp.v[s] = 1.0f - loopGain (seconds, p.decay * p.highDecay) / -feedback.v[s];
        lowCoefficient = rad * 80.0f;
        splashFeedback.v[s] = -loopGain (seconds * 0.5f, p.decay * std::min (1.0f, 0.4f + 0.6f * p.highDecay));

        levels[s].setTarget ((int) (s % 3) < springs ? 1.0f / std::sqrt ((float) springs) : 0.0f);
        if (snap)
            levels[s].snap (levels[s].getTarget());
        levels[s].tick();
        level[s] = levels[s].get();
    }
    highCoefficient = OnePole::coefficientFor (2000.0f, rate);

    const float amount = 0.6f + 9.0f * p.springDwell * p.springDwell;
    drive.to (amount);
    makeup.to (2.6f * levelForDecay (p.decay) / std::pow (amount, 0.75f));
    snap = false;
}

template <int Stages>
void SpringReverb::disperse (std::vector<Lanes>& state, int stretchBy, int at, const Lanes& a, Lanes& x) noexcept
{
    Lanes* s = state.data() + at;
    for (int i = 0; i < Stages; ++i, s += stretchBy)
        for (int k = 0; k < kLanes; ++k)
        {
            const float y = a.v[k] * x.v[k] + s->v[k];
            s->v[k] = x.v[k] - a.v[k] * y;
            x.v[k] = y;
        }
}

void SpringReverb::process (const float* inL, const float* inR, float* outL, float* outR, int numSamples)
{
    for (int n = 0; n < numSamples; ++n)
    {
        const float d = drive.next(), gain = makeup.next();
        float low[2] { inL[n], inR[n] }, high[2];
        for (size_t side = 0; side < 2; ++side)
        {
            const float driven = dwell[side].process (d * rumble[side].highpass (low[side]));
            high[side] = splashInput[side].highpass (driven);
            low[side] = bandLimit[side][2].lowpass (bandLimit[side][1].lowpass (bandLimit[side][0].lowpass (driven)));
        }

        Lanes x, h;
        for (size_t s = 0; s < kSprings; ++s)
        {
            const size_t side = s / 3;
            const float back = lines[s].readCubic (delay[s].next());
            // Around the loop: lose highs, and the rumble
            highState.v[s] += highCoefficient * (back - highState.v[s]);
            const float damped = loopLimit[s].lowpass (back - damp.v[s] * (back - highState.v[s]));
            lowState.v[s] += lowCoefficient * (damped - lowState.v[s]);
            x.v[s] = low[side] + feedback.v[s] * (damped - 0.4f * lowState.v[s]);
            h.v[s] = high[side] + splashFeedback.v[s] * splashLines[s].readLinear (delay[s].value * 0.47f + 1.0f);
        }
        disperse<kStages> (chirp, stretch, position, coefficient, x);
        disperse<kSplashStages> (splash, splashStretch, splashPosition, splashCoefficient, h);

        float out[2] {};
        for (size_t s = 0; s < kSprings; ++s)
        {
            lines[s].write (x.v[s]);
            splashLines[s].write (h.v[s]);
            // A little of each side reaches the other
            const float y = level[s] * (x.v[s] + 0.3f * h.v[s]);
            out[s / 3] += y;
            out[1 - s / 3] += 0.18f * y;
        }
        outL[n] = gain * out[0];
        outR[n] = gain * out[1];

        position = position + 1 >= stretch ? 0 : position + 1;
        splashPosition = splashPosition + 1 >= splashStretch ? 0 : splashPosition + 1;
    }
}

} // namespace reverb
