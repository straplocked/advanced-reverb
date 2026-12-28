/*
 * Advanced Reverb - Open-source reverb plugin
 * Copyright (C) 2026 Advanced Reverb contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "TapeReverb.h"

namespace reverb
{

void TapeReverb::prepare (double sampleRate)
{
    rate = sampleRate;
    for (auto& t : tape)
        t.prepare ((int) (2.1 * sampleRate));
    diffuser.prepare (sampleRate, 0.12f, 3, 17);
    for (auto& l : levels)
        l.prepare (sampleRate, 30.0f);
    slew = 1.0f - std::exp (-(float) kTick / (float) (0.2 * sampleRate));
    clear();
}

void TapeReverb::clear()
{
    for (auto& t : tape) t.clear();
    for (auto& s : saturator) s.reset();
    for (auto& f : low) f.z = 0.0f;
    for (auto& f : high) f.z = 0.0f;
    diffuser.clear();
    snap = true;
}

void TapeReverb::update (const ReverbParameters& p, float hold, bool limit)
{
    const auto& spacing = kTapeHeadPositions[std::clamp (p.tapeSpacing, 0, 3)];
    const int heads = std::clamp (p.tapeHeads, 0, 3) + 1;

    const float seconds = (float) kTick / (float) rate;
    auto turn = [] (float& phase, float step)
    {
        phase += 2.0f * kPi * step;
        if (phase > kPi)
            phase -= 2.0f * kPi;
    };
    turn (wow, p.modRate * seconds);
    turn (flutter, 6.3f * seconds);
    drift += 0.002f * (random.bipolar() - 0.3f * drift);
    const float bend = p.modDepth * (1.0f - hold) * (0.0022f * fastSin (wow) + 0.00012f * fastSin (flutter) + 0.0012f * drift) * (float) rate;

    const float last = p.tapeMs * 0.001f * (float) rate;
    for (size_t i = 0; i < kHeads; ++i)
    {
        const float target = std::floor (last * spacing[i]);
        position[i] = snap || std::abs (target - position[i]) < 0.02f ? target : position[i] + (target - position[i]) * slew;
        const float d = std::clamp (position[i] + bend * spacing[i], 4.0f, (float) tape[0].getMaxDelay());
        if (snap) head[i].snap (d); else head[i].to (d);

        // The last head is always on, the others join from the late end
        const bool on = (int) i >= kHeads - heads;
        levels[i].setTarget (on ? 1.0f / std::sqrt ((float) heads) : 0.0f);
        if (snap)
            levels[i].snap (levels[i].getTarget());
        levels[i].tick();
        if (snap) headLevel[i].snap (levels[i].get()); else headLevel[i].to (levels[i].get());
    }

    // Saturation keeps an endless loop in check, so only take some off when limiting
    const float once = loopGain (p.tapeMs * 0.001f, p.decay);
    feedback.to (once + hold * ((limit ? 0.97f : 1.0f) - once));
    colour.to (1.0f - hold);
    direct.to (std::cos (0.5f * kPi * p.diffusion));
    diffused.to (std::sin (0.5f * kPi * p.diffusion));
    diffuser.setLength (0.12f * (0.3f + 0.7f * p.size));
    for (auto& f : low)  f.set (45.0f / std::max (0.3f, p.lowDecay), rate);
    for (auto& f : high) f.set (std::min (18000.0f, 1200.0f + 11000.0f * p.highDecay), rate);
    snap = false;
}

void TapeReverb::process (const float* inL, const float* inR, float* outL, float* outR, int numSamples)
{
    for (int n = 0; n < numSamples; ++n)
    {
        std::array<float, kHeads> delay, level;
        for (size_t i = 0; i < kHeads; ++i)
        {
            delay[i] = head[i].next();
            level[i] = headLevel[i].next();
        }
        const float back = feedback.next(), c = colour.next();
        const float in[2] { inL[n], inR[n] };
        float out[2];
        for (size_t side = 0; side < 2; ++side)
        {
            float heard = 0.0f;
            for (size_t i = 0; i < kHeads; ++i)
            {
                // Neighbouring heads lean to different sides
                const float pan = ((i ^ side) & 1) != 0 ? 0.65f : 1.0f;
                heard += pan * level[i] * tape[side].readCubic (delay[i]);
            }
            out[side] = heard;

            const float loop = tape[1 - side].readCubic (delay[kHeads - 1]);    // echoes change sides
            // Recording: loses the rumble and some highs and rounds off peaks; not while frozen
            const float x = in[side] + back * loop;
            const float filtered = high[side].lowpass (low[side].highpass (x));
            const float recorded = 1.25f * saturator[side].process (0.8f * filtered);
            tape[side].write (x + c * (recorded - x));
        }

        float x[Diffuser::kChannels];
        for (int ch = 0; ch < Diffuser::kChannels; ++ch)
            x[ch] = 0.5f * out[ch & 1];
        diffuser.process (x);
        const float keep = direct.next(), blur = diffused.next();
        outL[n] = keep * out[0] + blur * (x[0] + x[2] - x[4] + x[6]);
        outR[n] = keep * out[1] + blur * (x[1] - x[3] + x[5] + x[7]);
    }
}

} // namespace reverb
