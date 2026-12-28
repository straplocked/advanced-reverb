/*
 * Advanced Reverb - Open-source reverb plugin
 * Copyright (C) 2026 Advanced Reverb contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "../../dsp/ReverbTypes.h"

class AdvancedReverbProcessor;

/** What the settings do to a single click: when the reverb starts, how it
    rises and how lows, mids and highs die away. The dots can be dragged. */
class DecayGraph : public juce::Component,
                   public juce::SettableTooltipClient,
                   private juce::Timer
{
public:
    explicit DecayGraph (AdvancedReverbProcessor&);

    void paint (juce::Graphics&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

    enum Handle { none = -1, preDelay, decay, low, high, numHandles };
    juce::Point<float> getHandlePosition (Handle) const;

private:
    void timerCallback() override;
    void read();
    float getAttack() const;            // seconds until the reverb is at its loudest
    float getSpan() const;              // seconds on the time axis
    float timeToX (float seconds) const;
    float xToTime (float x) const;
    float dbToY (float db) const;
    juce::Path makeCurve (float decaySeconds, bool closed) const;
    Handle findHandle (juce::Point<float>) const;
    bool isAvailable (Handle) const;
    juce::RangedAudioParameter* getParameter (Handle) const;

    AdvancedReverbProcessor& processor;
    ReverbParameters settings;
    juce::Rectangle<float> plot;
    float ducking = 1.0f, heldSpan = 0.0f;
    Handle hovered = none, dragged = none;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DecayGraph)
};
