/*
 * Advanced Reverb - Open-source reverb plugin
 * Copyright (C) 2026 Advanced Reverb contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include <juce_core/juce_core.h>

namespace ParamIDs
{
    constexpr const char* kMode = "mode";

    // The space
    constexpr const char* kDecay        = "decay";
    constexpr const char* kPreDelay     = "pre_delay";
    constexpr const char* kPreDelaySync = "pre_delay_sync";
    constexpr const char* kSize         = "size";
    constexpr const char* kDiffusion    = "diffusion";
    constexpr const char* kLowDecay     = "low_decay";
    constexpr const char* kHighDecay    = "high_decay";
    constexpr const char* kModDepth     = "mod_depth";
    constexpr const char* kModRate      = "mod_rate";

    // The wet sound
    constexpr const char* kTone        = "tone";
    constexpr const char* kLowCut      = "low_cut";
    constexpr const char* kHighCut     = "high_cut";
    constexpr const char* kWidth       = "width";
    constexpr const char* kDrive       = "drive";
    constexpr const char* kDrivePlace  = "drive_place";
    constexpr const char* kDuck        = "duck";
    constexpr const char* kDuckRelease = "duck_release";

    // Tail tricks
    constexpr const char* kFreeze      = "freeze";
    constexpr const char* kInfinite    = "infinite";
    constexpr const char* kReverse     = "reverse";
    constexpr const char* kReverseTime = "reverse_time";
    constexpr const char* kReverseSync = "reverse_sync";

    // Output
    constexpr const char* kMix        = "mix";
    constexpr const char* kOutputGain = "output_gain";
    constexpr const char* kBypass     = "bypass";
    constexpr const char* kCompact    = "compact_mode";

    // Room, chamber, hall
    constexpr const char* kDistance = "distance";
    constexpr const char* kWalls    = "walls";
    constexpr const char* kHallType = "hall_type";

    constexpr const char* kPlateType  = "plate_type";
    constexpr const char* kPlateMetal = "plate_metal";

    constexpr const char* kSpringCount   = "spring_count";
    constexpr const char* kSpringDwell   = "spring_dwell";
    constexpr const char* kSpringTension = "spring_tension";

    constexpr const char* kShimmerAmount  = "shimmer_amount";
    constexpr const char* kShimmerPitch1  = "shimmer_pitch_1";
    constexpr const char* kShimmerPitch2  = "shimmer_pitch_2";
    constexpr const char* kShimmerBalance = "shimmer_balance";
    constexpr const char* kShimmerSource  = "shimmer_source";

    constexpr const char* kBloomTime      = "bloom_time";
    constexpr const char* kBloomHarmonics = "bloom_harmonics";

    constexpr const char* kCloudHaze     = "cloud_haze";
    constexpr const char* kCloudEnsemble = "cloud_ensemble";

    constexpr const char* kChoirVowel     = "choir_vowel";
    constexpr const char* kChoirIntensity = "choir_intensity";
    constexpr const char* kChoirMotion    = "choir_motion";
    constexpr const char* kChoirRegister  = "choir_register";

    constexpr const char* kTapeTime    = "tape_time";
    constexpr const char* kTapeSync    = "tape_sync";
    constexpr const char* kTapeHeads   = "tape_heads";
    constexpr const char* kTapeSpacing = "tape_spacing";

    constexpr const char* kNonlinearShape   = "nonlinear_shape";
    constexpr const char* kNonlinearRepeats = "nonlinear_repeats";

    constexpr const char* kSwellRise = "swell_rise";
    constexpr const char* kSwellDry  = "swell_dry";
}
