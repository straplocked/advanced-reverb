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

#include "HeaderToolbar.h"
#include "../../PluginProcessor.h"
#include "../../parameters/ParameterIDs.h"
#include "../../midi/MIDILearnManager.h"
#include <pfs_core/pfs_core.h>

HeaderToolbar::HeaderToolbar (AdvancedReverbProcessor& p)
    : processor (p),
      presetManager (p.getPresetManager())
{
    auto& apvts = processor.getAPVTS();

    auto setupIconButton = [this] (juce::TextButton& button, const juce::String& id)
    {
        button.setComponentID (id);
        button.setColour (juce::TextButton::buttonColourId, juce::Colours::transparentBlack);
        button.setColour (juce::TextButton::textColourOffId, ColourPalette::textDim());
        addAndMakeVisible (button);
    };

    // Preset navigation
    setupIconButton (prevButton, "header.prevPreset");
    prevButton.onClick = [this] { presetManager.previousPreset(); };

    setupIconButton (nextButton, "header.nextPreset");
    nextButton.onClick = [this] { presetManager.nextPreset(); };

    presetNameButton.setComponentID ("header.presetName");
    presetNameButton.setColour (juce::TextButton::buttonColourId, juce::Colours::transparentBlack);
    presetNameButton.setColour (juce::TextButton::textColourOffId, ColourPalette::textBright());
    presetNameButton.onClick = [this] { if (onPresetNameClicked) onPresetNameClicked(); };
    addAndMakeVisible (presetNameButton);

    setupIconButton (saveButton, "header.savePreset");
    saveButton.onClick = [this] { showSaveMenu(); };

    presetActions.onTitleChange ([this] (const juce::String& title) { presetNameButton.setButtonText (title); });

    // Undo / Redo
    setupIconButton (undoButton, "header.undo");
    undoButton.onClick = [this] { processor.getUndoManager().undo(); };

    setupIconButton (redoButton, "header.redo");
    redoButton.onClick = [this] { processor.getUndoManager().redo(); };

    // A/B comparison
    abButton.setComponentID ("header.abToggle");
    abButton.setColour (juce::TextButton::buttonColourId, juce::Colours::transparentBlack);
    abButton.setColour (juce::TextButton::textColourOffId, ColourPalette::textBright());
    abButton.onClick = [this]
    {
        processor.toggleAB();
        updateABText();
    };
    addAndMakeVisible (abButton);

    copyABButton.setComponentID ("header.copyAB");
    copyABButton.setColour (juce::TextButton::buttonColourId, juce::Colours::transparentBlack);
    copyABButton.setColour (juce::TextButton::textColourOffId, ColourPalette::textDim());
    copyABButton.onClick = [this] { processor.copyToOtherSlot(); };
    addAndMakeVisible (copyABButton);

    // MIDI Learn toggle
    midiLearnButton.setComponentID ("header.midiLearn");
    midiLearnButton.setClickingTogglesState (true);
    midiLearnButton.setColour (juce::TextButton::buttonColourId, juce::Colours::transparentBlack);
    midiLearnButton.setColour (juce::TextButton::textColourOffId, ColourPalette::textDim());
    midiLearnButton.setColour (juce::TextButton::buttonOnColourId, juce::Colour (0x40FF4444));
    midiLearnButton.onClick = [this]
    {
        auto& learnMgr = processor.getMIDILearnManager();
        if (midiLearnButton.getToggleState())
        {
            juce::PopupMenu menu;
            struct Entry { const char* id; const char* name; };
            static constexpr Entry entries[] = {
                { ParamIDs::kFreeze,    "Freeze" },
                { ParamIDs::kInfinite,  "Infinite" },
                { ParamIDs::kReverse,   "Reverse" },
                { ParamIDs::kMode,      "Type" },
                { ParamIDs::kDecay,     "Decay" },
                { ParamIDs::kPreDelay,  "Pre-delay" },
                { ParamIDs::kSize,      "Size" },
                { ParamIDs::kModDepth,  "Mod Depth" },
                { ParamIDs::kTone,      "Tone" },
                { ParamIDs::kDrive,     "Drive" },
                { ParamIDs::kDuck,      "Duck" },
                { ParamIDs::kMix,       "Mix" },
            };
            constexpr int count = (int) std::size (entries);
            for (int i = 0; i < count; ++i)
                menu.addItem (i + 1, entries[i].name);
            menu.addSeparator();
            menu.addItem (100, "Clear All Mappings");

            menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&midiLearnButton),
                [this, &learnMgr] (int result)
                {
                    if (result >= 1 && result <= count)
                        learnMgr.startLearning (entries[result - 1].id);
                    else if (result == 100)
                        learnMgr.clearAll();
                    else
                        midiLearnButton.setToggleState (false, juce::dontSendNotification);
                });
        }
        else
        {
            learnMgr.stopLearning();
        }
    };
    addAndMakeVisible (midiLearnButton);

    // Bypass and view
    auto setupToggle = [this] (juce::TextButton& button, const juce::String& id, juce::Colour onColour)
    {
        button.setComponentID (id);
        button.setClickingTogglesState (true);
        button.setColour (juce::TextButton::buttonColourId, juce::Colours::transparentBlack);
        button.setColour (juce::TextButton::textColourOffId, ColourPalette::textDim());
        button.setColour (juce::TextButton::buttonOnColourId, onColour.withAlpha (0.35f));
        button.setColour (juce::TextButton::textColourOnId, ColourPalette::textBright());
        addAndMakeVisible (button);
    };
    setupToggle (bypassButton, "header.bypass", ColourPalette::meterRed());
    bypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        apvts, ParamIDs::kBypass, bypassButton);
    setupIconButton (viewButton, "header.view");
    setupIconButton (allButton, "header.all");
    viewButton.onClick = [this] { if (onViewClicked) onViewClicked (viewButton); };

    updateABText();
}

void HeaderToolbar::updateABText()
{
    abButton.setButtonText (processor.isStateA() ? "A" : "B");
    copyABButton.setButtonText (processor.isStateA() ? "A>B" : "B>A");
}

void HeaderToolbar::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();

    juce::ColourGradient grad (ColourPalette::panelTop(), 0, bounds.getY(),
                               ColourPalette::panelBottom(), 0, bounds.getBottom(), false);
    g.setGradientFill (grad);
    g.fillRect (bounds);

    float bottomY = bounds.getBottom();
    g.setColour (ColourPalette::bevelLight());
    g.drawLine (0.0f, bottomY - 1.5f, bounds.getRight(), bottomY - 1.5f, 1.0f);
    g.setColour (ColourPalette::bevelDark());
    g.drawLine (0.0f, bottomY - 0.5f, bounds.getRight(), bottomY - 0.5f, 1.0f);

    // Title with drop shadow (matching EQ pattern)
    g.setFont (pfs::Fonts::getTitle (17.5f));
    g.setColour (juce::Colour (0x40000000));
    g.drawText ("ADVANCED REVERB", 13, 1, 250, getHeight(), juce::Justification::centredLeft, true);
    g.setColour (ColourPalette::textBright());
    g.drawText ("ADVANCED REVERB", 12, 0, 250, getHeight(), juce::Justification::centredLeft, true);
}

void HeaderToolbar::resized()
{
    auto bounds = getLocalBounds().reduced (8, 4);

    int btnH = 22;
    int iconW = 36;

    // === Left side: title gap, then undo/redo, then A/B ===
    bounds.removeFromLeft (205); // title space

    auto undoArea = bounds.removeFromLeft (iconW);
    undoButton.setBounds (undoArea.withHeight (btnH).withCentre (undoArea.getCentre()));

    auto redoArea = bounds.removeFromLeft (iconW);
    redoButton.setBounds (redoArea.withHeight (btnH).withCentre (redoArea.getCentre()));

    bounds.removeFromLeft (6);

    auto abArea = bounds.removeFromLeft (22);
    abButton.setBounds (abArea.withHeight (btnH).withCentre (abArea.getCentre()));
    bounds.removeFromLeft (2);

    auto copyABArea = bounds.removeFromLeft (30);
    copyABButton.setBounds (copyABArea.withHeight (btnH).withCentre (copyABArea.getCentre()));

    bounds.removeFromLeft (8);

    // === Right side: View, All, MIDI, Bypass ===
    auto viewArea = bounds.removeFromRight (40);
    viewButton.setBounds (viewArea.withHeight (btnH).withCentre (viewArea.getCentre()));
    bounds.removeFromRight (4);
    auto allArea = bounds.removeFromRight (28);
    allButton.setBounds (allArea.withHeight (btnH).withCentre (allArea.getCentre()));
    bounds.removeFromRight (4);
    auto midiArea = bounds.removeFromRight (36);
    midiLearnButton.setBounds (midiArea.withHeight (btnH).withCentre (midiArea.getCentre()));
    bounds.removeFromRight (4);

    auto bypassArea = bounds.removeFromRight (50);
    bypassButton.setBounds (bypassArea.withHeight (btnH).withCentre (bypassArea.getCentre()));
    bounds.removeFromRight (4);

    // === Center: preset navigation ===
    auto presetBounds = bounds;
    auto presetArea = presetBounds.withSizeKeepingCentre (
        juce::jmin (260, presetBounds.getWidth()), presetBounds.getHeight());

    auto prevBtnArea = presetArea.removeFromLeft (24);
    prevButton.setBounds (prevBtnArea.withHeight (btnH).withCentre (prevBtnArea.getCentre()));
    presetArea.removeFromLeft (4);

    auto saveBtnArea = presetArea.removeFromRight (38);
    saveButton.setBounds (saveBtnArea.withHeight (btnH).withCentre (saveBtnArea.getCentre()));
    presetArea.removeFromRight (4);

    auto nextBtnArea = presetArea.removeFromRight (24);
    nextButton.setBounds (nextBtnArea.withHeight (btnH).withCentre (nextBtnArea.getCentre()));
    presetArea.removeFromRight (4);

    presetNameButton.setBounds (presetArea.withHeight (btnH).withCentre (presetArea.getCentre()));
}

void HeaderToolbar::showSaveMenu()
{
    juce::PopupMenu menu;
    menu.setLookAndFeel (&getLookAndFeel());
    presetActions.addMenuItems (menu);
    menu.addSeparator();
    presetActions.addSettingsItems (menu);
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&saveButton).withDeletionCheck (*this));
}
