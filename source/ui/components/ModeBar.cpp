/*
 * Advanced Reverb - Open-source reverb plugin
 * Copyright (C) 2026 Advanced Reverb contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "ModeBar.h"
#include "../../PluginProcessor.h"
#include "../LookAndFeel/ColourPalette.h"

namespace
{
    /** A small drawing for each type, in a box from 0 to 1. */
    juce::Path makeIcon (int mode)
    {
        juce::Path p;
        auto line = [&p] (std::initializer_list<juce::Point<float>> points)
        {
            bool started = false;
            for (auto point : points)
            {
                started ? p.lineTo (point) : p.startNewSubPath (point);
                started = true;
            }
        };
        auto wave = [&p] (float y, float height, float turns, auto envelope)
        {
            for (int i = 0; i <= 60; ++i)
            {
                const float x = (float) i / 60.0f;
                const juce::Point<float> point { x, y - height * envelope (x) * std::sin (x * turns * juce::MathConstants<float>::twoPi) };
                i == 0 ? p.startNewSubPath (point) : p.lineTo (point);
            }
        };

        switch ((ReverbMode) mode)
        {
            case ReverbMode::room:      // the corner of a room
                p.addRectangle (0.12f, 0.12f, 0.76f, 0.76f);
                p.addRectangle (0.34f, 0.32f, 0.32f, 0.3f);
                line ({ { 0.12f, 0.12f }, { 0.34f, 0.32f } });
                line ({ { 0.88f, 0.12f }, { 0.66f, 0.32f } });
                line ({ { 0.12f, 0.88f }, { 0.34f, 0.62f } });
                line ({ { 0.88f, 0.88f }, { 0.66f, 0.62f } });
                break;
            case ReverbMode::chamber:   // an arch
                p.startNewSubPath (0.12f, 0.9f);
                p.lineTo (0.12f, 0.5f);
                p.cubicTo (0.12f, 0.0f, 0.88f, 0.0f, 0.88f, 0.5f);
                p.lineTo (0.88f, 0.9f);
                p.startNewSubPath (0.34f, 0.9f);
                p.lineTo (0.34f, 0.58f);
                p.cubicTo (0.34f, 0.3f, 0.66f, 0.3f, 0.66f, 0.58f);
                p.lineTo (0.66f, 0.9f);
                p.closeSubPath();
                break;
            case ReverbMode::hall:      // a gable with columns
                line ({ { 0.05f, 0.38f }, { 0.5f, 0.1f }, { 0.95f, 0.38f }, { 0.05f, 0.38f } });
                for (float x : { 0.18f, 0.39f, 0.61f, 0.82f })
                    line ({ { x, 0.42f }, { x, 0.82f } });
                line ({ { 0.05f, 0.88f }, { 0.95f, 0.88f } });
                break;
            case ReverbMode::plate:     // a hanging sheet
                p.addRectangle (0.1f, 0.28f, 0.8f, 0.56f);
                line ({ { 0.2f, 0.28f }, { 0.2f, 0.1f } });
                line ({ { 0.8f, 0.28f }, { 0.8f, 0.1f } });
                line ({ { 0.28f, 0.7f }, { 0.48f, 0.42f } });
                line ({ { 0.45f, 0.7f }, { 0.65f, 0.42f } });
                break;
            case ReverbMode::spring:
                for (int i = 0; i <= 90; ++i)
                {
                    const float t = (float) i / 90.0f, a = t * 5.0f * juce::MathConstants<float>::twoPi;
                    const juce::Point<float> point { 0.08f + 0.74f * t + 0.08f * (1.0f - std::cos (a)), 0.5f + 0.3f * std::sin (a) };
                    i == 0 ? p.startNewSubPath (point) : p.lineTo (point);
                }
                break;
            case ReverbMode::shimmer:   // two stars
                for (auto star : { juce::Point<float> { 0.4f, 0.58f }, { 0.78f, 0.25f } })
                {
                    const float r = star.x < 0.5f ? 0.34f : 0.18f;
                    p.startNewSubPath (star.x, star.y - r);
                    p.quadraticTo (star, { star.x + r, star.y });
                    p.quadraticTo (star, { star.x, star.y + r });
                    p.quadraticTo (star, { star.x - r, star.y });
                    p.quadraticTo (star, { star.x, star.y - r });
                    p.closeSubPath();
                }
                break;
            case ReverbMode::bloom:     // petals
                for (int i = 0; i < 6; ++i)
                {
                    juce::Path petal;
                    petal.startNewSubPath (0.5f, 0.5f);
                    petal.cubicTo (0.3f, 0.3f, 0.38f, 0.06f, 0.5f, 0.06f);
                    petal.cubicTo (0.62f, 0.06f, 0.7f, 0.3f, 0.5f, 0.5f);
                    p.addPath (petal, juce::AffineTransform::rotation ((float) i * juce::MathConstants<float>::twoPi / 6.0f, 0.5f, 0.5f));
                }
                break;
            case ReverbMode::cloud:
                p.startNewSubPath (0.22f, 0.76f);
                p.cubicTo (-0.02f, 0.76f, 0.02f, 0.44f, 0.24f, 0.48f);
                p.cubicTo (0.24f, 0.14f, 0.64f, 0.12f, 0.68f, 0.4f);
                p.cubicTo (0.98f, 0.34f, 1.04f, 0.76f, 0.76f, 0.76f);
                p.closeSubPath();
                break;
            case ReverbMode::choir:     // three singing mouths
                p.addEllipse (0.36f, 0.2f, 0.28f, 0.42f);
                p.addEllipse (0.06f, 0.46f, 0.2f, 0.3f);
                p.addEllipse (0.74f, 0.46f, 0.2f, 0.3f);
                break;
            case ReverbMode::tape:      // two reels
                for (float x : { 0.27f, 0.73f })
                {
                    p.addEllipse (x - 0.21f, 0.2f, 0.42f, 0.42f);
                    p.addEllipse (x - 0.06f, 0.35f, 0.12f, 0.12f);
                }
                line ({ { 0.1f, 0.54f }, { 0.34f, 0.84f }, { 0.66f, 0.84f }, { 0.9f, 0.54f } });
                break;
            case ReverbMode::nonlinear: // rises, then nothing
                for (int i = 0; i < 6; ++i)
                {
                    const float x = 0.08f + 0.13f * (float) i, h = 0.12f + 0.022f * (float) (i * i);
                    line ({ { x, 0.85f }, { x, 0.85f - h } });
                }
                line ({ { 0.8f, 0.12f }, { 0.8f, 0.85f }, { 0.96f, 0.85f } });
                break;
            case ReverbMode::swell:     // a wave that grows
                wave (0.5f, 0.38f, 4.0f, [] (float x) { return x * x; });
                break;
        }
        return p;
    }
}

ModeBar::Tile::Tile (int modeIndex)
    : juce::Button (ParameterTable::getModeNames()[modeIndex]), mode (modeIndex)
{
    setComponentID ("mode." + getName().toLowerCase());
    setTitle (getName());
}

void ModeBar::Tile::paintButton (juce::Graphics& g, bool over, bool down)
{
    const auto bounds = getLocalBounds().toFloat().reduced (2.0f);
    const auto accent = ColourPalette::forMode (mode);
    const bool on = getToggleState();
    if (on)
    {
        g.setGradientFill ({ accent.withAlpha (0.3f), bounds.getCentreX(), bounds.getY(), accent.withAlpha (0.06f), bounds.getCentreX(), bounds.getBottom(), false });
        g.fillRoundedRectangle (bounds, 6.0f);
        g.setColour (accent.withAlpha (0.9f));
        g.drawRoundedRectangle (bounds.reduced (0.5f), 6.0f, 1.2f);
    }
    else if (over || down)
    {
        g.setColour (juce::Colours::white.withAlpha (down ? 0.1f : 0.06f));
        g.fillRoundedRectangle (bounds, 6.0f);
    }

    auto area = bounds.reduced (2.0f, 5.0f);
    const auto text = area.removeFromBottom (16.0f);
    const auto icon = area.withSizeKeepingCentre (30.0f, 28.0f);
    g.setColour (on ? accent.brighter (0.25f) : accent.withAlpha (over ? 0.95f : 0.65f));
    auto path = makeIcon (mode);
    path.applyTransform (juce::AffineTransform::scale (icon.getWidth(), icon.getHeight()).translated (icon.getX(), icon.getY()));
    g.strokePath (path, juce::PathStrokeType (1.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    g.setColour (on ? ColourPalette::textBright() : ColourPalette::textDim());
    g.setFont (pfs::Fonts::getBody (11.0f));
    g.drawText (getName(), text, juce::Justification::centred, false);
}

ModeBar::ModeBar (AdvancedReverbProcessor& p)
    : attachment (*p.getAPVTS().getParameter (ParamIDs::kMode), [this] (float value)
      {
          for (size_t i = 0; i < tiles.size(); ++i)
              tiles[i]->setToggleState ((int) i == juce::roundToInt (value), juce::dontSendNotification);
      })
{
    for (int i = 0; i < kNumModes; ++i)
    {
        auto tile = std::make_unique<Tile> (i);
        tile->onClick = [this, i] { attachment.setValueAsCompleteGesture ((float) i); };
        addAndMakeVisible (*tile);
        tiles.push_back (std::move (tile));
    }
    attachment.sendInitialUpdate();
}

void ModeBar::paint (juce::Graphics& g)
{
    g.fillAll (ColourPalette::presetBar());
}

void ModeBar::resized()
{
    const auto area = getLocalBounds().reduced (6, 2);
    for (int i = 0; i < kNumModes; ++i)
    {
        const int from = area.getWidth() * i / kNumModes, to = area.getWidth() * (i + 1) / kNumModes;
        tiles[(size_t) i]->setBounds (area.getX() + from, area.getY(), to - from, area.getHeight());
    }
}
