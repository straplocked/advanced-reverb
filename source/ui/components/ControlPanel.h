/*
 * Advanced Reverb - Open-source reverb plugin
 * Copyright (C) 2026 Advanced Reverb contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "Knob.h"
#include "../../dsp/ReverbTypes.h"
#include "../../parameters/ParameterTable.h"
#include <map>

class AdvancedReverbProcessor;

/** All controls. The frame in the middle of the top row belongs to the reverb type in use. */
class ControlPanel : public juce::Component
{
public:
    explicit ControlPanel (AdvancedReverbProcessor&);

    void paint (juce::Graphics&) override;
    void resized() override;

    static constexpr int kHeight = 268;

private:
    using APVTS = juce::AudioProcessorValueTreeState;

    /** A menu with its name above. */
    struct Menu : juce::Component
    {
        void resized() override;
        juce::Label title;
        juce::ComboBox box;
        std::unique_ptr<APVTS::ComboBoxAttachment> attachment;
    };
    struct Section
    {
        juce::String title;
        juce::Rectangle<int> area;
        bool accent = false;
    };
    /** The padlock next to the mix knob. */
    struct LockButton : juce::Button
    {
        LockButton() : juce::Button ("Keep mix") {}
        void paintButton (juce::Graphics&, bool, bool) override;
    };

    LabelledKnob& addKnob (const char* parameterID, const juce::String& title);
    Menu& addMenu (const char* parameterID, const juce::String& title);
    void addSwitch (juce::TextButton&, const char* parameterID, juce::Colour);
    void placeKnobs (juce::Rectangle<int>, std::initializer_list<const char*> ids);
    juce::Component& get (const char* parameterID) { return *controls.at (parameterID); }
    void showMode (int mode);
    void followSync (const char* syncID, const char* knobID);

    AdvancedReverbProcessor& processor;
    std::map<juce::String, std::unique_ptr<juce::Component>> controls;
    std::vector<std::unique_ptr<APVTS::ButtonAttachment>> buttonAttachments;
    std::vector<std::unique_ptr<juce::ParameterAttachment>> syncAttachments;
    juce::TextButton freezeButton { "Freeze" }, infiniteButton { "Infinite" }, reverseButton { "Reverse" }, swellDryButton { "Dry too" };
    LockButton mixLock;

    std::vector<Section> sections;
    int mode = -1;
    juce::ParameterAttachment modeAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ControlPanel)
};
