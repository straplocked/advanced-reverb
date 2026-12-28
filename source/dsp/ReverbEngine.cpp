/*
 * Advanced Reverb - Open-source reverb plugin
 * Copyright (C) 2026 Advanced Reverb contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "ReverbEngine.h"
#include "../utils/Constants.h"
#include "NonlinearReverb.h"
#include "PlateReverb.h"
#include "SpringReverb.h"
#include "TankReverb.h"
#include "TapeReverb.h"

using namespace reverb;

namespace
{
    // Makes all types about equally loud at their default settings (tests/EngineTests.cpp measures it)
    constexpr std::array<float, kNumModes> kModeLevel { 0.66f, 0.74f, 1.0f, 0.8f, 0.21f, 1.26f, 1.19f, 1.46f, 1.24f, 1.35f, 1.48f, 1.0f };

    constexpr float kSilence = 1.0e-6f;
    constexpr float kSleepAfterSeconds = 4.2f;      // longer than the slowest type needs to start
    constexpr float kReleasedDecay = 8.0f;          // the longest tail left behind by a type change

    std::unique_ptr<Algorithm> create (ReverbMode mode)
    {
        switch (mode)
        {
            case ReverbMode::plate:     return std::make_unique<PlateReverb>();
            case ReverbMode::spring:    return std::make_unique<SpringReverb>();
            case ReverbMode::tape:      return std::make_unique<TapeReverb>();
            case ReverbMode::nonlinear: return std::make_unique<NonlinearReverb>();
            case ReverbMode::room:
            case ReverbMode::chamber:
            case ReverbMode::hall:
            case ReverbMode::shimmer:
            case ReverbMode::bloom:
            case ReverbMode::cloud:
            case ReverbMode::choir:
            case ReverbMode::swell:     break;
        }
        return std::make_unique<TankReverb> (mode);
    }
}

ReverbEngine::ReverbEngine()
{
    for (int i = 0; i < kNumModes; ++i)
        slots[(size_t) i].algorithm = create ((ReverbMode) i);

    using P = ReverbParameters;
    for (auto member : { &P::size, &P::diffusion, &P::modDepth, &P::tone, &P::width, &P::drive, &P::duck, &P::mix, &P::outputGainDb,
                         &P::distance, &P::plateMetal, &P::springDwell, &P::springTension, &P::shimmerAmount, &P::shimmerBalance,
                         &P::bloomHarmonics, &P::cloudHaze, &P::cloudEnsemble, &P::choirVowel, &P::choirIntensity, &P::choirMotion,
                         &P::nonlinearRepeats })
        smoothed.push_back ({ member, false, {} });
    for (auto member : { &P::decay, &P::lowDecay, &P::highDecay, &P::modRate, &P::lowCut, &P::highCut })
        smoothed.push_back ({ member, true, {} });
}

void ReverbEngine::prepare (double sampleRate, int maxBlockSize)
{
    rate = sampleRate;
    for (auto& slot : slots)
        slot.algorithm->prepare (sampleRate);
    for (auto& s : smoothed)
        s.value.prepare (sampleRate, 25.0f);
    for (auto* s : { &swellAmount, &swellDryAmount, &driveBeforeAmount, &driveAfterAmount, &hold, &gate })
        s->prepare (sampleRate, 20.0f);

    swell.prepare (sampleRate);
    preDelayL.prepare ((int) (0.001 * Constants::kMaxPreDelayMs * sampleRate) + 4);
    preDelayR.prepare (preDelayL.getMaxDelay());
    preDelayStep = 1.0f / (float) (0.04 * sampleRate);
    holder.prepare (sampleRate, { 29.0f, 97.0f, 13.0f, 1.0f, 83 });
    reverser.prepare (sampleRate, 0.001f * Constants::kMaxReverseMs);
    for (auto& t : tilt)
        t.set (900.0f, sampleRate);
    for (auto& w : wet)
        w.assign ((size_t) std::max (1, maxBlockSize), 0.0f);
    reset();
}

void ReverbEngine::reset()
{
    for (auto& slot : slots)
    {
        slot.algorithm->clear();
        slot.awake = false;
        slot.inputLevel = 0.0f;
        slot.input.snap (0.0f);
        slot.quietTicks = 0;
    }
    activeMode = -1;
    swell.clear();
    preDelayL.clear();
    preDelayR.clear();
    preDelayFade = 1.0f;
    for (auto* pair : { &driveBefore, &driveAfter })
        for (auto& s : *pair)
            s.reset();
    holder.clear();
    holderLevel = 0.0f;
    holderRamp.snap (0.0f);
    reverser.clear();
    for (auto& t : tilt)
        t.z = 0.0f;
    for (auto& side : cuts)
        for (auto& f : side)
            f.reset();
    duckEnvelope = 0.0f;
    for (auto& w : wet)
        std::fill (w.begin(), w.end(), 0.0f);
    tickPosition = 0;
    first = true;
}

void ReverbEngine::snapSettings() noexcept
{
    for (auto& s : smoothed)
        s.value.snap (s.logarithmic ? std::log (wanted.*(s.member)) : wanted.*(s.member));
}

void ReverbEngine::tick() noexcept
{
    // ---- Settings ----
    if (first)
        snapSettings();
    now = wanted;
    for (auto& s : smoothed)
    {
        s.value.setTarget (s.logarithmic ? std::log (wanted.*(s.member)) : wanted.*(s.member));
        const bool moving = s.value.tick();
        if (moving || s.value.get() != s.value.getTarget())
            now.*(s.member) = s.logarithmic ? std::exp (s.value.get()) : s.value.get();
    }
    auto smooth = [this] (Smoother& s, float target)
    {
        s.setTarget (target);
        if (first) s.snap (target);
        else s.tick();
        return s.get();
    };
    auto ramp = [this] (Ramp& r, float target)
    {
        if (first) r.snap (target);
        else r.to (target);
    };

    // ---- Type ----
    const int mode = (int) now.mode;
    if (mode != activeMode)
    {
        auto& slot = slots[(size_t) mode];
        if (! slot.awake)
            slot.algorithm->restart();
        slot.awake = true;
        slot.quietTicks = 0;
        activeMode = mode;
    }
    const float holding = smooth (hold, now.freeze || now.infinite ? 1.0f : 0.0f);
    const bool limit = now.infinite && ! now.freeze;
    ramp (gateRamp, smooth (gate, now.freeze ? 0.0f : 1.0f));

    const float fadeStep = (float) kTick / (float) (0.03 * rate);
    for (int i = 0; i < kNumModes; ++i)
    {
        auto& slot = slots[(size_t) i];
        if (! slot.awake)
            continue;
        const bool current = i == activeMode;
        slot.inputLevel = std::clamp (slot.inputLevel + (current ? fadeStep : -fadeStep), 0.0f, 1.0f);
        if (first)
            slot.inputLevel = current ? 1.0f : 0.0f;
        ramp (slot.input, slot.inputLevel);
        // Freeze and Infinite hold everything that sounds, also what an earlier type left behind
        if (current)
        {
            slot.settings = now;
            slot.algorithm->update (now, holding, limit);
        }
        else
        {
            slot.settings.decay = std::min (slot.settings.decay, kReleasedDecay);
            slot.algorithm->update (slot.settings, holding, limit);
            if (slot.quietTicks > (int) (kSleepAfterSeconds * (float) rate / (float) kTick))
                slot.awake = false;
        }
    }

    // ---- Holding for the types that cannot ----
    holderUsed = ! slots[(size_t) activeMode].algorithm->canHold() || holderLevel > 0.001f;
    if (holderUsed)
    {
        TankSettings t;
        t.scale = 1.0f;
        const float target = holding;
        t.decay = holderLevel > 0.001f ? std::max (1.0f, std::min (now.decay, 10.0f)) : 1.0f;
        t.highDecay = 0.8f;
        t.diffusion = 0.8f;
        t.modDepth = 0.3f;
        t.hold = target;
        t.limit = limit;
        holder.update (t);
        if (target >= holderLevel) holderLevel = target;
        else holderLevel = std::max (0.0f, holderLevel * loopGain ((float) kTick / (float) rate, 0.7f * std::min (now.decay, 10.0f)) - 1.0e-7f);
        ramp (holderRamp, holderLevel);
    }

    // ---- Before ----
    const bool swelling = now.mode == ReverbMode::swell;
    ramp (swellWet, smooth (swellAmount, swelling ? 1.0f : 0.0f));
    ramp (swellDry, smooth (swellDryAmount, swelling && now.swellDry ? 1.0f : 0.0f));

    const int wantedDelay = std::clamp ((int) std::lround (now.preDelayMs * 0.001 * rate) + 1, 1, preDelayL.getMaxDelay());
    if (first)
        preDelay = oldPreDelay = wantedDelay;
    if (preDelayFade >= 1.0f && wantedDelay != preDelay)
    {
        oldPreDelay = preDelay;
        preDelay = wantedDelay;
        preDelayFade = 0.0f;
    }
    const float beforeMix = smooth (driveBeforeAmount, now.driveAfter ? 0.0f : 1.0f);
    const float driven = std::min (1.0f, now.drive * 12.0f);       // fades in over the first few percent
    ramp (driveBeforeMix, driven * beforeMix);
    ramp (driveAfterMix, driven * smooth (driveAfterAmount, now.driveAfter ? 1.0f : 0.0f));
    ramp (driveGain, dbToGain (30.0f * now.drive));

    // ---- After ----
    // A tilt around 900 Hz, 9 dB each way
    ramp (tiltLow, dbToGain (-9.0f * now.tone));
    ramp (tiltHigh, dbToGain (9.0f * now.tone));
    for (auto& side : cuts)
    {
        side[0].set (now.lowCut, 0.7071f, rate);
        side[1].set (now.highCut, 0.7071f, rate);
    }
    ramp (lowCutMix, std::clamp ((now.lowCut - 20.0f) / 5.0f, 0.0f, 1.0f));
    ramp (highCutMix, std::clamp ((20000.0f - now.highCut) / 2000.0f, 0.0f, 1.0f));
    ramp (width, now.width);

    // The envelope runs in process(), so this reacts within a tick
    const float levelDb = 20.0f * std::log10 (duckEnvelope + 1.0e-6f);
    const float over = std::clamp ((levelDb + 45.0f) / 33.0f, 0.0f, 1.0f);
    const float duckGain = dbToGain (-30.0f * now.duck * over);
    ramp (ducking, duckGain);
    shownDucking.store (duckGain, std::memory_order_relaxed);

    // Up to 50 % the dry signal stays as it is, above that it fades out
    const float out = dbToGain (now.outputGainDb);
    ramp (dryGain, out * std::min (1.0f, 2.0f * (1.0f - now.mix)));
    ramp (wetGain, out * std::min (1.0f, 2.0f * now.mix));
    first = false;
}

void ReverbEngine::process (float* left, float* right, int numSamples) noexcept
{
    for (int done = 0; done < numSamples;)
    {
        if (tickPosition == 0)
            tick();
        const int n = std::min (numSamples - done, kTick - tickPosition);
        render (left + done, right + done, wet[0].data() + done, wet[1].data() + done, n);
        tickPosition = (tickPosition + n) % kTick;
        done += n;
    }
}

void ReverbEngine::render (float* left, float* right, float* wetL, float* wetR, int numSamples) noexcept
{
    float inL[kTick], inR[kTick], dryL[kTick], dryR[kTick], drives[kTick], heldL[kTick], heldR[kTick];

    // ---- Before ----
    const float duckUp = 1.0f - std::exp (-1.0f / (float) (0.004 * rate));
    const float duckDown = 1.0f - std::exp (-1000.0f / (now.duckRelease * (float) rate));
    for (int n = 0; n < numSamples; ++n)
    {
        float l = left[n], r = right[n];
        const float level = std::max (std::abs (l), std::abs (r));
        duckEnvelope += (level > duckEnvelope ? duckUp : duckDown) * (level - duckEnvelope);

        const float sw = swellWet.next(), sd = swellDry.next();
        const float pedal = sw > 0.0f ? swell.process (level, now.swellRiseMs) : 1.0f;
        dryL[n] = l * (1.0f + sd * (pedal - 1.0f));
        dryR[n] = r * (1.0f + sd * (pedal - 1.0f));
        const float g = gateRamp.next() * (1.0f + sw * (pedal - 1.0f));

        preDelayL.write (l * g);
        preDelayR.write (r * g);
        l = preDelayL.read (preDelay);
        r = preDelayR.read (preDelay);
        if (preDelayFade < 1.0f)
        {
            l = preDelayFade * l + (1.0f - preDelayFade) * preDelayL.read (oldPreDelay);
            r = preDelayFade * r + (1.0f - preDelayFade) * preDelayR.read (oldPreDelay);
            preDelayFade = std::min (1.0f, preDelayFade + preDelayStep);
        }

        const float m = driveBeforeMix.next();
        const float drive = drives[n] = driveGain.next();
        if (m > 0.0f)
        {
            const float makeup = 1.0f / std::sqrt (drive);
            l += m * (makeup * driveBefore[0].process (drive * l) - l);
            r += m * (makeup * driveBefore[1].process (drive * r) - r);
        }
        inL[n] = l;
        inR[n] = r;
        wetL[n] = wetR[n] = heldL[n] = heldR[n] = 0.0f;
    }

    // ---- The reverb, and the tails of the types used before ----
    for (int i = 0; i < kNumModes; ++i)
    {
        auto& slot = slots[(size_t) i];
        if (! slot.awake)
            continue;
        float a[kTick], b[kTick], outL[kTick], outR[kTick];
        float peak = 0.0f;
        for (int n = 0; n < numSamples; ++n)
        {
            const float g = slot.input.next();
            a[n] = g * inL[n];
            b[n] = g * inR[n];
            peak = std::max ({ peak, std::abs (a[n]), std::abs (b[n]) });
        }
        // A long silence: nothing is left inside, so nothing needs to run
        const int sleepTicks = (int) (kSleepAfterSeconds * (float) rate / (float) kTick);
        if (peak < kSilence && slot.quietTicks > sleepTicks)
            continue;
        slot.algorithm->process (a, b, outL, outR, numSamples);
        const float level = kModeLevel[(size_t) i];
        for (int n = 0; n < numSamples; ++n)
        {
            wetL[n] += level * outL[n];
            wetR[n] += level * outR[n];
            peak = std::max ({ peak, std::abs (outL[n]), std::abs (outR[n]) });
        }
        if (! slot.algorithm->canHold())
            for (int n = 0; n < numSamples; ++n)
            {
                heldL[n] += level * outL[n];
                heldR[n] += level * outR[n];
            }
        if (peak >= kSilence)
            slot.quietTicks = 0;
        else if (tickPosition + numSamples == kTick)
            ++slot.quietTicks;
    }

    // ---- After ----
    float shown = 0.0f;
    for (int n = 0; n < numSamples; ++n)
    {
        float l = wetL[n], r = wetR[n];

        if (holderUsed)
        {
            alignas (16) float input[Tank::kLines], loop[Tank::kLines];
            // Frozen: the gate is shut, and so is the way in here
            const float open = 0.35f * gateRamp.end;
            for (int i = 0; i < Tank::kLines; ++i)
                input[i] = open * ((i & 1) != 0 ? heldR[n] : heldL[n]) * ((i & 4) != 0 ? -1.0f : 1.0f);
            holder.read (loop);
            float a = 0.0f, b = 0.0f;
            for (int i = 0; i < Tank::kLines; i += 2)
            {
                a += (i & 2) != 0 ? -loop[i] : loop[i];
                b += (i & 2) != 0 ? -loop[i + 1] : loop[i + 1];
            }
            holder.write (loop, input);
            const float g = 0.5f * holderRamp.next();
            l += g * a;
            r += g * b;
        }

        const float m = driveAfterMix.next();
        if (m > 0.0f)
        {
            const float drive = 2.0f * drives[n], makeup = 1.0f / std::sqrt (drive);
            l += m * (makeup * driveAfter[0].process (drive * l) - l);
            r += m * (makeup * driveAfter[1].process (drive * r) - r);
        }

        reverser.process (l, r, now.reverse, 0.001f * now.reverseMs);

        const float tl = tiltLow.next(), th = tiltHigh.next();
        const float lowL = tilt[0].lowpass (l), lowR = tilt[1].lowpass (r);
        l = tl * lowL + th * (l - lowL);
        r = tl * lowR + th * (r - lowR);
        const float lc = lowCutMix.next(), hc = highCutMix.next();
        l += lc * (cuts[0][0].highpass (l) - l);
        r += lc * (cuts[1][0].highpass (r) - r);
        l += hc * (cuts[0][1].lowpass (l) - l);
        r += hc * (cuts[1][1].lowpass (r) - r);

        const float mid = 0.5f * (l + r), side = 0.5f * (l - r) * width.next();
        const float d = ducking.next();
        l = d * (mid + side);
        r = d * (mid - side);

        const float dry = dryGain.next(), g = wetGain.next();
        wetL[n] = l;
        wetR[n] = r;
        left[n] = dry * dryL[n] + g * l;
        right[n] = dry * dryR[n] + g * r;
        shown = std::max ({ shown, std::abs (l), std::abs (r) });
    }
    if (shown > shownPeak.load (std::memory_order_relaxed))
        shownPeak.store (shown, std::memory_order_relaxed);
}
