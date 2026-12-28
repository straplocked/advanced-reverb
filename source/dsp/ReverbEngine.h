/*
 * Advanced Reverb - Open-source reverb plugin
 * Copyright (C) 2026 Advanced Reverb contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include "Algorithm.h"
#include "TailTools.h"
#include "Tank.h"
#include <array>
#include <atomic>
#include <memory>

/**
 * The whole signal path:
 *
 *   in -> swell -> pre-delay -> drive -> reverb type -> hold -> reverse
 *      -> tone, cuts -> width -> ducking -> mix with the dry signal
 *
 * Every reverb type keeps running until its tail is gone, so switching the
 * type or loading a preset never cuts off what still rings.
 */
class ReverbEngine
{
public:
    ReverbEngine();

    void prepare (double sampleRate, int maxBlockSize);
    void reset();
    void setParameters (const ReverbParameters& p) noexcept { wanted = p; }

    /** In place. Works on any number of samples up to the block size given to prepare(). */
    void process (float* left, float* right, int numSamples) noexcept;

    /** The reverb alone, from the last process(). */
    const float* getWet (int channel) const noexcept { return wet[(size_t) channel].data(); }

    // For the display, from any thread
    float getDuckingGain() const noexcept   { return shownDucking.load (std::memory_order_relaxed); }
    float getWetPeak() noexcept             { return shownPeak.exchange (0.0f, std::memory_order_relaxed); }

private:
    struct Slot
    {
        std::unique_ptr<reverb::Algorithm> algorithm;
        reverb::Ramp input;
        float inputLevel = 0.0f;
        bool awake = false;
        int quietTicks = 0;
        ReverbParameters settings;          // as they were when this type was last in use
        float hold = 0.0f;
    };

    void tick() noexcept;
    void render (float* left, float* right, float* wetL, float* wetR, int numSamples) noexcept;
    void snapSettings() noexcept;

    double rate = 48000.0;
    ReverbParameters wanted, now;
    int tickPosition = 0;
    bool first = true;

    std::array<Slot, kNumModes> slots;
    int activeMode = -1;

    // Continuous settings, smoothed into `now`
    struct Smoothed { float ReverbParameters::* member; bool logarithmic; reverb::Smoother value; };
    std::vector<Smoothed> smoothed;

    // Before the reverb
    reverb::SwellPedal swell;
    reverb::Smoother swellAmount, swellDryAmount;
    reverb::Ramp swellWet, swellDry;
    reverb::DelayLine preDelayL, preDelayR;
    int preDelay = 1, oldPreDelay = 1;
    float preDelayFade = 1.0f, preDelayStep = 0.001f;
    std::array<reverb::Saturator, 2> driveBefore, driveAfter;
    reverb::Smoother driveBeforeAmount, driveAfterAmount;
    reverb::Ramp driveBeforeMix, driveAfterMix, driveGain;

    // Holding the tail
    reverb::Smoother hold, gate;
    reverb::Ramp gateRamp;
    reverb::Tank holder;                    // for the types that cannot hold their own
    float holderLevel = 0.0f;
    reverb::Ramp holderRamp;
    bool holderUsed = false;

    // After it
    reverb::TailReverser reverser;
    std::array<reverb::OnePole, 2> tilt;
    reverb::Ramp tiltLow, tiltHigh;
    std::array<std::array<reverb::Svf, 2>, 2> cuts;
    reverb::Ramp lowCutMix, highCutMix, width;
    float duckEnvelope = 0.0f;
    reverb::Ramp ducking;
    reverb::Ramp dryGain, wetGain;

    std::array<std::vector<float>, 2> wet;
    std::atomic<float> shownDucking { 1.0f }, shownPeak { 0.0f };
};
