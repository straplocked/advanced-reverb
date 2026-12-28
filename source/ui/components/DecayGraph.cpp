/*
 * Advanced Reverb - Open-source reverb plugin
 * Copyright (C) 2026 Advanced Reverb contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "DecayGraph.h"
#include "../../PluginProcessor.h"
#include "../../dsp/NonlinearReverb.h"
#include "../LookAndFeel/ColourPalette.h"

namespace
{
    constexpr float kBottomDb = -60.0f;
}

DecayGraph::DecayGraph (AdvancedReverbProcessor& p) : processor (p)
{
    setComponentID ("display.decay");
    setOpaque (true);
    read();
    startTimerHz (Constants::kUITimerHz);
}

void DecayGraph::read() { settings = processor.getSettings(); }

void DecayGraph::timerCallback()
{
    if (! isShowing())
        return;
    const auto before = settings;
    const float oldDucking = ducking;
    read();
    ducking = processor.getEngine().getDuckingGain();
    // Plain data without padding surprises: compare what is drawn
    auto key = [] (const ReverbParameters& s)
    {
        return std::array<float, 17> { (float) (int) s.mode, s.decay, s.preDelayMs, s.size, s.lowDecay, s.highDecay, s.bloomTime, s.cloudHaze, s.tapeMs,
                                       (float) s.tapeHeads, (float) s.tapeSpacing, (float) s.nonlinearShape, s.nonlinearRepeats, s.swellRiseMs, s.distance,
                                       s.freeze ? 1.0f : 0.0f, s.infinite ? 1.0f : 0.0f };
    };
    if (key (before) != key (settings) || std::abs (oldDucking - ducking) > 0.004f)
        repaint();
}

float DecayGraph::getAttack() const
{
    const float scale = sizeToScale (settings.size);
    switch (settings.mode)
    {
        case ReverbMode::room:    return 0.012f * scale;
        case ReverbMode::chamber: return 0.018f * scale;
        case ReverbMode::hall:    return 0.05f * scale;
        case ReverbMode::plate:   return 0.02f * scale;
        case ReverbMode::spring:  return 0.03f;
        case ReverbMode::shimmer: return 0.09f * scale;
        case ReverbMode::bloom:   return 0.6f * settings.bloomTime;
        case ReverbMode::cloud:   return 0.6f * (0.04f + 0.45f * settings.cloudHaze) * scale;
        case ReverbMode::choir:   return 0.1f * scale;
        case ReverbMode::swell:   return 0.001f * settings.swellRiseMs;
        case ReverbMode::tape:
        case ReverbMode::nonlinear: break;
    }
    return 0.01f;
}

float DecayGraph::getSpan() const
{
    if (dragged != none)        // the axis stands still while a dot moves
        return heldSpan;
    const float length = settings.mode == ReverbMode::nonlinear ? juce::jmin (settings.decay, Constants::kMaxNonlinearSeconds) : settings.decay;
    const float wanted = 1.15f * (0.001f * settings.preDelayMs + getAttack() + length);
    for (float span : { 0.5f, 1.0f, 2.0f, 3.0f, 5.0f, 8.0f, 12.0f, 20.0f, 40.0f })
        if (wanted <= span)
            return span;
    return 80.0f;
}

float DecayGraph::timeToX (float seconds) const { return plot.getX() + plot.getWidth() * seconds / getSpan(); }
float DecayGraph::xToTime (float x) const       { return (x - plot.getX()) / plot.getWidth() * getSpan(); }
float DecayGraph::dbToY (float db) const        { return plot.getY() + plot.getHeight() * juce::jlimit (0.0f, 1.0f, db / kBottomDb); }

juce::Path DecayGraph::makeCurve (float decaySeconds, bool closed) const
{
    const float start = 0.001f * settings.preDelayMs, attack = getAttack();
    const bool held = settings.freeze || settings.infinite;
    juce::Path p;
    p.startNewSubPath (timeToX (start), dbToY (kBottomDb));
    float last = timeToX (start);
    constexpr int kSteps = 160;
    for (int i = 0; i <= kSteps; ++i)
    {
        const float t = getSpan() * (float) i / (float) kSteps;
        if (t < start)
            continue;
        float db;
        if (settings.mode == ReverbMode::nonlinear)
        {
            const float length = juce::jmin (settings.decay, Constants::kMaxNonlinearSeconds);
            const float turns = (t - start) / length;
            const int turn = (int) turns;
            const float gain = turn == 0 ? 1.0f : std::pow (0.85f * settings.nonlinearRepeats, (float) turn);
            db = juce::Decibels::gainToDecibels (gain * reverb::nonlinearEnvelope (settings.nonlinearShape, turns - (float) turn), kBottomDb);
        }
        else
        {
            const float since = t - start;
            const float rise = since >= attack ? 1.0f : std::sin (0.5f * juce::MathConstants<float>::pi * since / attack);
            const float fall = held ? 0.0f : -60.0f * juce::jmax (0.0f, since - attack) / decaySeconds;
            db = juce::Decibels::gainToDecibels (rise * rise, kBottomDb) + fall - 3.0f;
        }
        last = timeToX (t);
        p.lineTo (last, dbToY (db));
    }
    if (closed)
    {
        p.lineTo (last, dbToY (kBottomDb));
        p.closeSubPath();
    }
    return p;
}

bool DecayGraph::isAvailable (Handle handle) const
{
    if (settings.freeze || settings.infinite)
        return handle == preDelay;
    if (settings.mode == ReverbMode::nonlinear || settings.mode == ReverbMode::tape)
        return handle == preDelay || handle == decay;
    return handle != none;
}

juce::RangedAudioParameter* DecayGraph::getParameter (Handle handle) const
{
    const char* const ids[] { ParamIDs::kPreDelay, ParamIDs::kDecay, ParamIDs::kLowDecay, ParamIDs::kHighDecay };
    return handle == none ? nullptr : processor.getAPVTS().getParameter (ids[handle]);
}

juce::Point<float> DecayGraph::getHandlePosition (Handle handle) const
{
    const float start = 0.001f * settings.preDelayMs;
    if (handle == preDelay)
        return { timeToX (start), dbToY (kBottomDb) };
    if (settings.mode == ReverbMode::nonlinear)
        return { timeToX (start + juce::jmin (settings.decay, Constants::kMaxNonlinearSeconds)), dbToY (kBottomDb * 0.5f) };
    // Each dot sits where its line crosses a level of its own, so they never cover each other
    const float at = handle == decay ? 0.55f : (handle == low ? 0.35f : 0.75f);
    const float factor = handle == low ? settings.lowDecay : (handle == high ? settings.highDecay : 1.0f);
    return { timeToX (start + getAttack() + at * settings.decay * factor), dbToY (-60.0f * at - 3.0f) };
}

DecayGraph::Handle DecayGraph::findHandle (juce::Point<float> position) const
{
    Handle best = none;
    float distance = 14.0f;
    for (int i = 0; i < numHandles; ++i)
    {
        const auto handle = (Handle) i;
        const float d = isAvailable (handle) ? getHandlePosition (handle).getDistanceFrom (position) : 1000.0f;
        if (d < distance)
        {
            distance = d;
            best = handle;
        }
    }
    return best;
}

void DecayGraph::mouseMove (const juce::MouseEvent& e)
{
    const auto handle = findHandle (e.position);
    if (handle != hovered)
    {
        hovered = handle;
        setMouseCursor (handle == none ? juce::MouseCursor::NormalCursor : juce::MouseCursor::LeftRightResizeCursor);
        repaint();
    }
}

void DecayGraph::mouseExit (const juce::MouseEvent&)
{
    hovered = none;
    repaint();
}

void DecayGraph::mouseDown (const juce::MouseEvent& e)
{
    const auto handle = findHandle (e.position);
    auto* parameter = getParameter (handle);
    if (parameter == nullptr)
        return;
    if (e.mods.isCommandDown() || e.mods.isPopupMenu())
    {
        parameter->beginChangeGesture();
        parameter->setValueNotifyingHost (parameter->getDefaultValue());
        parameter->endChangeGesture();
        return;
    }
    heldSpan = getSpan();
    dragged = handle;
    parameter->beginChangeGesture();
    if (handle == preDelay)     // dragging a synced pre-delay means: no longer synced
        if (auto* sync = processor.getAPVTS().getParameter (ParamIDs::kPreDelaySync); sync->getValue() > 0.0f)
        {
            sync->beginChangeGesture();
            sync->setValueNotifyingHost (0.0f);
            sync->endChangeGesture();
        }
}

void DecayGraph::mouseDrag (const juce::MouseEvent& e)
{
    auto* parameter = getParameter (dragged);
    if (parameter == nullptr)
        return;
    const float start = 0.001f * settings.preDelayMs;
    const float time = xToTime (e.position.x);
    float value = 0.0f;
    switch (dragged)
    {
        case preDelay:   value = 1000.0f * time; break;
        case decay:      value = settings.mode == ReverbMode::nonlinear ? time - start : (time - start - getAttack()) / 0.55f; break;
        case low:        value = (time - start - getAttack()) / (0.35f * settings.decay); break;
        case high:       value = (time - start - getAttack()) / (0.75f * settings.decay); break;
        case none:
        case numHandles: return;
    }
    const auto range = parameter->getNormalisableRange();
    parameter->setValueNotifyingHost (parameter->convertTo0to1 (juce::jlimit (range.start, range.end, value)));
    read();
    repaint();
}

void DecayGraph::mouseUp (const juce::MouseEvent&)
{
    if (auto* parameter = getParameter (dragged))
        parameter->endChangeGesture();
    dragged = none;
    repaint();
}

void DecayGraph::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (auto* parameter = getParameter (findHandle (e.position)))
    {
        parameter->beginChangeGesture();
        parameter->setValueNotifyingHost (parameter->getDefaultValue());
        parameter->endChangeGesture();
    }
}

void DecayGraph::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& wheel)
{
    // Anywhere on the graph: longer or shorter
    auto* parameter = getParameter (decay);
    if (dragged != none || wheel.isInertial)
        return;
    parameter->beginChangeGesture();
    parameter->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, parameter->getValue() + 0.12f * wheel.deltaY));
    parameter->endChangeGesture();
}

void DecayGraph::paint (juce::Graphics& g)
{
    plot = getLocalBounds().toFloat().reduced (16.0f, 0.0f).withTrimmedTop (30.0f).withTrimmedBottom (26.0f);
    const auto accent = ColourPalette::forMode ((int) settings.mode);
    g.fillAll (ColourPalette::background());

    // ---- Grid ----
    const float span = getSpan();
    g.setFont (pfs::Fonts::getMono (9.5f));
    const float step = span <= 0.5f ? 0.1f : span <= 1.0f ? 0.2f : span <= 3.0f ? 0.5f : span <= 5.0f ? 1.0f : span <= 12.0f ? 2.0f : span <= 20.0f ? 4.0f : span <= 40.0f ? 10.0f : 20.0f;
    for (float t = 0.0f; t <= span * 1.001f; t += step)
    {
        const float x = timeToX (t);
        g.setColour (ColourPalette::gridLineStrong());
        g.drawVerticalLine ((int) x, plot.getY(), plot.getBottom());
        g.setColour (ColourPalette::axisText());
        const auto text = span <= 0.5f ? juce::String (juce::roundToInt (t * 1000.0f)) : pfs::ValueText::fixed (t, step < 1.0f ? 1 : 0) + "s";
        g.drawText (text, juce::Rectangle<float> (x - 22.0f, plot.getBottom() + 5.0f, 44.0f, 14.0f), juce::Justification::centred, false);
    }
    for (float db : { -20.0f, -40.0f })
    {
        g.setColour (ColourPalette::gridLineStrong());
        g.drawHorizontalLine ((int) dbToY (db), plot.getX(), plot.getRight());
    }

    // ---- The dry click ----
    g.setColour (ColourPalette::textBright().withAlpha (0.8f));
    g.fillRect (plot.getX() - 1.0f, plot.getY(), 2.0f, plot.getHeight());

    {
        juce::Graphics::ScopedSaveState state (g);
        g.reduceClipRegion (plot.expanded (0.0f, 1.0f).toNearestInt());
        if (settings.mode == ReverbMode::tape)
        {
            const float start = 0.001f * settings.preDelayMs, once = 0.001f * settings.tapeMs;
            const bool held = settings.freeze || settings.infinite;
            for (int turn = 0; turn < 200 && start + (float) turn * once < span; ++turn)
                for (int head = 3 - settings.tapeHeads; head < 4; ++head)
                {
                    const float t = start + ((float) turn + kTapeHeadPositions[settings.tapeSpacing][head]) * once;
                    const float db = held ? -3.0f : -3.0f - 60.0f * (float) turn * once / settings.decay;
                    if (db <= kBottomDb || t > span)
                        continue;
                    const float y = dbToY (db);
                    g.setColour (accent.withAlpha (head == 3 ? 0.95f : 0.55f));
                    g.fillRoundedRectangle (timeToX (t) - 1.5f, y, 3.0f, plot.getBottom() - y, 1.5f);
                }
        }
        else
        {
            const bool lines = isAvailable (low);
            const auto body = makeCurve (settings.decay, true);
            g.setGradientFill ({ accent.withAlpha (0.42f * (0.35f + 0.65f * ducking)), 0.0f, plot.getY(), accent.withAlpha (0.04f), 0.0f, plot.getBottom(), false });
            g.fillPath (body);
            if (lines)
            {
                const float dashes[] { 4.0f, 3.0f };
                for (auto [factor, colour] : { std::pair { settings.lowDecay, juce::Colour (0xffff9d5c) }, { settings.highDecay, juce::Colour (0xff7fd4ff) } })
                {
                    juce::Path dashed;
                    juce::PathStrokeType (1.2f).createDashedStroke (dashed, makeCurve (settings.decay * factor, false), dashes, 2);
                    g.setColour (colour.withAlpha (0.75f));
                    g.fillPath (dashed);
                }
            }
            g.setColour (accent);
            g.strokePath (makeCurve (settings.decay, false), juce::PathStrokeType (1.8f));
        }
    }

    // ---- Dots ----
    const juce::Colour colours[] { ColourPalette::textBright(), accent.brighter (0.2f), juce::Colour (0xffff9d5c), juce::Colour (0xff7fd4ff) };
    for (int i = 0; i < numHandles; ++i)
    {
        const auto handle = (Handle) i;
        if (! isAvailable (handle))
            continue;
        const auto position = getHandlePosition (handle);
        const float r = handle == hovered || handle == dragged ? 7.0f : 5.0f;
        g.setColour (ColourPalette::background());
        g.fillEllipse (juce::Rectangle<float> (2.0f * r + 3.0f, 2.0f * r + 3.0f).withCentre (position));
        g.setColour (colours[i]);
        g.fillEllipse (juce::Rectangle<float> (2.0f * r, 2.0f * r).withCentre (position));
    }

    // ---- Title, or the value under the mouse ----
    const auto title = getLocalBounds().toFloat().reduced (16.0f, 7.0f).removeFromTop (16.0f);
    const auto shown = dragged != none ? dragged : hovered;
    if (shown != none)
    {
        auto* parameter = getParameter (shown);
        g.setFont (pfs::Fonts::getBold (12.0f));
        g.setColour (colours[shown]);
        g.drawText (parameter->getName (30) + "  " + parameter->getCurrentValueAsText(), title, juce::Justification::centredLeft, false);
    }
    else
    {
        g.setFont (pfs::Fonts::getBody (11.0f));
        g.setColour (ColourPalette::textDim());
        g.drawText (settings.freeze ? "Tail is held" : settings.infinite ? "Tail builds up without end" : "Decay", title, juce::Justification::centredLeft, false);
        if (isAvailable (low))
        {
            auto legend = title;
            for (auto [text, colour] : { std::pair { "Highs", colours[high] }, { "Lows", colours[low] } })
            {
                g.setColour (colour.withAlpha (0.85f));
                g.drawText (text, legend.removeFromRight (44.0f), juce::Justification::centredRight, false);
            }
        }
    }
}
