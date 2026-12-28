/*
 * Advanced Reverb - Open-source reverb plugin
 * Copyright (C) 2026 Advanced Reverb contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "TankReverb.h"

namespace reverb
{

TankReverb::Recipe TankReverb::getRecipe (ReverbMode mode)
{
    //                      loops ms      allpass  mod ms seed   diffuser ms, max, steps, full  level   room
    switch (mode)
    {
        case ReverbMode::room:    return { { 9.1f, 47.0f,   9.0f, 0.7f, 11 },    9.0f,   20.0f, 3, false, 1.0f,  5.2f, 4.1f, 2.7f };
        case ReverbMode::chamber: return { { 13.0f, 63.0f, 12.0f, 0.8f, 23 },   16.0f,   34.0f, 3, false, 1.0f,  6.4f, 4.7f, 3.1f };
        case ReverbMode::shimmer: return { { 31.0f, 103.0f, 14.0f, 1.8f, 37 },  90.0f,  190.0f, 3, true,  1.0f,  0, 0, 0 };
        case ReverbMode::bloom:   return { { 37.0f, 127.0f, 14.0f, 2.2f, 41 }, 800.0f, 3200.0f, 4, true,  1.0f,  0, 0, 0 };
        case ReverbMode::cloud:   return { { 43.0f, 139.0f, 17.0f, 3.0f, 53 }, 300.0f, 1000.0f, 4, true,  1.0f,  0, 0, 0 };
        case ReverbMode::choir:   return { { 34.0f, 109.0f, 14.0f, 2.0f, 61 }, 110.0f,  230.0f, 3, true,  1.0f,  0, 0, 0 };
        case ReverbMode::swell:   return { { 29.0f, 97.0f,  12.0f, 1.6f, 71 },  60.0f,  130.0f, 3, true,  1.0f,  0, 0, 0 };
        case ReverbMode::hall:
        case ReverbMode::plate:
        case ReverbMode::spring:
        case ReverbMode::tape:
        case ReverbMode::nonlinear: break;
    }
    return { { 27.0f, 93.0f, 12.0f, 1.2f, 31 }, 58.0f, 130.0f, 3, false, 1.0f, 24.0f, 15.0f, 11.0f };
}

TankReverb::TankReverb (ReverbMode m) : mode (m), recipe (getRecipe (m)) {}

void TankReverb::prepare (double sampleRate)
{
    rate = sampleRate;
    diffuser.prepare (sampleRate, 0.001f * recipe.longestDiffuserMs, recipe.diffuserSteps, recipe.tank.seed + 1);
    tank.prepare (sampleRate, recipe.tank);

    if (recipe.roomX > 0.0f)
    {
        earlyL.prepare ((int) (0.7 * sampleRate));
        earlyR.prepare ((int) (0.7 * sampleRate));
        reflections.prepare (sampleRate);
        reflectionScale = -1.0f;
    }

    useVoices = mode == ReverbMode::shimmer || mode == ReverbMode::bloom || mode == ReverbMode::cloud || mode == ReverbMode::choir;
    if (useVoices)
        for (size_t i = 0; i < voices.size(); ++i)
            voices[i].prepare (sampleRate, 101 + (uint32_t) i);

    useLoopShifters = mode == ReverbMode::shimmer;
    if (useLoopShifters)
        for (size_t i = 0; i < loopShifters.size(); ++i)
            loopShifters[i].prepare (sampleRate, 211 + (uint32_t) i);

    if (mode == ReverbMode::choir)
    {
        formants = std::make_unique<FormantFilter>();
        formants->prepare (sampleRate);
    }
}

void TankReverb::clear()
{
    diffuser.clear();
    tank.clear();
    earlyL.clear();
    earlyR.clear();
    wallL.z = wallR.z = 0.0f;
    for (auto& v : voices) v.clear();
    for (auto& s : loopShifters) s.clear();
    if (formants != nullptr)
        formants->clear();
}

void TankReverb::updateReflections (const ReverbParameters& p, float scale)
{
    if (! reflections.isReady()
        || (reflectionWalls == p.walls && reflectionHall == p.hallType && std::abs (scale / reflectionScale - 1.0f) < 0.002f))
        return;
    reflectionScale = scale;
    reflectionWalls = p.walls;
    reflectionHall = p.hallType;

    // Mirror images of the source in the walls of a box, nearest first
    const bool arena = mode == ReverbMode::hall && p.hallType == 1;
    const float grow = scale * (arena ? 1.35f : 1.0f);
    const float size[3] { recipe.roomX * grow, recipe.roomY * grow, recipe.roomZ * grow };
    const float source[3] { 0.31f * size[0], 0.42f * size[1], 0.45f * size[2] };
    const float listener[3] { 0.68f * size[0], 0.53f * size[1], 0.4f * size[2] };
    constexpr float kReflect[] { 0.58f, 0.74f, 0.88f };
    const float reflect = kReflect[std::clamp (p.walls, 0, 2)];

    struct Image { float distance, gain, pan; };
    constexpr int kOrder = 2, kImages = (2 * kOrder + 1) * (2 * kOrder + 1) * (2 * kOrder + 1);
    std::array<Image, (size_t) kImages> images;
    size_t count = 0;
    float directDistance = 1.0f;
    for (int x = -kOrder; x <= kOrder; ++x)
        for (int y = -kOrder; y <= kOrder; ++y)
            for (int z = -kOrder; z <= kOrder; ++z)
            {
                const int n[3] { x, y, z };
                float d[3], squared = 0.0f;
                int bounces = 0;
                for (int axis = 0; axis < 3; ++axis)
                {
                    const int k = n[axis];
                    const float position = (float) k * size[axis] + ((k & 1) != 0 ? size[axis] - source[axis] : source[axis]);
                    d[axis] = position - listener[axis];
                    squared += d[axis] * d[axis];
                    bounces += std::abs (k);
                }
                const float distance = std::sqrt (squared);
                if (bounces == 0)
                    directDistance = distance;
                else
                    images[count++] = { distance, std::pow (reflect, (float) bounces), std::clamp (d[1] / distance, -1.0f, 1.0f) };
            }
    std::partial_sort (images.begin(), images.begin() + kReflections, images.begin() + (long) count,
                       [] (const Image& a, const Image& b) { return a.distance < b.distance; });

    TapSet<kReflections>::Taps taps;
    float energy = 0.0f;
    Random random (recipe.tank.seed + 7);
    for (size_t i = 0; i < kReflections; ++i)
    {
        const auto& image = images[i];
        const float gain = image.gain * directDistance / image.distance * (random.next() < 0.3f ? -1.0f : 1.0f);
        const float angle = 0.25f * kPi * (1.0f + 0.9f * image.pan);
        const int delay = (int) ((image.distance - directDistance) / 343.0f * (float) rate * (1.0f + 0.02f * random.bipolar()));
        taps[i] = { std::clamp (delay, 1, earlyL.getMaxDelay()), gain * std::cos (angle), gain * std::sin (angle) };
        energy += gain * gain;
    }
    const float norm = 1.4f / std::sqrt (energy);
    for (auto& t : taps)
    {
        t.left *= norm;
        t.right *= norm;
    }
    reflections.set (taps);
}

void TankReverb::updateVoices (const ReverbParameters& p, float hold)
{
    // Semitones and levels of the two input voices, detuned against each other
    float a = 12.0f, b = 12.0f, spread = 0.05f, levelA = 0.0f, levelB = 0.0f, dry = 1.0f;
    if (mode == ReverbMode::shimmer)
    {
        const float toA = std::min (1.0f, 2.0f * (1.0f - p.shimmerBalance)), toB = std::min (1.0f, 2.0f * p.shimmerBalance);
        a = p.shimmerPitch1;
        b = p.shimmerPitch2;
        spread = 0.04f;
        if (p.shimmerSource != 1)
        {
            levelA = p.shimmerAmount * toA;
            levelB = p.shimmerAmount * toB;
        }
        const float loops = p.shimmerSource != 0 ? p.shimmerAmount * (1.0f - hold) : 0.0f;
        // Different pitches do not add up in phase, so split the energy. The
        // same pitch would: then split the level.
        auto split = [] (float amount, float semitones, Ramp& keep, Ramp& shift)
        {
            const bool separate = std::abs (semitones) >= 0.5f;
            keep.to (separate ? std::sqrt (1.0f - amount) : 1.0f - amount);
            shift.to (separate ? 1.13f * std::sqrt (amount) : amount);     // the two read heads lose 1 dB
        };
        split (0.9f * loops * toA, a, keepA, shiftA);
        split (0.9f * loops * toB, b, keepB, shiftB);
        for (size_t i = 0; i < loopShifters.size(); ++i)
        {
            const float semitones = (i < 4 ? a : b) + ((i & 1) != 0 ? 0.03f : -0.03f);
            loopShifters[i].setSemitones (semitones);
            tank.setExtraDelay ((int) i, (i < 4 ? shiftA.end : shiftB.end) * loopShifters[i].getDelaySeconds());
        }
    }
    else if (mode == ReverbMode::bloom)
    {
        b = 19.0f;
        levelA = 0.9f * p.bloomHarmonics;
        levelB = 0.5f * p.bloomHarmonics;
        dry = 1.0f - 0.35f * p.bloomHarmonics;
    }
    else if (mode == ReverbMode::cloud)
    {
        a = 0.0f;
        spread = 0.09f;
        levelA = 0.8f * p.cloudEnsemble;
        levelB = 0.35f * p.cloudEnsemble;
        dry = 1.0f - 0.4f * p.cloudEnsemble;
    }
    else if (mode == ReverbMode::choir)
    {
        a = 0.0f;
        spread = 0.13f;
        levelA = 0.8f;
        levelB = 0.25f * p.choirIntensity;
        dry = 0.6f;
    }

    voices[0].setSemitones (a - spread);
    voices[1].setSemitones (a + spread);
    voices[2].setSemitones (b + spread);
    voices[3].setSemitones (b - spread);
    dryVoice.to (dry);
    voiceA.to (levelA);
    voiceB.to (levelB);
}

void TankReverb::update (const ReverbParameters& p, float hold, bool limit)
{
    const float scale = sizeToScale (p.size);
    const bool arena = mode == ReverbMode::hall && p.hallType == 1;

    TankSettings t;
    t.scale = std::min (kMaxSizeScale, arena ? scale * 1.35f : scale);
    t.decay = p.decay;
    t.lowDecay = arena ? p.lowDecay * 1.25f : p.lowDecay;
    t.highDecay = p.highDecay;
    t.diffusion = p.diffusion;
    t.modDepth = p.modDepth;
    t.modRate = p.modRate;
    t.hold = hold;
    t.limit = limit;

    float early = 0.0f, late = 1.0f;
    if (recipe.roomX > 0.0f)
    {
        updateReflections (p, scale);
        constexpr float kWallHz[] { 2600.0f, 5500.0f, 12000.0f }, kWallHighs[] { 0.65f, 1.0f, 1.5f };
        const auto wall = (size_t) std::clamp (p.walls, 0, 2);
        wallL.set (kWallHz[wall], rate);
        wallR.coefficient = wallL.coefficient;
        t.highDecay = std::min (2.0f, t.highDecay * kWallHighs[wall]);
        t.highCrossover = arena ? 2800.0f : 3500.0f;
        early = std::cos (0.5f * kPi * p.distance);
        late = std::sin (0.5f * kPi * (0.2f + 0.8f * p.distance));
    }
    earlyLevel.to (early * 0.8f);
    lateLevel.to (late * recipe.level);

    float seconds = 0.001f * recipe.diffuserMs * scale;
    if (mode == ReverbMode::bloom)
        seconds = p.bloomTime;
    else if (mode == ReverbMode::cloud)
        seconds = (0.04f + 0.45f * p.cloudHaze) * scale;
    diffuser.setLength (std::min (seconds, 0.001f * recipe.longestDiffuserMs));
    const float amount = recipe.fullDiffusion ? 1.0f : p.diffusion;
    direct.to (std::cos (0.5f * kPi * amount));
    diffused.to (std::sin (0.5f * kPi * amount));
    inputLevel.to (levelForDecay (p.decay));

    if (useVoices)
        updateVoices (p, hold);
    if (formants != nullptr)
    {
        constexpr float kRegister[] { 0.82f, 1.0f, 1.18f, 1.42f };
        formants->update (p.choirVowel, kRegister[std::clamp (p.choirRegister, 0, 3)], p.choirMotion, p.choirIntensity);
    }
    tank.update (t);
}

void TankReverb::process (const float* inL, const float* inR, float* outL, float* outR, int numSamples)
{
    constexpr int kChannels = Diffuser::kChannels;
    // Which way round each loop is fed and heard; keeps left and right unrelated
    static constexpr float kIn[Tank::kLines]  { 1, 1, -1, 1, 1, -1, 1, 1, -1, -1, 1, 1, 1, -1, -1, 1 };
    static constexpr float kOut[Tank::kLines] { 1, 1, 1, -1, -1, 1, 1, -1, 1, 1, -1, -1, 1, 1, -1, 1 };

    for (int n = 0; n < numSamples; ++n)
    {
        float l = inL[n], r = inR[n];
        const float inL0 = l, inR0 = r;

        if (useVoices)
        {
            const float a = voiceA.next(), b = voiceB.next(), d = dryVoice.next();
            const float al = voices[0].process (l), ar = voices[1].process (r);
            const float bl = voices[2].process (l), br = voices[3].process (r);
            l = d * l + a * al + b * bl;
            r = d * r + a * ar + b * br;
        }

        const float level = 0.5f * inputLevel.next();
        float x[kChannels], raw[kChannels];
        for (int ch = 0; ch < kChannels; ++ch)
            raw[ch] = x[ch] = level * ((ch & 1) != 0 ? r : l);
        diffuser.process (x);
        const float keep = direct.next(), diffuse = diffused.next();

        alignas (16) float input[Tank::kLines], loop[Tank::kLines];
        for (int i = 0; i < Tank::kLines; ++i)
            input[i] = kIn[i] * (keep * raw[i & 7] + diffuse * x[i & 7]);

        tank.read (loop);
        if (useLoopShifters)
        {
            const float ka = keepA.next(), sa = shiftA.next(), kb = keepB.next(), sb = shiftB.next();
            for (size_t i = 0; i < 4; ++i)
                loop[i] = ka * loop[i] + sa * loopShifters[i].process (loop[i]);
            for (size_t i = 4; i < 8; ++i)
                loop[i] = kb * loop[i] + sb * loopShifters[i].process (loop[i]);
        }

        float a = 0.0f, b = 0.0f;
        for (int i = 0; i < Tank::kLines; i += 2)
        {
            a += kOut[i] * loop[i];
            b += kOut[i + 1] * loop[i + 1];
        }
        tank.write (loop, input);

        const float late = 0.5f * lateLevel.next();
        a *= late;
        b *= late;

        if (recipe.roomX > 0.0f)
        {
            earlyL.write (inL0);
            earlyR.write (inR0);
            float el, er;
            reflections.process (earlyL, earlyR, el, er);
            const float early = earlyLevel.next();
            a += early * wallL.lowpass (el);
            b += early * wallR.lowpass (er);
        }
        if (formants != nullptr)
            formants->process (a, b);

        outL[n] = a;
        outR[n] = b;
    }
}

} // namespace reverb
