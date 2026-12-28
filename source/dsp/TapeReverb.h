/*
 * Advanced Reverb - Open-source reverb plugin
 * Copyright (C) 2026 Advanced Reverb contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include "Algorithm.h"
#include "Diffuser.h"
#include <array>

namespace reverb
{

/**
 * Tape: an echo machine with up to four playback heads. The last head feeds
 * the recording again, so the echoes fall by 60 dB in the decay time.
 * Diffusion blurs them into a reverb.
 */
class TapeReverb : public Algorithm
{
public:
    void prepare (double sampleRate) override;
    void clear() override;
    void restart() override { snap = true; diffuser.restart(); }
    void update (const ReverbParameters&, float hold, bool limit) override;
    void process (const float* inL, const float* inR, float* outL, float* outR, int numSamples) override;

private:
    static constexpr int kHeads = 4;

    double rate = 48000.0;
    std::array<DelayLine, 2> tape;
    std::array<Saturator, 2> saturator;
    std::array<OnePole, 2> low, high;
    std::array<Ramp, kHeads> head, headLevel;
    std::array<float, kHeads> position {};
    std::array<Smoother, kHeads> levels;
    Diffuser diffuser;
    Ramp feedback, direct, diffused, colour;
    float wow = 0.0f, flutter = 1.0f, drift = 0.0f, slew = 0.01f;
    Random random { 91 };
    bool snap = true;
};

} // namespace reverb
