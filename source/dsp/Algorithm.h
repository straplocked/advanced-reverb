/*
 * Advanced Reverb - Open-source reverb plugin
 * Copyright (C) 2026 Advanced Reverb contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include "Basics.h"
#include "ReverbTypes.h"

namespace reverb
{

/** One reverb type. The engine smooths the settings, applies pre-delay,
    saturation and everything after the tail. */
class Algorithm
{
public:
    virtual ~Algorithm() = default;

    virtual void prepare (double sampleRate) = 0;
    /** Forgets all sound. */
    virtual void clear() = 0;
    /** The tail has died away and new sound arrives: take over new lengths at once. */
    virtual void restart() = 0;
    /** False if update() ignores `hold`; the engine then holds the tail itself. */
    virtual bool canHold() const { return true; }

    /**
     * Once per tick, before process().
     * hold: 0 normal, 1 keep the tail for ever (moves smoothly in between).
     * limit: with hold, new sound keeps coming in, so make room for it.
     */
    virtual void update (const ReverbParameters&, float hold, bool limit) = 0;

    /** At most kTick samples. The outputs hold only the reverb. */
    virtual void process (const float* inL, const float* inR, float* outL, float* outR, int numSamples) = 0;
};

/** Longer tails add up to more level. This evens out about half of it. */
inline float levelForDecay (float decay) noexcept
{
    return std::pow (2.0f / std::clamp (decay, 0.2f, 30.0f), 0.3f);
}

} // namespace reverb
