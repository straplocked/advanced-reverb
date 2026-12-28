/*
 * Advanced Reverb - Open-source reverb plugin
 * Copyright (C) 2026 Advanced Reverb contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include <pfs_test/Presets.h>
#include <juce_core/juce_core.h>
#include <juce_events/juce_events.h>

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI juceInit;
    const pfs::test::TemporaryPresetFolder presets;

    juce::UnitTestRunner runner;
    runner.setAssertOnFailure (false);

    if (argc > 1)       // the start of a name, to run a part
    {
        juce::Array<juce::UnitTest*> chosen;
        for (auto* test : juce::UnitTest::getAllTests())
            if (test->getCategory() == "AdvancedReverb" && test->getName().startsWithIgnoreCase (argv[1]))
                chosen.add (test);
        runner.runTests (chosen);
    }
    else
        runner.runTestsInCategory ("AdvancedReverb");

    int failures = 0;
    for (int i = 0; i < runner.getNumResults(); ++i)
        failures += runner.getResult (i)->failures;

    std::printf ("\n%d test group(s), %d failure(s)\n", runner.getNumResults(), failures);
    return failures > 0 ? 1 : 0;
}
