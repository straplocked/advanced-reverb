/*
 * Advanced Reverb - Open-source reverb plugin
 * Copyright (C) 2026 Advanced Reverb contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

// Runs the shared conformance tests (pfs-core/test) on this plugin.
#define PFS_TEST_IMPLEMENTATION 1
#include <pfs_test/pfs_test.h>
#include <pfs_test/Presets.h>
#include <pfs_test/TrackLink.h>
#include <pfs_test/AllPlugins.h>
#include "PluginProcessor.h"

namespace
{
    using juce::AudioProcessor;
    using pfs::test::setParam;

    pfs::test::Config makeConfig()
    {
        pfs::test::Config c;
        c.category = "AdvancedReverb";
        c.create = [] { return std::make_unique<AdvancedReverbProcessor>(); };

        c.neutral = { { "mix 0 %", [] (AudioProcessor& p) { setParam (p, ParamIDs::kMix, 0.0f); } } };

        auto type = [] (ReverbMode mode)
        {
            return [mode] (AudioProcessor& p)
            {
                setParam (p, ParamIDs::kMode, (float) (int) mode);
                setParam (p, ParamIDs::kDecay, 1.0f);
                setParam (p, ParamIDs::kMix, 25.0f);      // enough dry signal that the movement in the tail does not look like a fault
            };
        };
        const auto names = ParameterTable::getModeNames();
        for (int m = 0; m < kNumModes; ++m)
            c.busy.push_back ({ names[m], type ((ReverbMode) m) });
        c.silentAfter = 5.0;
        c.busy.push_back ({ "everything at once", [=] (AudioProcessor& p)
        {
            type (ReverbMode::shimmer) (p);
            setParam (p, ParamIDs::kPreDelay, 40.0f);
            setParam (p, ParamIDs::kDrive, 60.0f);
            setParam (p, ParamIDs::kDuck, 50.0f);
            setParam (p, ParamIDs::kReverse, 1.0f);
            setParam (p, ParamIDs::kReverseTime, 300.0f);
            setParam (p, ParamIDs::kLowCut, 200.0f);
            setParam (p, ParamIDs::kHighCut, 6000.0f);
            setParam (p, ParamIDs::kTone, 40.0f);
            setParam (p, ParamIDs::kWidth, 160.0f);
        } });

        c.sweepBase = [] (AudioProcessor& p) { setParam (p, ParamIDs::kMix, 100.0f); };
        pfs::test::addFactoryPresets<AdvancedReverbProcessor> (c);
        return c;
    }
}

static pfs::test::ConformanceTests conformanceTests (makeConfig());
static pfs::test::TrackLinkTests<AdvancedReverbProcessor> trackLinkTests ("AdvancedReverb");
static pfs::test::PresetTests<AdvancedReverbProcessor> presetTests ("AdvancedReverb", ParamIDs::kDecay);
static pfs::test::AllPluginsTests<AdvancedReverbProcessor> allPluginsTests ("AdvancedReverb");
