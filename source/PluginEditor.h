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

#include "PluginProcessor.h"
#include "ui/components/ModeBar.h"
#include "ui/components/TailDisplay.h"
#include "ui/components/DecayGraph.h"
#include "ui/components/ControlPanel.h"
#include "ui/components/HeaderToolbar.h"
#include "ui/components/PresetBrowserPanel.h"
#include "ui/help/HelpOverlay.h"
#include "ui/LookAndFeel/AdvancedReverbLookAndFeel.h"
#include <juce_gui_extra/juce_gui_extra.h>
#include <juce_opengl/juce_opengl.h>

class AdvancedReverbEditor : public pfs::ScaledEditor,
                                 public pfs::PresetDropTarget
{
public:
    explicit AdvancedReverbEditor (AdvancedReverbProcessor&);
    ~AdvancedReverbEditor() override;

    bool keyPressed (const juce::KeyPress& key) override;

    // Compact: the controls only
    void setCompact (bool shouldBeCompact);
    bool isCompact() const { return compact; }
    ControlPanel& getControls() { return controls; }

private:
    void paintContent (juce::Graphics&) override;
    void layoutContent() override;
    void sizePicked (int width, int height) override;
    void showViewMenu (juce::Component& button);
    void updateSizeLimits();
    int getCompactHeight() const;

    AdvancedReverbProcessor& processor;
    AdvancedReverbLookAndFeel lookAndFeel;

    HeaderToolbar headerToolbar;
    ModeBar modeBar;
    TailDisplay tailDisplay;
    DecayGraph decayGraph;
    ControlPanel controls;
    PresetBrowserPanel presetBrowser;
    HelpOverlay helpOverlay;

    bool compact = false;
    juce::ParameterAttachment compactAttachment;
    int fullHeight = 0;             // to go back to from compact mode

    static constexpr int kHeaderHeight = 36;
    static constexpr int kModeBarHeight = 66;
    static constexpr int kMinWidth = 940, kMaxWidth = 1800, kMinHeight = 520, kMaxHeight = 1350;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AdvancedReverbEditor)
};
