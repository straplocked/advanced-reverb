/*
 * Advanced Reverb - Open-source reverb plugin
 * Copyright (C) 2026 Advanced Reverb contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include "Algorithm.h"
#include "Diffuser.h"
#include "TapSet.h"

namespace reverb
{

/** Loudness of the nonlinear shapes over their length, 0..1. Also used by the display. */
float nonlinearEnvelope (int shape, float position) noexcept;

/** Nonlinear: a dense burst of echoes whose loudness follows a drawn shape
    instead of dying away: gated, reversed, swelling or pulsing. */
class NonlinearReverb : public Algorithm
{
public:
    void prepare (double sampleRate) override;
    void clear() override;
    void restart() override { diffuser.restart(); }
    bool canHold() const override { return false; }
    void update (const ReverbParameters&, float hold, bool limit) override;
    void process (const float* inL, const float* inR, float* outL, float* outR, int numSamples) override;

private:
    static constexpr int kTaps = 192;

    double rate = 48000.0;
    Diffuser diffuser;
    DelayLine left, right;
    TapSet<kTaps> taps;
    std::array<float, kTaps> place {}, sign {};
    OnePole dampL, dampR;
    Ramp repeats;
    int repeatDelay = 1000, shape = -1;
    float length = -1.0f;
};

} // namespace reverb
