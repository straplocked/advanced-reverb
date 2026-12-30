/*
 * Advanced Reverb - Open-source reverb plugin
 * Copyright (C) 2026 Advanced Reverb contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 */

#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include "../../presets/PresetManager.h"
#include "../LookAndFeel/ColourPalette.h"

class AdvancedReverbProcessor;

class HeaderToolbar : public juce::Component
{
public:
    explicit HeaderToolbar (AdvancedReverbProcessor& processor);

    void paint (juce::Graphics& g) override;
    void resized() override;

    /** Opens the plugins of all tracks: see pfs::ScaledEditor::addAllPlugins(). */
    juce::TextButton& getAllButton() { return allButton; }

    std::function<void()> onPresetNameClicked;
    std::function<void (juce::Component&)> onViewClicked;

    void updateABText();

private:
    AdvancedReverbProcessor& processor;
    PresetManager& presetManager;
    pfs::PresetActions presetActions { presetManager, *this };

    // Preset controls (Unicode icon buttons)
    juce::TextButton prevButton { juce::String::charToString (0x25C0) };
    juce::TextButton nextButton { juce::String::charToString (0x25B6) };
    juce::TextButton presetNameButton { "Init" };
    juce::TextButton saveButton { juce::String::charToString (0x2913) };

    // Actions (Unicode icon buttons)
    juce::TextButton undoButton { juce::String::charToString (0x21A9) };
    juce::TextButton redoButton { juce::String::charToString (0x21AA) };

    // Text buttons
    juce::TextButton abButton { "A" };
    juce::TextButton copyABButton { "A>B" };
    juce::TextButton midiLearnButton { "MIDI" };
    juce::TextButton bypassButton { "Bypass" };
    juce::TextButton viewButton { "View" };
    juce::TextButton allButton { "All" };

    // APVTS attachments
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAttachment;

    void showSaveMenu();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HeaderToolbar)
};
