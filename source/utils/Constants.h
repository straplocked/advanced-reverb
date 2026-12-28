/*
 * Advanced Reverb - Open-source reverb plugin
 * Copyright (C) 2026 Advanced Reverb contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

namespace Constants
{
    // Editor
    constexpr int kDefaultEditorWidth = 1000;
    constexpr int kDefaultEditorHeight = 660;
    constexpr int kUITimerHz = 30;

    // Analyzer / FFT
    constexpr int kFFTOrder = 11;
    constexpr int kFFTSize = 1 << kFFTOrder;
    constexpr float kAnalyzerMinDB = -110.0f;
    constexpr float kMinFrequency = 20.0f;
    constexpr float kMaxFrequency = 20000.0f;

    // Reverb ranges
    constexpr float kMinDecay = 0.1f;               // seconds to fall by 60 dB
    constexpr float kMaxDecay = 60.0f;
    constexpr float kMaxPreDelayMs = 2000.0f;
    constexpr float kMinLowCut = 20.0f;
    constexpr float kMaxLowCut = 2000.0f;
    constexpr float kMinHighCut = 500.0f;
    constexpr float kMaxHighCut = 20000.0f;
    constexpr float kMaxTapeMs = 2000.0f;
    constexpr float kMaxReverseMs = 4000.0f;
    constexpr float kMaxNonlinearSeconds = 3.0f;
}
