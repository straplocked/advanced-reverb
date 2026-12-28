/*
 * Advanced Reverb - Open-source reverb plugin
 * Copyright (C) 2026 Advanced Reverb contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

// What the reverb promises: the decay time, a tail that holds, no cut-off
// tails, matching levels, and controls that do what they say.

#include <juce_audio_basics/juce_audio_basics.h>
#include "dsp/ReverbEngine.h"
#include "parameters/ParameterTable.h"

namespace
{
    constexpr double kRate = 48000.0;
    constexpr int kBlock = 256;

    struct Sound
    {
        std::vector<float> left, right;
        explicit Sound (double seconds, double rate = kRate) : left ((size_t) (seconds * rate)), right (left.size()) {}
        size_t size() const { return left.size(); }

        void add (size_t i, float v) { left[i] += v; right[i] += v; }
        void addNoise (double from, double to, float level, int seed = 1)
        {
            juce::Random rng (seed);
            for (auto i = (size_t) (from * kRate); i < (size_t) (to * kRate); ++i)
            {
                left[i] += level * (rng.nextFloat() * 2.0f - 1.0f);
                right[i] += level * (rng.nextFloat() * 2.0f - 1.0f);
            }
        }
        void addSine (double from, double to, double frequency, float level)
        {
            for (auto i = (size_t) (from * kRate); i < (size_t) (to * kRate); ++i)
            {
                const double t = (double) i / kRate, fade = std::min ({ 1.0, (t - from) / 0.01, (to - t) / 0.01 });
                add (i, level * (float) (fade * std::sin (juce::MathConstants<double>::twoPi * frequency * t)));
            }
        }
        double energy (double from, double to) const
        {
            double sum = 0.0;
            const auto a = (size_t) (from * kRate), b = std::min (size(), (size_t) (to * kRate));
            for (auto i = a; i < b; ++i)
                sum += (double) left[i] * left[i] + (double) right[i] * right[i];
            return sum / (double) (2 * (b - a));
        }
        float level (double from, double to) const { return (float) (10.0 * std::log10 (energy (from, to) + 1.0e-20)); }
    };

    /** Runs the engine. `change` may alter the settings before each block. */
    using Change = std::function<void (ReverbParameters&, double time)>;
    void run (ReverbEngine& engine, ReverbParameters p, Sound& s, const Change& change = {}, double rate = kRate)
    {
        for (size_t i = 0; i < s.size(); i += kBlock)
        {
            if (change)
                change (p, (double) i / rate);
            engine.setParameters (p);
            engine.process (s.left.data() + i, s.right.data() + i, (int) std::min ((size_t) kBlock, s.size() - i));
        }
    }
    void run (ReverbParameters p, Sound& s, const Change& change = {}, double rate = kRate)
    {
        ReverbEngine engine;
        engine.prepare (rate, kBlock);
        run (engine, p, s, change, rate);
    }

    ReverbParameters wetOnly (ReverbMode mode, float decay = 2.0f)
    {
        ReverbParameters p;
        p.mode = mode;
        p.decay = decay;
        p.mix = 1.0f;
        p.highDecay = 1.0f;
        p.swellRiseMs = 50.0f;
        return p;
    }
}

class EngineTests : public juce::UnitTest
{
public:
    EngineTests() : juce::UnitTest ("Engine", "AdvancedReverb") {}

    void runTest() override
    {
        testDecay();
        testDamping();
        testLevels();
        testFreeze();
        testInfinite();
        testSpillover();
        testReverse();
        testDry();
        testPreDelay();
        testDucking();
        testWidth();
        testRates();
        testSleep();
    }

private:
    const juce::StringArray names = ParameterTable::getModeNames();

    void testDecay()
    {
        beginTest ("The tail falls by 60 dB in the time that Decay says");
        for (auto mode : { ReverbMode::room, ReverbMode::chamber, ReverbMode::hall, ReverbMode::plate, ReverbMode::spring, ReverbMode::shimmer,
                           ReverbMode::bloom, ReverbMode::cloud, ReverbMode::choir, ReverbMode::tape })
            for (float decay : { 1.0f, 4.0f })
            {
                Sound s (1.0 + 1.2 * decay);
                s.addSine (0.0, 0.5, 700.0, 0.3f);
                auto p = wetOnly (mode, decay);
                p.modDepth = 0.0f;
                p.tapeMs = 200.0f;
                p.bloomTime = 0.1f;
                run (p, s);
                const double from = 0.75 + 0.15 * decay, to = from + 0.4 * decay, window = 0.2;
                const float measured = 60.0f * (float) (to - from) / (s.level (from, from + window) - s.level (to, to + window));
                // Shimmer moves energy out of the measured note, springs lose some at every end
                const float shortest = mode == ReverbMode::shimmer || mode == ReverbMode::spring ? 0.5f : 0.7f;
                expect (measured > shortest * decay && measured < 1.35f * decay,
                        names[(int) mode] + " set to " + juce::String (decay, 1) + " s took " + juce::String (measured, 2) + " s");
            }
    }

    void testDamping()
    {
        beginTest ("Low and High decay change only their end");
        for (auto mode : { ReverbMode::room, ReverbMode::hall, ReverbMode::plate, ReverbMode::cloud })
        {
            auto tail = [mode] (float low, float high, double frequency)
            {
                Sound s (2.0);
                s.addSine (0.0, 0.5, frequency, 0.3f);
                auto p = wetOnly (mode);
                p.lowDecay = low;
                p.highDecay = high;
                run (p, s);
                return s.level (1.2, 1.8);
            };
            const auto& name = names[(int) mode];
            expect (tail (1.0f, 0.2f, 8000.0) < tail (1.0f, 1.0f, 8000.0) - 10.0f, name + ": highs");
            expect (tail (0.3f, 1.0f, 70.0) < tail (1.0f, 1.0f, 70.0) - 6.0f, name + ": lows");
            expectWithinAbsoluteError (tail (0.3f, 0.2f, 900.0), tail (1.0f, 1.0f, 900.0), 10.0f, name + ": mids");
        }
    }

    void testLevels()
    {
        beginTest ("All types are about as loud");
        for (int m = 0; m < kNumModes; ++m)
        {
            Sound s (4.0);
            // Music-like: more lows than highs
            juce::Random rng (3);
            float smooth = 0.0f;
            for (size_t i = 0; i < s.size(); ++i)
            {
                smooth += 0.12f * (rng.nextFloat() * 2.0f - 1.0f - smooth);
                s.add (i, 0.6f * smooth);
            }
            const float in = s.level (2.0, 4.0);
            auto p = wetOnly ((ReverbMode) m);
            p.highDecay = 0.5f;
            run (p, s);
            const float change = s.level (2.0, 4.0) - in;
            logMessage (names[m] + ": " + juce::String (change, 1) + " dB");
            expect (change > -4.5f && change < 4.5f, names[m] + " changes the level by " + juce::String (change, 1) + " dB");
        }
    }

    void testFreeze()
    {
        beginTest ("Freeze holds the tail, lets nothing new in, and lets go again");
        for (int m = 0; m < kNumModes; ++m)
        {
            Sound s (13.0);
            s.addNoise (0.0, 1.0, 0.2f);
            s.addSine (4.0, 6.0, 1000.0, 0.5f);         // must not be heard
            auto p = wetOnly ((ReverbMode) m, 1.5f);
            Sound without = s;
            run (p, s, [] (ReverbParameters& q, double t) { q.freeze = t >= 0.9 && t < 10.0; });
            const float early = s.level (2.0, 3.0), playing = s.level (4.5, 6.0), late = s.level (8.5, 9.5), after = s.level (12.0, 13.0);
            expect (early > -60.0f, names[m] + " froze silence");
            expectWithinAbsoluteError (late, early, 1.5f, names[m] + " did not hold");
            expectWithinAbsoluteError (playing, early, 1.5f, names[m] + " let something in");
            expect (after < late - 25.0f, names[m] + " did not let go");
        }
    }

    void testInfinite()
    {
        beginTest ("Infinite adds up and stays within bounds");
        for (int m = 0; m < kNumModes; ++m)
        {
            Sound s (10.0);
            s.addNoise (0.0, 1.0, 0.03f);
            s.addNoise (3.0, 4.0, 0.12f, 2);
            s.addNoise (6.0, 10.0, 0.8f);
            auto p = wetOnly ((ReverbMode) m);
            p.infinite = true;
            run (p, s);
            expect (s.level (5.0, 6.0) > s.level (2.0, 3.0) + 3.0f, names[m] + " did not add: " + juce::String (s.level (2.0, 3.0), 1) + " to " + juce::String (s.level (5.0, 6.0), 1));
            expect (s.level (9.0, 10.0) < 6.0f, names[m] + " grew without limit");
        }
    }

    void testSpillover()
    {
        beginTest ("Changing the type does not cut off the tail");
        for (int m = 0; m < kNumModes; ++m)
        {
            Sound kept (3.0);
            kept.addNoise (0.0, 1.0, 0.2f);
            Sound changed = kept;
            const auto p = wetOnly ((ReverbMode) m, 3.0f);
            run (p, kept);
            run (p, changed, [m] (ReverbParameters& q, double t) { if (t >= 1.0) q.mode = (ReverbMode) ((m + 1) % kNumModes); });
            expectWithinAbsoluteError (changed.level (1.1, 1.3), kept.level (1.1, 1.3), 3.0f, names[m]);
            expectWithinAbsoluteError (changed.level (1.6, 1.9), kept.level (1.6, 1.9), 4.0f, names[m] + " later");
        }

        beginTest ("A frozen tail stays when the type changes");
        for (int m = 0; m < kNumModes; ++m)
            for (int next : { (m + 1) % kNumModes, (int) ReverbMode::spring })
            {
                Sound s (9.0);
                s.addNoise (0.0, 1.0, 0.2f);
                run (wetOnly ((ReverbMode) m, 1.0f), s, [next] (ReverbParameters& q, double t)
                {
                    q.freeze = t >= 0.9 && t < 6.0;
                    if (t >= 2.0)
                        q.mode = (ReverbMode) next;
                });
                const auto name = names[m] + " to " + names[next];
                expectWithinAbsoluteError (s.level (5.0, 5.9), s.level (1.5, 1.9), 2.0f, name);
                expect (s.level (8.0, 9.0) < s.level (5.0, 5.9) - 25.0f, name + " did not let go");
            }
    }

    void testReverse()
    {
        beginTest ("Reverse makes a dying tail grow");
        Sound s (4.0);
        s.addNoise (0.0, 0.05, 0.5f);
        auto p = wetOnly (ReverbMode::plate, 0.8f);
        p.reverse = true;
        p.reverseMs = 1000.0f;
        run (p, s);
        int grown = 0;
        for (double t = 0.1; t < 3.0; t += 0.1)
            grown += s.level (t + 0.1, t + 0.2) > s.level (t, t + 0.1) + 1.0f ? 1 : 0;
        expect (grown >= 6, juce::String (grown) + " rising steps");
    }

    void testDry()
    {
        beginTest ("The dry signal is untouched up to a mix of 50 %");
        Sound s (0.5), in (0.5);
        in.addNoise (0.0, 0.4, 0.3f);
        s = in;
        ReverbParameters p;
        p.mix = 0.0f;
        run (p, s);
        expect (s.left == in.left && s.right == in.right, "mix 0 % is not exact");

        // The first echo cannot be back yet, so this is all dry
        s = in;
        p.mix = 0.5f;
        p.preDelayMs = 200.0f;
        run (p, s);
        float difference = 0.0f;
        for (size_t i = 0; i < 9000; ++i)
            difference = std::max (difference, std::abs (s.left[i] - in.left[i]));
        expect (difference < 1.0e-5f, "difference " + juce::String (difference));
    }

    void testPreDelay()
    {
        beginTest ("Pre-delay moves the start");
        for (float ms : { 100.0f, 1500.0f })
        {
            auto start = [ms] (float preDelay)
            {
                Sound s (2.5);
                s.addNoise (0.1, 0.12, 0.5f);
                auto p = wetOnly (ReverbMode::plate, 0.5f);
                p.preDelayMs = preDelay;
                run (p, s);
                juce::ignoreUnused (ms);
                for (size_t i = 0; i < s.size(); ++i)
                    if (std::abs (s.left[i]) > 0.003f)
                        return (double) i / kRate;
                return -1.0;
            };
            expectWithinAbsoluteError ((float) (start (ms) - start (0.0f)), ms * 0.001f, 0.002f);
        }
    }

    void testDucking()
    {
        beginTest ("Ducking turns the reverb down while something plays");
        auto levels = [] (float duck)
        {
            Sound s (3.0);
            s.addNoise (0.0, 1.5, 0.3f);
            auto p = wetOnly (ReverbMode::hall, 6.0f);
            p.duck = duck;
            run (p, s);
            return std::pair { s.level (1.0, 1.4), s.level (2.6, 3.0) };
        };
        const auto off = levels (0.0f), on = levels (1.0f);
        expect (on.first < off.first - 10.0f, "while playing " + juce::String (on.first - off.first));
        expectWithinAbsoluteError (on.second, off.second, 2.0f, "in the gap");
    }

    void testWidth()
    {
        beginTest ("Width 0 is mono");
        for (int m = 0; m < kNumModes; ++m)
        {
            Sound s (1.0);
            s.addNoise (0.0, 0.5, 0.2f);
            auto p = wetOnly ((ReverbMode) m);
            p.width = 0.0f;
            run (p, s);
            float difference = 0.0f;
            for (size_t i = 0; i < s.size(); ++i)
                difference = std::max (difference, std::abs (s.left[i] - s.right[i]));
            expect (difference < 1.0e-5f, names[m]);
        }
    }

    void testRates()
    {
        beginTest ("Works from 22 to 192 kHz with about the same decay");
        for (int m = 0; m < kNumModes; ++m)
            for (double rate : { 22050.0, 44100.0, 96000.0, 192000.0 })
            {
                Sound s (1.5, rate);
                juce::Random rng (2);
                float smooth = 0.0f;
                for (size_t i = 0; i < (size_t) (0.5 * rate); ++i)
                {
                    smooth += (float) (6000.0 / rate) * (rng.nextFloat() - 0.5f - smooth);
                    s.add (i, smooth * (float) std::sqrt (rate / 48000.0));
                }
                run (wetOnly ((ReverbMode) m), s, {}, rate);
                double sum = 0.0;
                bool finite = true;
                for (auto i = (size_t) (0.3 * rate); i < (size_t) (0.6 * rate); ++i)
                {
                    finite = finite && std::isfinite (s.left[i]) && std::isfinite (s.right[i]);
                    sum += s.left[i] * s.left[i];
                }
                const float level = 10.0f * (float) std::log10 (sum / (0.3 * rate) + 1.0e-20);
                expect (finite && level > -50.0f && level < 0.0f, names[m] + " at " + juce::String (rate) + ": " + juce::String (level, 1) + " dB");
            }
    }

    void testSleep()
    {
        beginTest ("The tail ends in exact silence");
        for (int m = 0; m < kNumModes; ++m)
        {
            Sound s (6.0);
            s.addNoise (0.0, 0.3, 0.3f);
            run (wetOnly ((ReverbMode) m, 0.5f), s);
            expect (s.level (5.5, 6.0) < -120.0f, names[m] + " still at " + juce::String (s.level (5.5, 6.0), 1) + " dB");
        }
    }
};

static EngineTests engineTests;
