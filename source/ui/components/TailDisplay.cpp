/*
 * Advanced Reverb - Open-source reverb plugin
 * Copyright (C) 2026 Advanced Reverb contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "TailDisplay.h"
#include "../../PluginProcessor.h"
#include "../LookAndFeel/ColourPalette.h"

TailDisplay::TailDisplay (AdvancedReverbProcessor& p) : processor (p)
{
    setComponentID ("display.tail");
    setOpaque (true);
    startTimerHz (Constants::kUITimerHz);
}

void TailDisplay::readSpectrum()
{
    auto& fft = processor.getWetSpectrum();
    auto& buffer = fft.getMagnitudeBuffer();
    const bool fresh = buffer.swapRead();
    if (buffer.getSize() == 0)
        return;
    const float* db = buffer.getReadPointer();
    const int bins = fft.getNumBins();
    const float perBin = (float) fft.getSampleRate() / (float) Constants::kFFTSize;

    for (int i = 0; i < kPoints; ++i)
    {
        // From 40 Hz to 16 kHz, even steps in pitch, the loudest bin of each step
        auto frequency = [] (float position) { return 40.0f * std::pow (400.0f, position); };
        const float from = frequency (((float) i - 0.5f) / (float) (kPoints - 1)) / perBin;
        const float to = frequency (((float) i + 0.5f) / (float) (kPoints - 1)) / perBin;
        float value;
        if (to - from < 1.5f)
        {
            const float at = juce::jlimit (1.0f, (float) (bins - 2), 0.5f * (from + to));
            const int bin = (int) at;
            value = db[bin] + (at - (float) bin) * (db[bin + 1] - db[bin]);
        }
        else
        {
            value = -200.0f;
            for (int bin = juce::jmax (1, (int) from); bin <= juce::jmin (bins - 1, (int) to); ++bin)
                value = juce::jmax (value, db[bin]);
        }
        // Music falls off towards the highs; lift them by 3 dB per octave
        value += 3.0f * 8.6f * (float) i / (float) (kPoints - 1);
        const float target = fresh ? juce::jlimit (0.0f, 1.0f, (value + 84.0f) / 72.0f) : 0.0f;
        auto& c = current[(size_t) i];
        c = fresh ? c + 0.6f * (target - c) : 0.9f * c;
    }
}

void TailDisplay::timerCallback()
{
    if (! isShowing())
        return;
    const auto settings = processor.getSettings();
    const bool changed = (int) settings.mode != mode || settings.freeze != frozen || settings.infinite != infinite;
    mode = (int) settings.mode;
    frozen = settings.freeze;
    infinite = settings.infinite;
    glow += 0.12f * ((frozen || infinite ? 1.0f : 0.0f) - glow);

    readSpectrum();
    level = juce::jmax (0.92f * level, juce::jmin (1.0f, processor.getEngine().getWetPeak()));
    float loudest = 0.0f;
    for (float v : current)
        loudest = juce::jmax (loudest, v);
    // Nothing to see for long enough: stop drawing
    quietFrames = loudest > 0.002f || changed || glow > 0.01f ? 0 : quietFrames + 1;
    if (quietFrames > (int) kFramesPerRidge * (kRidges + 2))
        return;

    if (++frame >= (int) kFramesPerRidge)
    {
        frame = 0;
        newest = (newest + 1) % kRidges;
    }
    ridges[(size_t) newest] = current;
    repaint();
}

void TailDisplay::paint (juce::Graphics& g)
{
    const auto area = getLocalBounds().toFloat();
    auto accent = ColourPalette::forMode (juce::jmax (0, mode));
    accent = accent.interpolatedWith (juce::Colour (0xffbfeaff), 0.55f * glow);

    g.setGradientFill ({ ColourPalette::background().interpolatedWith (accent, 0.10f + 0.10f * level), area.getCentreX(), area.getY(),
                         ColourPalette::background(), area.getCentreX(), area.getBottom(), false });
    g.fillRect (area);

    const float front = area.getBottom() - 14.0f, back = area.getY() + area.getHeight() * 0.24f;
    const float ridgeHeight = area.getHeight() * 0.46f;
    const float progress = (float) frame / kFramesPerRidge;
    const float middle = area.getCentreX();

    // Far to near, each one hiding what is behind it
    for (int age = kRidges - 1; age >= 0; --age)
    {
        const auto& ridge = ridges[(size_t) ((newest - age + kRidges) % kRidges)];
        const float depth = juce::jlimit (0.0f, 1.0f, ((float) age + (age == 0 ? 0.0f : progress)) / (float) kRidges);
        const float perspective = 1.0f / (1.0f + 1.6f * depth);
        const float near = (perspective - 1.0f / 2.6f) / (1.0f - 1.0f / 2.6f);      // 1 in front, 0 at the horizon
        const float base = back + (front - back) * near;
        const float half = area.getWidth() * 0.56f * (0.42f + 0.58f * near);
        const float height = ridgeHeight * (0.35f + 0.65f * near);

        juce::Path line;
        for (int i = 0; i < kPoints; ++i)
        {
            const float x = middle - half + 2.0f * half * (float) i / (float) (kPoints - 1);
            const float edge = std::sin (juce::MathConstants<float>::pi * (float) i / (float) (kPoints - 1));
            const float y = base - height * ridge[(size_t) i] * juce::jmin (1.0f, 3.0f * edge);
            i == 0 ? line.startNewSubPath (x, y) : line.lineTo (x, y);
        }
        juce::Path body (line);
        body.lineTo (middle + half, base + 3.0f);
        body.lineTo (middle - half, base + 3.0f);
        body.closeSubPath();
        g.setColour (ColourPalette::background().interpolatedWith (accent, 0.05f + 0.07f * near).withAlpha (0.92f));
        g.fillPath (body);
        g.setColour (accent.withAlpha (0.10f + 0.85f * near * near));
        g.strokePath (line, juce::PathStrokeType (0.7f + 0.9f * near));
    }

    g.setFont (pfs::Fonts::getBody (10.0f));
    g.setColour (ColourPalette::axisText().withAlpha (0.8f));
    for (auto [hz, text] : { std::pair { 100.0f, "100" }, { 1000.0f, "1k" }, { 10000.0f, "10k" } })
    {
        const float position = std::log (hz / 40.0f) / std::log (400.0f);
        const float x = middle + area.getWidth() * 0.56f * (2.0f * position - 1.0f);
        g.drawText (text, juce::Rectangle<float> (x - 20.0f, area.getBottom() - 13.0f, 40.0f, 12.0f), juce::Justification::centred, false);
    }
    if (frozen || infinite)
    {
        g.setFont (pfs::Fonts::getBold (13.0f));
        g.setColour (accent.withAlpha (0.65f + 0.35f * std::sin ((float) juce::Time::getMillisecondCounter() * 0.004f)));
        g.drawText (frozen ? "FROZEN" : "INFINITE", area.reduced (14.0f, 10.0f), juce::Justification::topLeft, false);
    }
    g.setColour (ColourPalette::gridLineStrong());
    g.fillRect (area.withLeft (area.getRight() - 1.0f));
}
