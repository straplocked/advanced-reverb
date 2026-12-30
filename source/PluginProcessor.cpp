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

#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "parameters/ParameterLayout.h"
#include "parameters/ParameterIDs.h"

AdvancedReverbProcessor::AdvancedReverbProcessor()
    : AudioProcessor (BusesProperties()
                      .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                      .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "AdvancedReverbState", ParameterLayout::createLayout()),
      presetManager (apvts),
      midiLearnManager (apvts)
{
    trackLink.setChangeHandler ([this] { updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true)); });
    parameters.init (apvts);
    rawBypass = apvts.getRawParameterValue (ParamIDs::kBypass);
    presetManager.applyUserDefault();
    parameterUndo = std::make_unique<ParameterUndo> (*this, undoManager);
    presetManager.setUndoableChangeHandler ([this] (const std::function<void()>& change)
    {
        parameterUndo->performAsOneStep (change);
    });

    pfs::SettingsPublisher::Plugin plugin;
    plugin.controls = { ParamIDs::kMix, ParamIDs::kDecay, ParamIDs::kMode, ParamIDs::kPreDelay, ParamIDs::kSize,
                        ParamIDs::kTone, ParamIDs::kLowCut, ParamIDs::kHighCut, ParamIDs::kWidth, ParamIDs::kDuck,
                        ParamIDs::kFreeze, ParamIDs::kOutputGain };
    plugin.shortNames = { "", "", "", "", "", "", "", "", "", "", "", "Output" };
    plugin.bypass = ParamIDs::kBypass;
    plugin.hostTrack = &hostTrack;
    settingsPublisher = std::make_unique<pfs::SettingsPublisher> (trackLink, apvts, undoManager, presetManager, plugin);
}

AdvancedReverbProcessor::~AdvancedReverbProcessor()
{
    settingsPublisher.reset();
    presetManager.setUndoableChangeHandler (nullptr);
    parameterUndo.reset();
}

const juce::String AdvancedReverbProcessor::getName() const
{
    return JucePlugin_Name;
}

void AdvancedReverbProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    const int numChannels = juce::jlimit (1, 2, getMainBusNumOutputChannels());
    maxBlock = juce::jmax (1, samplesPerBlock);

    engine.setParameters (parameters.read (tempo.load()));
    engine.prepare (sampleRate, maxBlock);
    mono.setSize (1, maxBlock);
    trackLink.prepare (sampleRate);
    hostBypass.prepare (sampleRate, samplesPerBlock, numChannels, 0);
    wetSpectrum.prepare (sampleRate, samplesPerBlock);
    setLatencySamples (0);
}

void AdvancedReverbProcessor::releaseResources()
{
    engine.reset();
    wetSpectrum.reset();
}

double AdvancedReverbProcessor::getTailLengthSeconds() const
{
    const auto p = getSettings();
    if (p.freeze || p.infinite)
        return std::numeric_limits<double>::infinity();
    return 0.001 * p.preDelayMs + 1.5 * p.decay + (p.mode == ReverbMode::bloom ? p.bloomTime : 0.5f) + (p.reverse ? 0.002 * p.reverseMs : 0.0);
}

bool AdvancedReverbProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    using Set = juce::AudioChannelSet;
    const auto in = layouts.getMainInputChannelSet(), out = layouts.getMainOutputChannelSet();
    return (out == Set::stereo() && (in == Set::stereo() || in == Set::mono())) || (out == Set::mono() && in == Set::mono());
}

void AdvancedReverbProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    process (buffer, midi, false);
}

void AdvancedReverbProcessor::processBlockBypassed (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    process (buffer, midi, true);
}

void AdvancedReverbProcessor::process (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi, bool bypassed)
{
    juce::ScopedNoDenormals noDenormals;
    pfs::removeInvalidSamples (buffer);
    if (getMainBusNumInputChannels() == 1 && buffer.getNumChannels() > 1)       // a mono track with a stereo reverb
        buffer.copyFrom (1, 0, buffer, 0, 0, buffer.getNumSamples());

    hostBypass.process (buffer, 0, bypassed || rawBypass->load() >= 0.5f,
                        [&] (juce::AudioBuffer<float>&) { render (buffer, midi); });

    // After the bypass: other tracks see what actually leaves this one
    trackLink.pushOutput (buffer);
}

void AdvancedReverbProcessor::render (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    midiLearnManager.processMidi (midi);
    if (auto* head = getPlayHead())
        if (const auto position = head->getPosition())
            if (const auto bpm = position->getBpm(); bpm.hasValue() && *bpm > 0.0)
                tempo.store (*bpm, std::memory_order_relaxed);
    engine.setParameters (parameters.read (tempo.load (std::memory_order_relaxed)));

    const bool stereo = buffer.getNumChannels() > 1;
    for (int start = 0; start < buffer.getNumSamples(); start += maxBlock)      // some hosts send more than they announce
    {
        const int n = juce::jmin (maxBlock, buffer.getNumSamples() - start);
        float* left = buffer.getWritePointer (0, start);
        float* right = stereo ? buffer.getWritePointer (1, start) : mono.getWritePointer (0);
        if (! stereo)
            juce::FloatVectorOperations::copy (right, left, n);
        engine.process (left, right, n);
        if (! stereo)
        {
            // The dry signal is the same on both sides, so this keeps its level
            juce::FloatVectorOperations::add (left, right, n);
            juce::FloatVectorOperations::multiply (left, 0.5f, n);
        }
        // Only while someone can see it
        if (isEditorOpen())
            wetSpectrum.pushSamples (engine.getWet (0), engine.getWet (1), n);
    }
}

juce::AudioProcessorEditor* AdvancedReverbProcessor::createEditor()
{
    return new AdvancedReverbEditor (*this);
}

void AdvancedReverbProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    midiLearnManager.saveToState (state);
    presetManager.writeSelection (state);
    state.setProperty ("editorWidth", editorWidth.load(), nullptr);
    state.setProperty ("editorHeight", editorHeight.load(), nullptr);
    state.setProperty ("lockMix", presetManager.isMixLocked(), nullptr);

    // The inactive A/B slot (and the active one, if stored) travel with the
    // session, so A/B comparisons survive save/reload.
    if (auto old = state.getChildWithName (kABTreeType); old.isValid())
        state.removeChild (old, nullptr);
    {
        const juce::ScopedLock sl (abLock);
        if (stateA.isValid() || stateB.isValid())
        {
            juce::ValueTree ab (kABTreeType);
            ab.setProperty ("current", currentIsA ? "A" : "B", nullptr);
            for (auto [name, tree] : { std::pair<const char*, const juce::ValueTree*> { "A", &stateA }, { "B", &stateB } })
            {
                if (! tree->isValid())
                    continue;
                juce::ValueTree slot (name);
                auto copy = tree->createCopy();
                if (auto nested = copy.getChildWithName (kABTreeType); nested.isValid())
                    copy.removeChild (nested, nullptr);
                slot.addChild (copy, -1, nullptr);
                ab.addChild (slot, -1, nullptr);
            }
            state.addChild (ab, -1, nullptr);
        }
    }
    state.appendChild (trackLink.toValueTree(), nullptr);

    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void AdvancedReverbProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (xml == nullptr)
        return;

    if (xml->hasTagName (apvts.state.getType()))
    {
        auto state = juce::ValueTree::fromXml (*xml);
        editorWidth = state.getProperty ("editorWidth", 0);
        editorHeight = state.getProperty ("editorHeight", 0);
        presetManager.setMixLocked (state.getProperty ("lockMix", false));
        midiLearnManager.loadFromState (state);

        // Name and priority on the track link
        auto linkTree = state.getChildWithName (pfs::TrackLink::stateType);
        trackLink.fromValueTree (linkTree);
        if (linkTree.isValid())
            state.removeChild (linkTree, nullptr);


        {
            const juce::ScopedLock sl (abLock);
            stateA = {};
            stateB = {};
            currentIsA = true;
            if (auto ab = state.getChildWithName (kABTreeType); ab.isValid())
            {
                if (auto a = ab.getChildWithName ("A"); a.isValid() && a.getNumChildren() > 0)
                    stateA = a.getChild (0).createCopy();
                if (auto b = ab.getChildWithName ("B"); b.isValid() && b.getNumChildren() > 0)
                    stateB = b.getChild (0).createCopy();
                currentIsA = ab.getProperty ("current", "A").toString() != "B";
                state.removeChild (ab, nullptr);
            }
        }

        apvts.replaceState (state);
        presetManager.readSelection (state);
    }
}

void AdvancedReverbProcessor::toggleAB()
{
    const juce::ScopedLock sl (abLock);
    if (currentIsA)
    {
        stateA = apvts.copyState();
        if (stateB.isValid())
            apvts.replaceState (stateB);
    }
    else
    {
        stateB = apvts.copyState();
        if (stateA.isValid())
            apvts.replaceState (stateA);
    }
    currentIsA = !currentIsA;
}

void AdvancedReverbProcessor::copyToOtherSlot()
{
    const juce::ScopedLock sl (abLock);
    (currentIsA ? stateB : stateA) = apvts.copyState();
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AdvancedReverbProcessor();
}
