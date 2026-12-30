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

#include <pfs_core/pfs_core.h>
#include <juce_graphics/juce_graphics.h>

namespace ColourPalette
{
    // Background / Grid
    inline juce::Colour background()       { return juce::Colour (0xff040408); }
    inline juce::Colour gridLine()          { return juce::Colour (0xff141420); }
    inline juce::Colour gridLineStrong()    { return juce::Colour (0xff1e1e2c); }
    inline juce::Colour axisText()          { return juce::Colour (0xff7f8f7f); }

    // Accents
    inline juce::Colour gainReduction()     { return juce::Colour (0xffff4444); }
    inline juce::Colour accent()            { return juce::Colour (0xff6f9fe8); }
    inline juce::Colour meterRed()          { return juce::Colour (0xffff5252); }

    /** Every reverb type has its own colour; the controls and the display take it on. */
    inline juce::Colour forMode (int mode)
    {
        static const juce::uint32 colours[] { 0xffe8b04a, 0xffe07b4f, 0xff5aa9ff, 0xffb9c4d6, 0xff6fd66b, 0xffc58bff,
                                              0xffff7fb0, 0xff6fd8e8, 0xffffd9a0, 0xffd98a5b, 0xffff5d5d, 0xff4fd8b0 };
        return juce::Colour (colours[(size_t) juce::jlimit (0, 11, mode)]);
    }

    // UI Elements
    inline juce::Colour controlBar()       { return juce::Colour (0xff040408); }
    inline juce::Colour presetBar()        { return juce::Colour (0xff080810); }
    inline juce::Colour knobBackground()   { return juce::Colour (0xff141422); }
    inline juce::Colour knobForeground()   { return juce::Colour (0xffbbbbcc); }
    inline juce::Colour textBright()       { return juce::Colour (0xffe8e8e8); }
    inline juce::Colour textDim()          { return juce::Colour (0xff8a9a8a); }

    // Panel gradients
    inline juce::Colour panelTop()         { return juce::Colour (0xff0a0a14); }
    inline juce::Colour panelBottom()      { return juce::Colour (0xff030306); }

    // Bevels
    inline juce::Colour bevelLight()       { return juce::Colour (0x14ffffff); }
    inline juce::Colour bevelDark()        { return juce::Colour (0x38000000); }

    // Knob metallic
    inline juce::Colour knobEdge()         { return juce::Colour (0xff1e1e34); }
    inline juce::Colour knobShadow()       { return juce::Colour (0x40020204); }
    inline juce::Colour knobIndicator()    { return juce::Colour (0xff8fb8ff); }

    /** Colours for the shared window with the plugins of all tracks. */
    inline pfs::ClashColours clashColours()
    {
        return { panelTop(), knobBackground(), gridLineStrong(), textBright(), textDim(), accent() };
    }
}
