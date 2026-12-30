/*
 * Advanced Reverb - Open-source reverb plugin
 * Copyright (C) 2026 Advanced Reverb contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include <juce_core/juce_core.h>
#include <unordered_map>

namespace HelpText
{

inline juce::String getHelpText (const juce::String& componentID)
{
    static const std::unordered_map<std::string, const char*> database = {
        { "header.prevPreset", "Previous preset ([)." },
        { "header.nextPreset", "Next preset (]). What still rings from the old one fades out by itself." },
        { "header.presetName", "Current preset: click to browse factory and user presets." },
        { "header.savePreset", "Presets: save, rename, import and export, copy and paste settings, or choose what new instances start with. You can also drop preset files on the window." },
        { "header.undo", "Undo the last change (Cmd+Z)." },
        { "header.redo", "Redo it (Cmd+Shift+Z)." },
        { "header.abToggle", "A/B: switches between two independent settings." },
        { "header.copyAB", "Puts the settings you hear into the other A/B slot." },
        { "header.midiLearn", "MIDI learn: ties a hardware control to a parameter, for example Freeze to a foot switch. Quicker: right-click any knob." },
        { "header.bypass", "Bypass: only the untouched signal." },
        { "header.view", "View: mini view, window sizes, and bigger text and controls." },
        { "header.all", "All plugins: the Advanced plugins of every track in one window. Change, bypass and copy any of them from here." },
        { "all.track", "Track: click to keep it at the top." },
        { "all.card", "Plugin: drag or click a value to change it, double-click for its default. Click the name to select it, with Shift or Cmd for several: the same control then moves on all of them. Double-click the name for a large view. The arrow has presets, copy, paste and undo." },
        { "all.filter", "Filter: only shows the tracks with this in their name." },
        { "all.kind", "Type: only shows one kind of plugin." },
        { "all.size", "Size: larger cards with more controls, or more of them at once. Pinching does the same." },
        { "all.close", "Close: back to this plugin. Esc does the same." },

        { "mode.room", "Room: a real, small space with early reflections. For drums, guitars, and anything that sounds too dry." },
        { "mode.chamber", "Chamber: a dense, hard-walled echo chamber. Classic on vocals." },
        { "mode.hall", "Hall: a large space that starts slowly and stays smooth. Concert or arena." },
        { "mode.plate", "Plate: a vibrating steel sheet. Dense at once, bright, no room. Vocals and snares." },
        { "mode.spring", "Spring: the tank in a guitar amp, drip and boing included." },
        { "mode.shimmer", "Shimmer: every pass through the reverb goes up in pitch." },
        { "mode.bloom", "Bloom: the reverb opens slowly after the note." },
        { "mode.cloud", "Cloud: a huge haze without edges. For pads and ambient guitar." },
        { "mode.choir", "Choir: the tail sings a vowel." },
        { "mode.tape", "Tape: an echo with up to four heads that blurs into reverb. Turn Diffusion down for clean echoes." },
        { "mode.nonlinear", "Nonlinear: gated, reversed, swelling or pulsing. The Decay knob sets how long it lasts, up to 3 seconds." },
        { "mode.swell", "Swell: every note fades in, like with a volume pedal." },

        { "display.tail", "The tail: each ridge is the spectrum of the reverb at one moment, drifting away as it dies." },
        { "display.decay", "What one click turns into. Drag the dots for pre-delay, decay, and the decay of lows and highs. The wheel changes the decay, a double-click resets a dot." },

        { "control.decay", "Decay: how long until the tail has dropped by 60 dB." },
        { "control.pre_delay", "Pre-delay: a gap before the reverb starts. Keeps words and hits clear." },
        { "control.pre_delay_sync", "Pre-delay as a note length in the tempo of the song. Free: the knob decides." },
        { "control.size", "Size: how large the space is. Moving it bends the pitch of the tail." },
        { "control.diffusion", "Diffusion: low lets you hear single echoes, high is smooth." },
        { "control.low_decay", "Low decay: how long the lows ring compared with Decay. Below x 1 the tail cleans up." },
        { "control.high_decay", "High decay: how long the highs ring compared with Decay. Low values sound like carpets and curtains." },
        { "control.low_cut", "Low cut on the reverb. Keeps it out of the way of kick and bass." },
        { "control.high_cut", "High cut on the reverb." },
        { "control.tone", "Tone: tilts the whole reverb darker or brighter." },
        { "control.width", "Width: 0 % is mono, 100 % natural, above that wider than the speakers." },
        { "control.mod_depth", "Depth of the movement in the tail. Some makes it lush, a lot detunes it." },
        { "control.mod_rate", "Speed of that movement." },
        { "control.drive", "Drive: saturates the reverb, never the dry signal." },
        { "control.drive_place", "Input: drives what goes into the reverb, like a pushed preamp. Tail: crushes the tail itself." },
        { "control.duck", "Duck: turns the reverb down while you play and lets it come up in the gaps." },
        { "control.duck_release", "How fast the reverb comes back up." },
        { "control.mix", "Mix: up to 50 % the dry signal stays as it is, above that it fades out. Use 100 % on a return track." },
        { "control.mix_lock", "Lock: keeps the mix when you load presets. Good on return tracks." },
        { "control.output_gain", "Output level." },

        { "control.freeze", "Freeze: holds the tail for ever and lets nothing new in. Stays when you change the type. Play over it." },
        { "control.infinite", "Infinite: holds the tail and keeps adding what you play." },
        { "control.reverse", "Reverse: plays the tail backwards, piece by piece." },
        { "control.reverse_time", "How long the reversed pieces are." },
        { "control.reverse_sync", "The length of the pieces in the tempo of the song. Free: the knob decides." },

        { "control.distance", "Distance: near hears mostly the first reflections, far mostly the tail." },
        { "control.walls", "Walls: soft swallows highs, tile throws them back." },
        { "control.hall_type", "Concert is balanced, Arena is larger with more lows." },
        { "control.plate_metal", "Metal: how much the highs arrive before the lows, as in a real steel sheet." },
        { "control.plate_type", "Steel is balanced, Gold is bright and silky, Vintage is dark." },
        { "control.spring_dwell", "Dwell: how hard the springs are hit. High values clang and saturate." },
        { "control.spring_tension", "Tension: how strongly the springs chirp." },
        { "control.spring_count", "How many springs per side. One drips the most, three are the smoothest." },
        { "control.shimmer_amount", "How much of the reverb changes its pitch." },
        { "control.shimmer_pitch_1", "Pitch of the first voice, in semitones." },
        { "control.shimmer_pitch_2", "Pitch of the second voice, in semitones." },
        { "control.shimmer_balance", "Balance between the two voices. 0 % is only the first." },
        { "control.shimmer_source", "Input shifts once. Feedback shifts again with every pass and climbs. Both does both." },
        { "control.bloom_time", "How long the reverb takes to open." },
        { "control.bloom_harmonics", "Adds an octave and a fifth above, like a pad." },
        { "control.cloud_haze", "Haze: low has some shape, high has none." },
        { "control.cloud_ensemble", "Ensemble: detuned voices and a soft octave, like a string machine." },
        { "control.choir_vowel", "The vowel the tail sings, from ooh to ee." },
        { "control.choir_intensity", "From a hint of a voice to a full choir." },
        { "control.choir_motion", "How much the vowel wanders." },
        { "control.choir_register", "Who sings: bass, tenor, alto or soprano." },
        { "control.tape_time", "Time to the last head. Moving it bends the pitch, like a real machine." },
        { "control.tape_sync", "The time as a note length. Free: the knob decides." },
        { "control.tape_heads", "How many heads play." },
        { "control.tape_spacing", "Where the heads sit, and so the rhythm." },
        { "control.nonlinear_repeats", "Sends the burst round again." },
        { "control.nonlinear_shape", "How the loudness moves: gate, reverse, swoosh, ramp or pulse." },
        { "control.swell_rise", "How long each note takes to fade in." },
        { "control.swell_dry", "Fades in the dry signal too, so the pick attack disappears." },
    };
    const auto it = database.find (componentID.toStdString());
    return it != database.end() ? juce::String::fromUTF8 (it->second) : juce::String();
}

} // namespace HelpText
