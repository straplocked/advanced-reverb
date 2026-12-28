/*
 * Advanced Reverb - Open-source reverb plugin
 * Copyright (C) 2026 Advanced Reverb contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include <juce_audio_processors/juce_audio_processors.h>
#include "TestHelpers.h"
#include "PluginProcessor.h"
#include "parameters/ParameterIDs.h"

using namespace TestHelpers;

class ProcessorTests : public juce::UnitTest
{
public:
    ProcessorTests() : juce::UnitTest ("Processor", "AdvancedReverb") {}

    static void setParam (AdvancedReverbProcessor& p, const char* id, float plainValue)
    {
        auto* param = p.getAPVTS().getParameter (id);
        param->setValueNotifyingHost (param->convertTo0to1 (plainValue));
    }

    void runTest() override
    {
        beginTest ("State round-trip restores every parameter");
        {
            AdvancedReverbProcessor a;
            juce::Random rng (1234);
            for (auto* param : a.getParameters())
                param->setValueNotifyingHost (rng.nextFloat());

            juce::MemoryBlock state;
            a.getStateInformation (state);

            AdvancedReverbProcessor b;
            b.setStateInformation (state.getData(), (int) state.getSize());

            auto pa = a.getParameters();
            auto pb = b.getParameters();
            expectEquals (pa.size(), pb.size());
            for (int i = 0; i < pa.size(); ++i)
            {
                if (pa[i]->isDiscrete() || pa[i]->isBoolean())
                    expectEquals (pb[i]->getCurrentValueAsText(), pa[i]->getCurrentValueAsText(), pa[i]->getName (64));
                else
                    expectWithinAbsoluteError (pb[i]->getValue(), pa[i]->getValue(), 1e-6f, pa[i]->getName (64));
            }
        }

        beginTest ("Garbage state is ignored");
        {
            AdvancedReverbProcessor p;
            const char junk[] = "not a valid state blob";
            p.setStateInformation (junk, (int) sizeof (junk));
            p.setStateInformation (nullptr, 0);
            expect (true);
        }

        beginTest ("Bus layouts: mono, stereo and mono to stereo");
        {
            AdvancedReverbProcessor p;
            using Set = juce::AudioChannelSet;
            auto supported = [&p] (Set in, Set out)
            {
                juce::AudioProcessor::BusesLayout l;
                l.inputBuses.add (in);
                l.outputBuses.add (out);
                return p.checkBusesLayoutSupported (l);
            };
            expect (supported (Set::mono(), Set::mono()));
            expect (supported (Set::stereo(), Set::stereo()));
            expect (supported (Set::mono(), Set::stereo()));
            expect (! supported (Set::create5point1(), Set::create5point1()));
        }

        beginTest ("No latency");
        {
            AdvancedReverbProcessor p;
            p.setPlayConfigDetails (2, 2, 48000.0, 512);
            p.prepareToPlay (48000.0, 512);
            expectEquals (p.getLatencySamples(), 0);
            p.releaseResources();
        }

        beginTest ("The mix stays when it is locked, and the lock is saved with the session");
        {
            AdvancedReverbProcessor p;
            auto& pm = p.getPresetManager();
            pm.setMixLocked (true);
            setParam (p, ParamIDs::kMix, 77.0f);
            setParam (p, ParamIDs::kFreeze, 1.0f);
            pm.applyPreset (3);
            expectWithinAbsoluteError (p.getAPVTS().getRawParameterValue (ParamIDs::kMix)->load(), 77.0f, 0.01f);
            expect (p.getAPVTS().getRawParameterValue (ParamIDs::kFreeze)->load() > 0.5f, "a preset must not let go of a frozen tail");

            juce::MemoryBlock state;
            p.getStateInformation (state);
            AdvancedReverbProcessor q;
            q.setStateInformation (state.getData(), (int) state.getSize());
            expect (q.getPresetManager().isMixLocked());
            q.getPresetManager().setMixLocked (false);
            q.getPresetManager().applyPreset (3);
            expect (std::abs (q.getAPVTS().getRawParameterValue (ParamIDs::kMix)->load() - 77.0f) > 1.0f);
        }

        beginTest ("Note lengths follow the tempo");
        {
            AdvancedReverbProcessor p;
            ParameterReader reader;
            reader.init (p.getAPVTS());
            setParam (p, ParamIDs::kTapeSync, 8.0f);          // 1/8.
            setParam (p, ParamIDs::kPreDelaySync, 4.0f);      // 1/16
            expectWithinAbsoluteError (reader.read (120.0).tapeMs, 375.0f, 0.01f);
            expectWithinAbsoluteError (reader.read (90.0).tapeMs, 500.0f, 0.01f);
            expectWithinAbsoluteError (reader.read (120.0).preDelayMs, 125.0f, 0.01f);
            setParam (p, ParamIDs::kReverseSync, 13.0f);      // 1/1 is too long at 20 bpm
            expectWithinAbsoluteError (reader.read (20.0).reverseMs, Constants::kMaxReverseMs, 0.01f);
        }

        beginTest ("Every value can be typed as it is shown");
        {
            AdvancedReverbProcessor p;
            for (const auto& f : ParameterTable::floats())
            {
                auto* param = p.getAPVTS().getParameter (f.id);
                for (float v : { 0.0f, 0.2f, 0.5f, 0.9f, 1.0f })
                {
                    const auto text = param->getText (v, 64);
                    expectEquals (param->getText (param->getValueForText (text), 64), text, f.name);
                }
            }
        }

        beginTest ("MIDI learn: learn, apply CC, persist through state");
        {
            AdvancedReverbProcessor p;
            auto& learn = p.getMIDILearnManager();
            learn.startLearning (ParamIDs::kTone);
            juce::MidiBuffer midi;
            midi.addEvent (juce::MidiMessage::controllerEvent (1, 74, 0), 0);
            learn.processMidi (midi);
            expect (! learn.isLearning());
            expectEquals (learn.getParamForCC (74), juce::String (ParamIDs::kTone));
            expectWithinAbsoluteError (p.getAPVTS().getRawParameterValue (ParamIDs::kTone)->load(), -100.0f, 0.01f);

            juce::MemoryBlock state;
            p.getStateInformation (state);
            AdvancedReverbProcessor q;
            q.setStateInformation (state.getData(), (int) state.getSize());
            expectEquals (q.getMIDILearnManager().getParamForCC (74), juce::String (ParamIDs::kTone));
        }

        beginTest ("Undo reverts one edit gesture at a time");
        {
            AdvancedReverbProcessor p;
            auto* thr = p.getAPVTS().getParameter (ParamIDs::kTone);
            auto gesture = [&] (float plain)
            {
                thr->beginChangeGesture();
                thr->setValueNotifyingHost (thr->convertTo0to1 (plain));
                thr->endChangeGesture();
                p.getAPVTS().copyState();   // flushes parameter values into the ValueTree
            };
            gesture (-30.0f);
            gesture (-45.0f);
            p.getUndoManager().undo();
            expectWithinAbsoluteError (p.getAPVTS().getRawParameterValue (ParamIDs::kTone)->load(), -30.0f, 0.05f);
        }

        beginTest ("Host automation and MIDI CC never enter the undo history");
        {
            AdvancedReverbProcessor p;
            auto* thr = p.getAPVTS().getParameter (ParamIDs::kTone);
            auto* ratio = p.getAPVTS().getParameter (ParamIDs::kOutputGain);
            for (int i = 0; i < 200; ++i)   // automation playback: no gestures
            {
                thr->setValueNotifyingHost ((float) i / 200.0f);
                p.getAPVTS().copyState();
            }
            expect (! p.getUndoManager().canUndo(), "automation was recorded as an undo step");

            // A user gesture, then automation moves the value again: undo
            // returns to the value before the gesture, redo to its end value.
            thr->setValueNotifyingHost (thr->convertTo0to1 (-12.0f));
            ratio->beginChangeGesture();
            ratio->setValueNotifyingHost (ratio->convertTo0to1 (8.0f));
            ratio->endChangeGesture();
            const float ratioBefore = 0.0f;
            for (int i = 0; i < 50; ++i)
                thr->setValueNotifyingHost ((float) i / 50.0f);
            expect (p.getUndoManager().undo());
            expectWithinAbsoluteError (p.getAPVTS().getRawParameterValue (ParamIDs::kOutputGain)->load(), ratioBefore, 0.01f);
            expect (! p.getUndoManager().canUndo(), "only the gesture should be undoable");
            expect (p.getUndoManager().redo());
            expectWithinAbsoluteError (p.getAPVTS().getRawParameterValue (ParamIDs::kOutputGain)->load(), 8.0f, 0.01f);
        }

        beginTest ("A preset load is one undo step");
        {
            AdvancedReverbProcessor p;
            auto& pm = p.getPresetManager();
            expect (pm.getAllPresets().size() > 1);
            setParam (p, ParamIDs::kTone, -7.0f);   // not a gesture: not undoable itself
            std::vector<float> before;
            for (auto* prm : p.getParameters())
                before.push_back (prm->getValue());

            pm.applyPreset (1);
            bool changed = false;
            for (size_t i = 0; i < before.size(); ++i)
                changed = changed || p.getParameters()[(int) i]->getValue() != before[i];
            expect (changed, "preset 1 should change something");

            expect (p.getUndoManager().undo());
            for (size_t i = 0; i < before.size(); ++i)
                expectWithinAbsoluteError (p.getParameters()[(int) i]->getValue(), before[i], 1.0e-6f,
                                           p.getParameters()[(int) i]->getName (64));
            expect (! p.getUndoManager().canUndo());
        }

        beginTest ("A/B slots are saved with the session");
        {
            AdvancedReverbProcessor p;
            setParam (p, ParamIDs::kTone, -10.0f);
            p.toggleAB();                                  // on B
            setParam (p, ParamIDs::kTone, -40.0f);

            juce::MemoryBlock state;
            p.getStateInformation (state);
            AdvancedReverbProcessor q;
            q.setStateInformation (state.getData(), (int) state.getSize());
            expect (! q.isStateA(), "should reload on B");
            expectWithinAbsoluteError (q.getAPVTS().getRawParameterValue (ParamIDs::kTone)->load(), -40.0f, 0.05f);
            q.toggleAB();                                  // back to A
            expectWithinAbsoluteError (q.getAPVTS().getRawParameterValue (ParamIDs::kTone)->load(), -10.0f, 0.05f);

            // Saving again does not nest A/B trees inside each other
            juce::MemoryBlock s2, s3;
            q.getStateInformation (s2);
            AdvancedReverbProcessor r;
            r.setStateInformation (s2.getData(), (int) s2.getSize());
            r.getStateInformation (s3);
            expect (s2 == s3, "A/B state not stable across round trips");
            auto xml = juce::AudioProcessor::getXmlFromBinary (s3.getData(), (int) s3.getSize());
            int abCount = 0;
            std::function<void (const juce::XmlElement&)> count = [&] (const juce::XmlElement& e)
            {
                if (e.hasTagName ("ABCompare")) ++abCount;
                for (auto* c : e.getChildIterator()) count (*c);
            };
            count (*xml);
            expectEquals (abCount, 1);
        }

        beginTest ("A/B toggle swaps and restores");
        {
            AdvancedReverbProcessor p;
            setParam (p, ParamIDs::kTone, -10.0f);
            p.toggleAB();      // now on B (B starts as default/unset -> keeps current)
            setParam (p, ParamIDs::kTone, -40.0f);
            p.toggleAB();      // back to A
            expectWithinAbsoluteError (p.getAPVTS().getRawParameterValue (ParamIDs::kTone)->load(), -10.0f, 0.05f);
            p.toggleAB();      // B again
            expectWithinAbsoluteError (p.getAPVTS().getRawParameterValue (ParamIDs::kTone)->load(), -40.0f, 0.05f);
        }
    }
};

static ProcessorTests processorTests;
