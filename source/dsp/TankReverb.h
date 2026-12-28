/*
 * Advanced Reverb - Open-source reverb plugin
 * Copyright (C) 2026 Advanced Reverb contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include "Algorithm.h"
#include "Diffuser.h"
#include "Formants.h"
#include "PitchShifter.h"
#include "Tank.h"
#include "TapSet.h"
#include <memory>

namespace reverb
{

/**
 * Room, Chamber, Hall, Shimmer, Bloom, Cloud, Choir and Swell: a diffuser that
 * decides how the reverb starts, and a tank for the tail. The types differ in
 * their sizes and in what is added: early reflections, pitch shifters on the
 * input or inside the loops, or a singing filter.
 */
class TankReverb : public Algorithm
{
public:
    explicit TankReverb (ReverbMode);

    void prepare (double sampleRate) override;
    void clear() override;
    void restart() override { diffuser.restart(); tank.restart(); }
    void update (const ReverbParameters&, float hold, bool limit) override;
    void process (const float* inL, const float* inR, float* outL, float* outR, int numSamples) override;

private:
    static constexpr int kReflections = 24;

    /** What a type is made of. */
    struct Recipe
    {
        TankShape tank;
        float diffuserMs;           // at a size scale of 1
        float longestDiffuserMs;
        int diffuserSteps;
        bool fullDiffusion;         // the diffusion control only works on the tail
        float level;                // makes the types about equally loud
        float roomX, roomY, roomZ;  // metres, 0 = no early reflections
    };
    static Recipe getRecipe (ReverbMode);

    void updateReflections (const ReverbParameters&, float scale);
    void updateVoices (const ReverbParameters&, float hold);

    const ReverbMode mode;
    const Recipe recipe;
    double rate = 48000.0;

    Diffuser diffuser;
    Tank tank;
    Ramp direct, diffused, inputLevel, lateLevel;

    // Early reflections
    DelayLine earlyL, earlyR;
    TapSet<kReflections> reflections;
    OnePole wallL, wallR;
    Ramp earlyLevel;
    float reflectionScale = -1.0f;
    int reflectionWalls = -1, reflectionHall = -1;

    // Pitch shifters on the input: two voices, left and right
    std::array<PitchShifter, 4> voices;
    bool useVoices = false;
    Ramp dryVoice, voiceA, voiceB;

    // and inside eight of the loops
    std::array<PitchShifter, 8> loopShifters;
    bool useLoopShifters = false;
    Ramp keepA, shiftA, keepB, shiftB;

    std::unique_ptr<FormantFilter> formants;
};

} // namespace reverb
