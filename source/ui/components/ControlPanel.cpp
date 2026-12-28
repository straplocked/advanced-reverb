/*
 * Advanced Reverb - Open-source reverb plugin
 * Copyright (C) 2026 Advanced Reverb contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "ControlPanel.h"
#include "../../PluginProcessor.h"
#include "../LookAndFeel/ColourPalette.h"

namespace
{
    using namespace ParamIDs;

    /** The controls in the frame of each type. */
    std::vector<const char*> controlsFor (int mode)
    {
        switch ((ReverbMode) mode)
        {
            case ReverbMode::room:
            case ReverbMode::chamber:   return { kDistance, kWalls };
            case ReverbMode::hall:      return { kDistance, kWalls, kHallType };
            case ReverbMode::plate:     return { kPlateMetal, kPlateType };
            case ReverbMode::spring:    return { kSpringDwell, kSpringTension, kSpringCount };
            case ReverbMode::shimmer:   return { kShimmerAmount, kShimmerPitch1, kShimmerPitch2, kShimmerBalance, kShimmerSource };
            case ReverbMode::bloom:     return { kBloomTime, kBloomHarmonics };
            case ReverbMode::cloud:     return { kCloudHaze, kCloudEnsemble };
            case ReverbMode::choir:     return { kChoirVowel, kChoirIntensity, kChoirMotion, kChoirRegister };
            case ReverbMode::tape:      return { kTapeTime, kTapeSync, kTapeHeads, kTapeSpacing };
            case ReverbMode::nonlinear: return { kNonlinearRepeats, kNonlinearShape };
            case ReverbMode::swell:     return { kSwellRise };
        }
        return {};
    }

    const ParameterTable::Float& specFor (const juce::String& id)
    {
        for (const auto& f : ParameterTable::floats())
            if (id == f.id)
                return f;
        jassertfalse;
        return ParameterTable::floats().front();
    }

    juce::String vowelText (double v)
    {
        const char* const names[] { "Ooh", "Oh", "Ah", "Eh", "Ee" };
        const double position = v / 25.0;
        const int index = juce::jlimit (0, 4, juce::roundToInt (position));
        if (std::abs (position - index) < 0.2)
            return names[index];
        const int below = juce::jlimit (0, 3, (int) position);
        return juce::String (names[below]) + "-" + juce::String (names[below + 1]).toLowerCase();
    }
}

void ControlPanel::Menu::resized()
{
    auto area = getLocalBounds();
    title.setBounds (area.removeFromTop (14));
    box.setBounds (area.withSizeKeepingCentre (juce::jmin (96, area.getWidth() - 4), 24));
}

void ControlPanel::LockButton::paintButton (juce::Graphics& g, bool over, bool)
{
    const auto area = getLocalBounds().toFloat().withSizeKeepingCentre (9.0f, 11.0f);
    g.setColour (getToggleState() ? ColourPalette::textBright() : ColourPalette::textDim().withAlpha (over ? 0.9f : 0.5f));
    g.fillRoundedRectangle (area.withTrimmedTop (5.0f), 1.5f);
    juce::Path shackle;
    shackle.addCentredArc (area.getCentreX() + (getToggleState() ? 0.0f : 2.5f), area.getY() + 4.5f, 2.8f, 3.5f, 0.0f,
                           -juce::MathConstants<float>::halfPi, juce::MathConstants<float>::halfPi, true);
    g.strokePath (shackle, juce::PathStrokeType (1.4f));
}

ControlPanel::ControlPanel (AdvancedReverbProcessor& p)
    : processor (p),
      modeAttachment (*p.getAPVTS().getParameter (kMode), [this] (float value) { showMode (juce::roundToInt (value)); })
{
    addKnob (kDecay, "Decay");
    addKnob (kPreDelay, "Pre-delay");
    addKnob (kSize, "Size");
    addKnob (kDiffusion, "Diffusion");
    addKnob (kLowDecay, "Low decay");
    addKnob (kHighDecay, "High decay");
    addKnob (kLowCut, "Low cut");
    addKnob (kHighCut, "High cut");
    addKnob (kTone, "Tone");
    addKnob (kWidth, "Width");
    addKnob (kModDepth, "Depth");
    addKnob (kModRate, "Rate");
    addKnob (kDrive, "Drive");
    addKnob (kDuck, "Duck");
    addKnob (kDuckRelease, "Release");
    addKnob (kMix, "Mix");
    addKnob (kOutputGain, "Output");
    addKnob (kReverseTime, "Length");

    addKnob (kDistance, "Distance");
    addKnob (kPlateMetal, "Metal");
    addKnob (kSpringDwell, "Dwell");
    addKnob (kSpringTension, "Tension");
    addKnob (kShimmerAmount, "Amount");
    addKnob (kShimmerPitch1, "Pitch 1");
    addKnob (kShimmerPitch2, "Pitch 2");
    addKnob (kShimmerBalance, "1 / 2");
    addKnob (kBloomTime, "Bloom");
    addKnob (kBloomHarmonics, "Harmonics");
    addKnob (kCloudHaze, "Haze");
    addKnob (kCloudEnsemble, "Ensemble");
    addKnob (kChoirVowel, "Vowel");
    addKnob (kChoirIntensity, "Intensity");
    addKnob (kChoirMotion, "Motion");
    addKnob (kTapeTime, "Time");
    addKnob (kNonlinearRepeats, "Repeats");
    addKnob (kSwellRise, "Rise");

    addMenu (kPreDelaySync, {});
    addMenu (kReverseSync, {});
    addMenu (kDrivePlace, {});
    addMenu (kWalls, "Walls");
    addMenu (kHallType, "Hall");
    addMenu (kPlateType, "Plate");
    addMenu (kSpringCount, "Springs");
    addMenu (kShimmerSource, "Source");
    addMenu (kChoirRegister, "Register");
    addMenu (kTapeSync, "Sync");
    addMenu (kTapeHeads, "Heads");
    addMenu (kTapeSpacing, "Spacing");
    addMenu (kNonlinearShape, "Shape");

    const auto ice = juce::Colour (0xff7fd4ff);
    addSwitch (freezeButton, kFreeze, ice);
    addSwitch (infiniteButton, kInfinite, ice);
    addSwitch (reverseButton, kReverse, juce::Colour (0xffc58bff));
    addSwitch (swellDryButton, kSwellDry, ColourPalette::forMode ((int) ReverbMode::swell));

    mixLock.setComponentID ("control.mix_lock");
    mixLock.setClickingTogglesState (true);
    mixLock.setToggleState (processor.getPresetManager().isMixLocked(), juce::dontSendNotification);
    mixLock.onClick = [this] { processor.getPresetManager().setMixLocked (mixLock.getToggleState()); };
    addAndMakeVisible (mixLock);

    followSync (kPreDelaySync, kPreDelay);
    followSync (kTapeSync, kTapeTime);
    followSync (kReverseSync, kReverseTime);
    modeAttachment.sendInitialUpdate();
}

LabelledKnob& ControlPanel::addKnob (const char* parameterID, const juce::String& title)
{
    const auto unit = specFor (parameterID).unit;
    const bool vowel = juce::String (parameterID) == kChoirVowel;
    auto knob = std::make_unique<LabelledKnob> (title, [unit, vowel] (double v)
    {
        return vowel ? vowelText (v) : ParameterTable::toText (unit, (float) v);
    });
    knob->attach (processor.getAPVTS(), parameterID, processor.getMIDILearnManager(), "control." + juce::String (parameterID));
    addAndMakeVisible (*knob);
    auto& result = *knob;
    controls[parameterID] = std::move (knob);
    return result;
}

ControlPanel::Menu& ControlPanel::addMenu (const char* parameterID, const juce::String& title)
{
    auto menu = std::make_unique<Menu>();
    for (const auto& c : ParameterTable::choices())
        if (juce::String (c.id) == parameterID)
            menu->box.addItemList (c.items, 1);
    menu->box.setJustificationType (juce::Justification::centred);
    menu->box.setComponentID ("control." + juce::String (parameterID));
    menu->title.setText (title, juce::dontSendNotification);
    menu->title.setJustificationType (juce::Justification::centred);
    menu->title.setFont (pfs::Fonts::getBody (10.0f));
    menu->title.setColour (juce::Label::textColourId, ColourPalette::textDim());
    if (title.isEmpty())        // goes below a knob, at its own size
        addAndMakeVisible (menu->box);
    else
    {
        menu->addAndMakeVisible (menu->title);
        menu->addAndMakeVisible (menu->box);
        addAndMakeVisible (*menu);
    }
    menu->attachment = std::make_unique<APVTS::ComboBoxAttachment> (processor.getAPVTS(), parameterID, menu->box);
    auto& result = *menu;
    controls[parameterID] = std::move (menu);
    return result;
}

void ControlPanel::addSwitch (juce::TextButton& button, const char* parameterID, juce::Colour colour)
{
    button.setClickingTogglesState (true);
    button.setColour (juce::TextButton::textColourOffId, ColourPalette::textDim());
    button.setColour (juce::TextButton::buttonOnColourId, colour.withAlpha (0.45f));
    button.setColour (juce::TextButton::textColourOnId, ColourPalette::textBright());
    button.setComponentID ("control." + juce::String (parameterID));
    addAndMakeVisible (button);
    buttonAttachments.push_back (std::make_unique<APVTS::ButtonAttachment> (processor.getAPVTS(), parameterID, button));
}

void ControlPanel::followSync (const char* syncID, const char* knobID)
{
    // With a note length chosen, the knob has no say
    syncAttachments.push_back (std::make_unique<juce::ParameterAttachment> (*processor.getAPVTS().getParameter (syncID), [this, knobID] (float value)
    {
        get (knobID).setAlpha (value >= 0.5f ? 0.35f : 1.0f);
    }));
    syncAttachments.back()->sendInitialUpdate();
}

void ControlPanel::showMode (int newMode)
{
    if (mode == newMode)
        return;
    mode = newMode;
    for (int m = 0; m < kNumModes; ++m)
        for (const auto* id : controlsFor (m))
            get (id).setVisible (false);
    for (const auto* id : controlsFor (mode))
    {
        get (id).setVisible (true);
        if (auto* labelled = dynamic_cast<LabelledKnob*> (&get (id)))
            labelled->knob.setColour (juce::Slider::rotarySliderFillColourId, ColourPalette::forMode (mode));
    }
    swellDryButton.setVisible (mode == (int) ReverbMode::swell);
    resized();
    repaint();
}

void ControlPanel::placeKnobs (juce::Rectangle<int> area, std::initializer_list<const char*> ids)
{
    const int count = (int) ids.size();
    int i = 0;
    for (const auto* id : ids)
    {
        const int from = area.getWidth() * i / count, to = area.getWidth() * (i + 1) / count;
        get (id).setBounds (area.getX() + from, area.getY(), to - from, area.getHeight());
        ++i;
    }
}

void ControlPanel::resized()
{
    if (controls.empty())
        return;
    sections.clear();
    constexpr int kTitle = 18, kGap = 6, kKnobHeight = 82, kMenu = 20;
    auto bounds = getLocalBounds().reduced (8, 6);
    auto section = [&] (juce::Rectangle<int> area, const juce::String& title, bool accent = false)
    {
        sections.push_back ({ title, area, accent });
        return area.withTrimmedTop (kTitle).reduced (4, 0);
    };
    auto menuBelow = [&] (const char* menuID, const char* knobID)
    {
        const auto knob = get (knobID).getBounds();
        static_cast<Menu&> (get (menuID)).box.setBounds (juce::Rectangle<int> (juce::jmin (66, knob.getWidth()), kMenu)
                                                             .withCentre ({ knob.getCentreX(), knob.getBottom() + kMenu / 2 + 2 }));
    };

    // ---- Top: the space, the type, the tail ----
    auto top = bounds.removeFromTop (126);
    bounds.removeFromTop (kGap);
    const int unit = top.getWidth() / 14;
    {
        auto area = section (top.removeFromLeft (unit * 9 / 2), "SPACE").withHeight (kKnobHeight);
        get (kDecay).setBounds (area.removeFromLeft (area.getWidth() * 3 / 10).withHeight (kKnobHeight + 16));
        placeKnobs (area, { kPreDelay, kSize, kDiffusion });
        menuBelow (kPreDelaySync, kPreDelay);
        top.removeFromLeft (kGap);
    }
    {
        auto area = section (top.removeFromRight (unit * 17 / 4), "TAIL");
        auto buttons = area.removeFromLeft (area.getWidth() * 58 / 100).reduced (4, 2);
        auto row = buttons.removeFromTop (56);
        freezeButton.setBounds (row.removeFromTop (26));
        row.removeFromTop (4);
        infiniteButton.setBounds (row);
        buttons.removeFromTop (8);
        reverseButton.setBounds (buttons.removeFromTop (26));
        placeKnobs (area.withHeight (kKnobHeight), { kReverseTime });
        menuBelow (kReverseSync, kReverseTime);
        top.removeFromRight (kGap);
    }
    {
        auto area = section (top, ParameterTable::getModeNames()[juce::jmax (0, mode)].toUpperCase(), true);
        const auto ids = controlsFor (mode);
        const bool isSwell = mode == (int) ReverbMode::swell;
        auto isMenu = [this] (const char* id) { return dynamic_cast<Menu*> (&get (id)) != nullptr; };
        int numMenus = isSwell ? 1 : 0;
        for (const auto* id : ids)
            numMenus += isMenu (id) ? 1 : 0;
        const int numKnobs = (int) ids.size() - (isSwell ? 0 : numMenus);
        const int menuWidth = juce::jmin (100, area.getWidth() * 5 / (4 * numKnobs + 5 * numMenus));     // names need more room than knobs
        const int knobWidth = juce::jmin (100, (area.getWidth() - numMenus * menuWidth) / juce::jmax (1, numKnobs));
        area = area.withSizeKeepingCentre (knobWidth * numKnobs + menuWidth * numMenus, kKnobHeight + 6);
        for (const auto* id : ids)
            get (id).setBounds (isMenu (id) ? area.removeFromLeft (menuWidth).withTrimmedBottom (20) : area.removeFromLeft (knobWidth));
        if (isSwell)
            swellDryButton.setBounds (area.removeFromLeft (menuWidth).withSizeKeepingCentre (76, 24));
    }

    // ---- Bottom: the sound ----
    struct Group { const char* title; std::vector<const char*> ids; };
    const Group groups[] { { "DAMPING", { kLowDecay, kHighDecay } }, { "TONE", { kLowCut, kHighCut, kTone, kWidth } },
                           { "MOTION", { kModDepth, kModRate } }, { "DRIVE", { kDrive } }, { "DUCKING", { kDuck, kDuckRelease } },
                           { "OUTPUT", { kMix, kOutputGain } } };
    const int width = (bounds.getWidth() - kGap * 5) / 13;
    int spare = bounds.getWidth() - kGap * 5 - width * 13;
    for (const auto& group : groups)
    {
        const int extra = juce::String (group.title) == "TONE" ? spare : 0;
        auto area = section (bounds.removeFromLeft (width * (int) group.ids.size() + extra), group.title).withHeight (kKnobHeight);
        bounds.removeFromLeft (kGap);
        const int each = area.getWidth() / (int) group.ids.size();
        for (const auto* id : group.ids)
            get (id).setBounds (area.removeFromLeft (each));
    }
    menuBelow (kDrivePlace, kDrive);
    const auto mix = get (kMix).getBounds();
    mixLock.setBounds (mix.getRight() - 14, mix.getY(), 16, 16);
}

void ControlPanel::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    g.setGradientFill ({ ColourPalette::panelTop(), 0.0f, 0.0f, ColourPalette::panelBottom(), 0.0f, bounds.getBottom(), false });
    g.fillAll();
    g.setColour (ColourPalette::bevelLight());
    g.fillRect (bounds.withHeight (1.0f));

    const auto accent = ColourPalette::forMode (juce::jmax (0, mode));
    for (const auto& s : sections)
    {
        const auto area = s.area.toFloat().reduced (0.5f);
        g.setColour (s.accent ? accent.withAlpha (0.07f) : juce::Colours::white.withAlpha (0.018f));
        g.fillRoundedRectangle (area, 6.0f);
        g.setColour (s.accent ? accent.withAlpha (0.55f) : ColourPalette::gridLineStrong());
        g.drawRoundedRectangle (area, 6.0f, 1.0f);
        g.setColour (s.accent ? accent.brighter (0.2f) : ColourPalette::textDim());
        g.setFont (pfs::Fonts::getBold (10.0f));
        g.drawText (s.title, s.area.withHeight (18).reduced (9, 0).translated (0, 2), juce::Justification::centredLeft, false);
    }
}
