/*
 * Documentation screenshot host (not part of the plugin or the unit tests).
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * Opens the real plugin editor in a borderless window at the top-left of the
 * display and keeps the real processor running in real time on a synthetic
 * guitar chord with a snare now and then, so that tails can ring out. Parameters are applied
 * from a scene file of `paramID=value` lines (plain, un-normalised values).
 * tools/capture_screenshots.sh runs this under Xvfb and grabs the screen with
 * ImageMagick / ffmpeg x11grab, driving the mouse with xdotool.
 *
 * Usage: <Host> [scene-file]   (quits after DOC_SHOT_SECONDS, default 600,
 *        or when the file named by DOC_SHOT_QUIT exists). While running, a
 *        scene file written to the path in DOC_SHOT_APPLY is applied and then
 *        deleted, so a capture script can change parameters mid-session.
 */
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <cmath>

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter();

namespace
{
    constexpr double kTwoPi = 6.283185307179586;

    /** A plucked chord every two seconds at 120 bpm, and a snare in between. */
    struct Loop
    {
        double sr = 48000.0;
        long long pos = 0;
        juce::Random rng { 11 };

        void render (juce::AudioBuffer<float>& b, int numCh)
        {
            static constexpr double kChords[4][4] { { 147.0, 220.0, 294.0, 370.0 }, { 123.5, 185.0, 247.0, 370.0 },
                                                    { 98.0, 196.0, 294.0, 494.0 },  { 110.0, 220.0, 277.0, 440.0 } };
            for (int i = 0; i < b.getNumSamples(); ++i, ++pos)
            {
                const double t = (double) pos / sr, at = std::fmod (t, 2.0), snare = std::fmod (t + 0.5, 2.0);
                const auto& chord = kChords[(int) (t / 2.0) % 4];
                double v = std::exp (-snare * 18.0) * (0.25 * std::sin (kTwoPi * 190.0 * snare) + 0.3 * (rng.nextFloat() * 2.0 - 1.0));
                for (int note = 0; note < 4; ++note)
                {
                    const double since = at - 0.018 * note;         // strummed
                    if (since > 0.0)
                        for (int h = 1; h <= 9; ++h)
                            v += 0.1 / h * std::min (1.0, since / 0.002) * std::exp (-since * (2.5 + 0.9 * h)) * std::sin (kTwoPi * chord[note] * h * since);
                }
                for (int ch = 0; ch < numCh; ++ch)
                    b.setSample (ch, i, (float) v);
            }
        }
    };

    /** A transport that runs, for host sync. */
    struct RunningTransport : juce::AudioPlayHead
    {
        juce::Optional<PositionInfo> getPosition() const override
        {
            PositionInfo info;
            info.setBpm (120.0);
            info.setIsPlaying (true);
            info.setPpqPosition (seconds * 2.0);
            return info;
        }
        double seconds = 0.0;
    };

    class AudioPump : public juce::Thread
    {
    public:
        AudioPump (juce::AudioProcessor& p, double sr, int bs) : juce::Thread ("doc-audio"), proc (p), rate (sr), block (bs) {}

        ~AudioPump() override { stopThread (2000); }

        void run() override
        {
            const int ch = juce::jmax (proc.getTotalNumInputChannels(), proc.getTotalNumOutputChannels(), 2);
            juce::AudioBuffer<float> buf (ch, block);
            juce::MidiBuffer midi;
            Loop loop;
            loop.sr = rate;
            RunningTransport transport;
            proc.setPlayHead (&transport);
            const double blockMs = 1000.0 * block / rate;
            double next = juce::Time::getMillisecondCounterHiRes();
            while (! threadShouldExit())
            {
                buf.clear();
                loop.render (buf, juce::jmin (2, ch));
                transport.seconds = (double) (loop.pos - block) / rate;
                proc.processBlock (buf, midi);
                next += blockMs;
                const double wait = next - juce::Time::getMillisecondCounterHiRes();
                if (wait > 0) sleep ((int) wait);
                else next = juce::Time::getMillisecondCounterHiRes();
            }
            proc.setPlayHead (nullptr);
        }

        juce::AudioProcessor& proc;
        double rate;
        int block;
    };

    void applyLines (juce::AudioProcessor& p, const juce::StringArray& lines)
    {
        for (auto line : lines)
        {
            line = line.upToFirstOccurrenceOf ("#", false, false).trim();
            if (! line.containsChar ('=')) continue;
            const auto id = line.upToFirstOccurrenceOf ("=", false, false).trim();
            const auto val = line.fromFirstOccurrenceOf ("=", false, false).trim().getFloatValue();
            bool found = false;
            for (auto* prm : p.getParameters())
                if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (prm))
                    if (r->getParameterID() == id)
                    {
                        r->setValueNotifyingHost (r->convertTo0to1 (val));
                        found = true;
                    }
            if (! found)
                std::fprintf (stderr, "doc-shot: unknown parameter '%s'\n", id.toRawUTF8());
        }
    }

    void applyScene (juce::AudioProcessor& p, const juce::File& f)
    {
        juce::StringArray lines;
        f.readLines (lines);
        applyLines (p, lines);
    }
}

int main (int argc, char** argv)
{
    // Claim to be a standalone app so JUCE installs its X error handlers and
    // XInitThreads: a bare Xvfb without a window manager lacks some atoms, and
    // Xlib's default handler would exit on the resulting BadAtom.
    juce::JUCEApplicationBase::createInstance = [] () -> juce::JUCEApplicationBase* { return nullptr; };
    juce::ScopedJuceInitialiser_GUI gui;
    if (const auto scale = juce::SystemStats::getEnvironmentVariable ("DOC_SHOT_SCALE", {}).getFloatValue(); scale > 0.0f)
        juce::Desktop::getInstance().setGlobalScaleFactor (scale);      // sharp stills

    std::unique_ptr<juce::AudioProcessor> proc (createPluginFilter());
    proc->enableAllBuses();
    proc->setRateAndBufferSizeDetails (48000.0, 512);
    proc->prepareToPlay (48000.0, 512);

    if (argc > 1)
        applyScene (*proc, juce::File::getCurrentWorkingDirectory().getChildFile (argv[1]));

    std::unique_ptr<juce::AudioProcessorEditor> editor (proc->createEditorAndMakeActive());
    editor->setTopLeftPosition (0, 0);
    editor->addToDesktop (0);
    editor->setVisible (true);
    editor->toFront (true);

    auto pump = std::make_unique<AudioPump> (*proc, 48000.0, 512);
    pump->startThread();

    // Runs until DOC_SHOT_SECONDS pass or the file named by DOC_SHOT_QUIT appears
    const int secs = juce::SystemStats::getEnvironmentVariable ("DOC_SHOT_SECONDS", "600").getIntValue();
    const auto quitName = juce::SystemStats::getEnvironmentVariable ("DOC_SHOT_QUIT", {});
    struct QuitWatch : juce::Timer
    {
        juce::uint32 end; juce::String quitName; juce::AudioProcessor* proc = nullptr;
        void timerCallback() override
        {
            const auto applyName = juce::SystemStats::getEnvironmentVariable ("DOC_SHOT_APPLY", {});
            if (applyName.isNotEmpty() && juce::File (applyName).existsAsFile())
            {
                applyScene (*proc, juce::File (applyName));
                juce::File (applyName).deleteFile();
            }

            if (juce::Time::getMillisecondCounter() > end
                || (quitName.isNotEmpty() && juce::File (quitName).existsAsFile()))
                juce::MessageManager::getInstance()->stopDispatchLoop();
        }
    } watch;
    watch.end = juce::Time::getMillisecondCounter() + (juce::uint32) secs * 1000u;
    watch.quitName = quitName;
    watch.proc = proc.get();
    watch.startTimer (100);
    juce::MessageManager::getInstance()->runDispatchLoop();
    watch.stopTimer();

    pump.reset();
    proc->editorBeingDeleted (editor.get());
    editor.reset();
    proc->releaseResources();
    return 0;
}
