/*
 * Advanced Reverb - Open-source reverb plugin
 * Copyright (C) 2026 Advanced Reverb contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include <array>
#include <cmath>

/** The reverb types, in the order of the `mode` parameter. New ones go to the end. */
enum class ReverbMode { room = 0, chamber, hall, plate, spring, shimmer, bloom, cloud, choir, tape, nonlinear, swell };
constexpr int kNumModes = 12;

/** Everything the engine needs to know, in plain units. */
struct ReverbParameters
{
    ReverbMode mode = ReverbMode::hall;

    // The space
    float decay      = 2.0f;        // seconds to -60 dB
    float preDelayMs = 0.0f;        // tempo already applied
    float size       = 0.5f;        // 0..1
    float diffusion  = 0.7f;        // 0..1
    float lowDecay   = 1.0f;        // decay of the lows, times `decay`
    float highDecay  = 0.5f;        // decay of the highs, times `decay`
    float modDepth   = 0.3f;        // 0..1
    float modRate    = 0.6f;        // Hz

    // The wet sound
    float tone    = 0.0f;           // -1 dark .. 1 bright
    float lowCut  = 20.0f;
    float highCut = 20000.0f;
    float width   = 1.0f;           // 0 mono .. 2
    float drive   = 0.0f;           // 0..1
    bool  driveAfter = false;       // saturate the tail instead of what goes in
    float duck        = 0.0f;       // 0..1
    float duckRelease = 250.0f;     // ms

    // Tail tricks
    bool  freeze   = false;         // hold the tail, let nothing new in
    bool  infinite = false;         // hold the tail and keep adding
    bool  reverse  = false;
    float reverseMs = 1000.0f;

    // Output
    float mix = 0.3f;               // 0..1
    float outputGainDb = 0.0f;

    // Room, chamber and hall
    float distance = 0.5f;          // 0 close (early reflections) .. 1 far (tail)
    int   walls    = 1;             // soft, wood, tile
    int   hallType = 0;             // concert, arena

    // Plate
    int   plateType  = 0;           // steel, gold, vintage
    float plateMetal = 0.3f;

    // Spring
    int   springCount   = 2;        // 0..2: one, two, three springs
    float springDwell   = 0.3f;
    float springTension = 0.5f;

    // Shimmer
    float shimmerAmount  = 0.5f;
    float shimmerPitch1  = 12.0f;   // semitones
    float shimmerPitch2  = 7.0f;
    float shimmerBalance = 0.25f;   // 0 only voice 1 .. 1 only voice 2
    int   shimmerSource  = 1;       // input, feedback, both

    // Bloom
    float bloomTime      = 0.8f;    // seconds
    float bloomHarmonics = 0.0f;

    // Cloud
    float cloudHaze     = 0.5f;
    float cloudEnsemble = 0.4f;

    // Choir
    float choirVowel     = 0.5f;    // ooh, oh, ah, eh, ee
    float choirIntensity = 0.6f;
    float choirMotion    = 0.3f;
    int   choirRegister  = 1;       // bass, tenor, alto, soprano

    // Tape
    float tapeMs      = 400.0f;     // tempo already applied
    int   tapeHeads   = 3;          // 0..3: one to four heads
    int   tapeSpacing = 0;          // even, swing, golden, cluster

    // Nonlinear
    int   nonlinearShape   = 0;     // gate, reverse, swoosh, ramp, pulse
    float nonlinearRepeats = 0.0f;

    // Swell
    float swellRiseMs = 600.0f;
    bool  swellDry    = false;      // fade in the dry signal too
};

/** The size control as a factor for all delay lengths. */
inline float sizeToScale (float size) { return 0.4f * std::pow (5.0f, size); }
constexpr float kMaxSizeScale = 2.0f;

/** Where the tape heads sit, as parts of the way to the last one: even, swing, golden, cluster. */
constexpr float kTapeHeadPositions[4][4] { { 0.25f, 0.5f, 0.75f, 1.0f },
                                     { 0.3333f, 0.5f, 0.8333f, 1.0f },
                                     { 0.2361f, 0.3820f, 0.6180f, 1.0f },
                                     { 0.76f, 0.85f, 0.93f, 1.0f } };
