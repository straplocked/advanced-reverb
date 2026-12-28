/*
 * Advanced Reverb - Open-source reverb plugin
 * Copyright (C) 2026 Advanced Reverb contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include "Algorithm.h"
#include <array>

namespace reverb
{

/**
 * Spring: a tank with one to three springs per side. A spring carries low
 * notes faster than high ones, which turns every click into the well known
 * chirp. A long chain of allpass filters does the same (after Valimaki, Parker
 * and Abel, "Parametric Spring Reverberation Effect", 2010), and the chirp
 * smears further with every trip along the spring.
 */
class SpringReverb : public Algorithm
{
public:
    void prepare (double sampleRate) override;
    void clear() override;
    void restart() override { snap = true; }
    bool canHold() const override { return false; }
    void update (const ReverbParameters&, float hold, bool limit) override;
    void process (const float* inL, const float* inR, float* outL, float* outR, int numSamples) override;

private:
    static constexpr int kLanes = 8;            // three springs per side, two lanes idle
    static constexpr int kSprings = 6;
    static constexpr int kStages = 84, kSplashStages = 36;
    static constexpr float kTransitionHz = 4300.0f;     // where the chirp ends

    struct alignas (16) Lanes { float v[kLanes] {}; };

    template <int Stages>
    static void disperse (std::vector<Lanes>& state, int stretch, int position, const Lanes& a, Lanes& x) noexcept;

    double rate = 48000.0;
    int stretch = 6, position = 0, splashStretch = 1, splashPosition = 0;
    std::vector<Lanes> chirp, splash;
    std::array<DelayLine, kSprings> lines, splashLines;
    std::array<Ramp, kSprings> delay;
    std::array<float, kSprings> current {}, level {};
    std::array<Smoother, kSprings> levels;
    Lanes coefficient, splashCoefficient, feedback, splashFeedback, damp, lowState, highState, splashLow;
    float highCoefficient = 1.0f, lowCoefficient = 0.01f;
    std::array<std::array<Svf, 3>, 2> bandLimit;
    std::array<Svf, kSprings> loopLimit;
    std::array<OnePole, 2> splashInput, rumble;
    std::array<Saturator, 2> dwell;
    std::array<float, kSprings> wobble {};
    Ramp drive, makeup;
    float slew = 0.01f;
    Random random { 77 };
    bool snap = true;
};

} // namespace reverb
