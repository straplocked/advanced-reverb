/*
 * Advanced Reverb - Open-source reverb plugin
 * Copyright (C) 2026 Advanced Reverb contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "FactoryPresets.h"
#include "../dsp/ReverbTypes.h"
#include "../parameters/ParameterIDs.h"

namespace
{

using namespace ParamIDs;
using Type = ReverbMode;
using Setting = std::pair<const char*, float>;

/** What most presets set. Anything else goes into `more`, or keeps its default. */
struct Space
{
    Type type = Type::hall;
    float decay = 2.0f;                     // seconds
    float preDelay = 0.0f;                  // milliseconds
    float size = 50.0f, diffusion = 70.0f;
    float low = 1.0f, high = 0.5f;          // decay of the lows and highs, times `decay`
    float lowCut = 20.0f, highCut = 20000.0f;
    float mix = 30.0f;
    std::vector<Setting> more {};
};

// The lists behind the menus, in their order
enum Walls { soft, wood, tile };
enum Hall { concert, arena };
enum Plate { steel, gold, vintage };
enum Springs { one, two, three };
enum Source { input, feedback, both };
enum Register { bass, tenor, alto, soprano };
enum Shape { gate, reversed, swoosh, ramp, pulse };
enum Spacing { even, swing, golden, cluster };
enum Place { atInput, onTail };
enum Division { free, d64, d32, d16T, d16, d16dot, d8T, d8, d8dot, d4T, d4, d4dot, d2, d1 };

} // namespace

std::vector<pfs::Preset> FactoryPresets::getAll()
{
    std::vector<pfs::Preset> presets;
    auto add = [&presets] (const char* name, const char* category, const char* hint, const Space& s)
    {
        pfs::Preset preset { name, category, hint, true, {},
            { { kMode, (float) (int) s.type }, { kDecay, s.decay }, { kPreDelay, s.preDelay }, { kSize, s.size }, { kDiffusion, s.diffusion },
              { kLowDecay, s.low }, { kHighDecay, s.high }, { kLowCut, s.lowCut }, { kHighCut, s.highCut }, { kMix, s.mix } } };
        for (const auto& [id, value] : s.more)
            preset.values.emplace_back (id, value);
        presets.push_back (std::move (preset));
    };

    //==========================================================================
    add ("Vocal Plate", "Vocals", "The classic: bright, dense, right behind the voice. Pre-delay keeps the words clear.",
         { .type = Type::plate, .decay = 1.8f, .preDelay = 35, .low = 0.8f, .high = 0.55f, .lowCut = 180, .highCut = 11000, .mix = 22 });
    add ("Vocal Plate Dark", "Vocals", "An old, dark plate for voices that are already bright.",
         { .type = Type::plate, .decay = 2.2f, .preDelay = 45, .low = 0.9f, .high = 0.35f, .lowCut = 200, .highCut = 6500, .mix = 24, .more = { { kPlateType, vintage } } });
    add ("Vocal Gold", "Vocals", "Silky highs that float above a dense mix.",
         { .type = Type::plate, .decay = 2.6f, .preDelay = 50, .low = 0.6f, .high = 0.8f, .lowCut = 350, .mix = 20, .more = { { kPlateType, gold }, { kPlateMetal, 15 } } });
    add ("Vocal Chamber", "Vocals", "A hard room next to the studio with one speaker in it, as on old soul records.",
         { .type = Type::chamber, .decay = 1.6f, .preDelay = 25, .size = 45, .high = 0.6f, .lowCut = 150, .highCut = 9000, .mix = 24, .more = { { kWalls, tile } } });
    add ("Vocal Close Room", "Vocals", "Takes the booth off a dry voice. You miss it when it is gone.",
         { .type = Type::room, .decay = 0.5f, .size = 30, .high = 0.6f, .lowCut = 120, .mix = 18, .more = { { kDistance, 30 }, { kModDepth, 10 } } });
    add ("Vocal Ballad Hall", "Vocals", "Long and smooth. Steps back while the voice sings and fills the gaps.",
         { .type = Type::hall, .decay = 3.4f, .preDelay = 60, .size = 65, .low = 0.8f, .high = 0.45f, .lowCut = 180, .highCut = 9000, .mix = 28, .more = { { kDuck, 40 }, { kDuckRelease, 350 } } });
    add ("Vocal Ducked Wash", "Vocals", "Big between the phrases, almost gone during them.",
         { .type = Type::cloud, .decay = 4.5f, .size = 60, .low = 0.6f, .lowCut = 250, .highCut = 9000, .mix = 40, .more = { { kDuck, 55 }, { kDuckRelease, 450 } } });
    add ("Vocal Slap Room", "Vocals", "One quick echo that turns into a room. Rockabilly and lo-fi.",
         { .type = Type::tape, .decay = 0.8f, .size = 40, .diffusion = 45, .highCut = 7000, .mix = 25, .more = { { kTapeTime, 115 }, { kTapeHeads, 0 }, { kDrive, 25 } } });
    add ("Backing Vocal Choir", "Vocals", "Turns two backing voices into a crowd.",
         { .type = Type::choir, .decay = 3.0f, .preDelay = 20, .lowCut = 200, .mix = 35, .more = { { kChoirVowel, 50 }, { kChoirIntensity, 45 }, { kChoirRegister, alto } } });

    //==========================================================================
    add ("Comedy Club", "Talk & Comedy", "A small, full club: short, soft walls. Puts a dry skit on a stage.",
         { .type = Type::room, .decay = 0.7f, .preDelay = 8, .size = 60, .high = 0.4f, .lowCut = 120, .highCut = 8000, .mix = 28, .more = { { kWalls, soft }, { kDistance, 55 } } });
    add ("Stadium Announcer", "Talk & Comedy", "The voice comes back from the far stand.",
         { .type = Type::tape, .decay = 2.8f, .size = 80, .diffusion = 55, .lowCut = 300, .highCut = 4500, .mix = 38, .more = { { kTapeTime, 420 }, { kTapeHeads, 1 }, { kTapeSpacing, golden }, { kDrive, 30 } } });
    add ("Bathroom Bit", "Talk & Comedy", "Tiles, everywhere tiles.",
         { .type = Type::room, .decay = 1.1f, .size = 22, .low = 0.8f, .high = 1.1f, .lowCut = 150, .mix = 40, .more = { { kWalls, tile }, { kDistance, 60 }, { kModDepth, 0 } } });
    add ("Church Sermon", "Talk & Comedy", "Speak slowly.",
         { .type = Type::hall, .decay = 5.5f, .preDelay = 40, .size = 85, .low = 1.2f, .high = 0.4f, .lowCut = 90, .highCut = 7000, .mix = 38, .more = { { kDistance, 75 } } });
    add ("Voice of God", "Talk & Comedy", "Dark, huge, and an octave of thunder below.",
         { .type = Type::shimmer, .decay = 5.0f, .size = 80, .low = 1.2f, .high = 0.3f, .highCut = 5000, .mix = 42, .more = { { kShimmerPitch1, -12 }, { kShimmerSource, input }, { kShimmerAmount, 55 }, { kShimmerBalance, 0 } } });
    add ("Dream Sequence", "Talk & Comedy", "Backwards, wobbly, unreal.",
         { .type = Type::cloud, .decay = 4.0f, .lowCut = 200, .mix = 55, .more = { { kReverse, 1 }, { kReverseTime, 700 }, { kModDepth, 70 } } });

    //==========================================================================
    add ("Drum Room", "Drums", "A good live room around a dry kit or e-drums.",
         { .type = Type::room, .decay = 0.8f, .size = 55, .low = 0.8f, .high = 0.6f, .lowCut = 60, .mix = 28, .more = { { kDistance, 45 }, { kModDepth, 8 } } });
    add ("Drum Room Crushed", "Drums", "The room mics through an angry compressor.",
         { .type = Type::room, .decay = 1.1f, .size = 60, .low = 0.7f, .high = 0.6f, .lowCut = 90, .highCut = 9000, .mix = 25, .more = { { kDrive, 70 }, { kDrivePlace, onTail }, { kDistance, 65 } } });
    add ("Snare Plate", "Drums", "Short and bright, for a snare that needs length.",
         { .type = Type::plate, .decay = 1.1f, .preDelay = 12, .low = 0.6f, .high = 0.7f, .lowCut = 220, .mix = 25 });
    add ("Snare Gated 80s", "Drums", "The big burst that stops dead. Decay sets the length of the gate.",
         { .type = Type::nonlinear, .decay = 0.32f, .diffusion = 85, .high = 0.8f, .lowCut = 120, .mix = 38, .more = { { kNonlinearShape, gate } } });
    add ("Snare Reverse", "Drums", "Swells up behind every hit.",
         { .type = Type::nonlinear, .decay = 0.4f, .diffusion = 85, .lowCut = 200, .mix = 35, .more = { { kNonlinearShape, reversed } } });
    add ("Snare Spring", "Drums", "Dub snare: one spring, hit hard.",
         { .type = Type::spring, .decay = 1.8f, .low = 0.7f, .lowCut = 250, .mix = 32, .more = { { kSpringCount, one }, { kSpringDwell, 70 }, { kSpringTension, 65 } } });
    add ("Toms Arena", "Drums", "Long, low and heavy for fills.",
         { .type = Type::hall, .decay = 2.4f, .preDelay = 15, .size = 75, .low = 1.2f, .high = 0.4f, .lowCut = 50, .highCut = 9000, .mix = 28, .more = { { kHallType, arena } } });
    add ("E-Drums Get a Room", "Drums", "On the stereo out of an electronic kit, so it sounds played, not triggered.",
         { .type = Type::room, .decay = 0.55f, .size = 45, .low = 0.7f, .high = 0.7f, .lowCut = 90, .highCut = 14000, .mix = 24, .more = { { kDistance, 25 }, { kWalls, wood } } });
    add ("Warehouse Kit", "Drums", "Concrete, high ceiling, door open.",
         { .type = Type::chamber, .decay = 2.2f, .preDelay = 10, .size = 85, .low = 0.9f, .high = 0.7f, .lowCut = 70, .mix = 25, .more = { { kWalls, tile }, { kDistance, 60 } } });
    add ("Percussion Pulses", "Drums", "Every hit gets a pumping burst behind it.",
         { .type = Type::nonlinear, .decay = 1.0f, .diffusion = 60, .lowCut = 250, .mix = 32, .more = { { kNonlinearShape, pulse }, { kNonlinearRepeats, 25 } } });

    //==========================================================================
    add ("Amp Spring", "Guitars", "The tank in the bottom of a tube combo.",
         { .type = Type::spring, .decay = 2.0f, .lowCut = 120, .highCut = 6000, .mix = 28, .more = { { kSpringCount, two }, { kSpringDwell, 35 } } });
    add ("Surf Drip", "Guitars", "Wet, splashy and proud of it. Play short notes.",
         { .type = Type::spring, .decay = 2.8f, .lowCut = 180, .highCut = 7000, .mix = 45, .more = { { kSpringCount, one }, { kSpringDwell, 80 }, { kSpringTension, 80 } } });
    add ("Clean Guitar Room", "Guitars", "A cab in a wooden room, mic two steps back.",
         { .type = Type::room, .decay = 0.7f, .size = 40, .lowCut = 100, .highCut = 9000, .mix = 24, .more = { { kDistance, 35 } } });
    add ("Lead Guitar Plate", "Guitars", "Sustain for solos. Ducks while you play fast.",
         { .type = Type::plate, .decay = 2.4f, .preDelay = 60, .low = 0.7f, .lowCut = 220, .highCut = 7500, .mix = 26, .more = { { kDuck, 35 } } });
    add ("Volume Pedal", "Guitars", "Every note fades in by itself, the pick disappears.",
         { .type = Type::swell, .decay = 4.0f, .size = 65, .lowCut = 120, .highCut = 9000, .mix = 50, .more = { { kSwellRise, 700 }, { kSwellDry, 1 } } });
    add ("Swell Behind", "Guitars", "Dry guitar in front, a pad that rises behind it.",
         { .type = Type::swell, .decay = 5.0f, .size = 70, .lowCut = 150, .mix = 42, .more = { { kSwellRise, 1200 }, { kModDepth, 45 } } });
    add ("Shimmer Guitar", "Guitars", "The octave that climbs out of slow chords.",
         { .type = Type::shimmer, .decay = 4.5f, .size = 65, .low = 0.7f, .lowCut = 180, .highCut = 9000, .mix = 38, .more = { { kShimmerAmount, 50 }, { kShimmerBalance, 0 } } });
    add ("Tape Rhythm Guitar", "Guitars", "Dotted eighths that smear into space, in the tempo of the song.",
         { .type = Type::tape, .decay = 2.5f, .diffusion = 25, .lowCut = 180, .highCut = 5500, .mix = 32, .more = { { kTapeSync, d8dot }, { kTapeHeads, 0 }, { kDrive, 20 } } });
    add ("Fuzz Wall", "Guitars", "The tail itself is distorted. Shoegaze.",
         { .type = Type::nonlinear, .decay = 1.2f, .diffusion = 95, .lowCut = 150, .highCut = 7500, .mix = 32, .more = { { kNonlinearShape, reversed }, { kDrive, 65 }, { kDrivePlace, onTail }, { kModDepth, 60 } } });
    add ("Acoustic Air", "Guitars", "Just some air around a dry DI or a close mic.",
         { .type = Type::chamber, .decay = 1.2f, .preDelay = 12, .size = 40, .low = 0.6f, .high = 0.8f, .lowCut = 220, .mix = 18, .more = { { kWalls, wood } } });

    //==========================================================================
    add ("Synth Wide Hall", "Synths & Keys", "Puts a mono synth on both sides.",
         { .type = Type::hall, .decay = 3.2f, .preDelay = 20, .size = 70, .low = 0.7f, .high = 0.6f, .lowCut = 150, .mix = 32, .more = { { kWidth, 150 }, { kModDepth, 45 } } });
    add ("String Machine", "Synths & Keys", "Detuned voices around plain chords.",
         { .type = Type::cloud, .decay = 3.5f, .size = 55, .low = 0.8f, .lowCut = 120, .highCut = 9000, .mix = 45, .more = { { kCloudEnsemble, 85 }, { kModDepth, 50 } } });
    add ("Pad Bloom", "Synths & Keys", "The chord opens like a flower after you let go.",
         { .type = Type::bloom, .decay = 5.0f, .size = 70, .low = 0.8f, .lowCut = 120, .mix = 45, .more = { { kBloomTime, 1.2f }, { kBloomHarmonics, 25 } } });
    add ("Synthwave Plate", "Synths & Keys", "Bright, wide, neon.",
         { .type = Type::plate, .decay = 2.8f, .preDelay = 25, .low = 0.6f, .high = 0.8f, .lowCut = 250, .mix = 30, .more = { { kPlateType, gold }, { kWidth, 140 }, { kModDepth, 50 } } });
    add ("Arp Echo Space", "Synths & Keys", "Four heads in the tempo of the song weave between the notes.",
         { .type = Type::tape, .decay = 3.0f, .diffusion = 35, .lowCut = 250, .highCut = 8000, .mix = 32, .more = { { kTapeSync, d2 }, { kTapeHeads, 3 }, { kTapeSpacing, swing } } });
    add ("Piano Concert", "Synths & Keys", "A grand on a real stage.",
         { .type = Type::hall, .decay = 2.3f, .preDelay = 18, .size = 60, .low = 0.9f, .high = 0.5f, .lowCut = 80, .highCut = 10000, .mix = 24, .more = { { kDistance, 40 }, { kModDepth, 12 } } });
    add ("Electric Piano Spring", "Synths & Keys", "Three soft springs under a Rhodes.",
         { .type = Type::spring, .decay = 1.8f, .lowCut = 150, .highCut = 5500, .mix = 26, .more = { { kSpringCount, three }, { kSpringDwell, 15 }, { kSpringTension, 35 } } });
    add ("Bass Sub Safe", "Synths & Keys", "Space on a bass without mud: nothing below 300 Hz reverberates.",
         { .type = Type::chamber, .decay = 1.0f, .size = 40, .low = 0.4f, .lowCut = 300, .highCut = 6000, .mix = 20, .more = { { kDuck, 40 } } });

    //==========================================================================
    add ("Endless Cloud", "Ambient", "No walls, no floor. Two notes are enough for a minute.",
         { .type = Type::cloud, .decay = 18.0f, .size = 90, .diffusion = 90, .low = 0.8f, .lowCut = 90, .highCut = 10000, .mix = 55, .more = { { kCloudHaze, 80 }, { kModDepth, 45 } } });
    add ("Cathedral of Light", "Ambient", "Octaves and fifths stack up to the ceiling.",
         { .type = Type::shimmer, .decay = 9.0f, .size = 85, .low = 0.7f, .lowCut = 150, .mix = 48, .more = { { kShimmerAmount, 60 }, { kShimmerBalance, 40 }, { kShimmerSource, both } } });
    add ("Undertow", "Ambient", "Shimmer downwards: every pass sinks an octave.",
         { .type = Type::shimmer, .decay = 7.0f, .size = 80, .low = 1.0f, .high = 0.4f, .lowCut = 40, .highCut = 6000, .mix = 48, .more = { { kShimmerPitch1, -12 }, { kShimmerBalance, 0 }, { kShimmerAmount, 50 } } });
    add ("Minor Sky", "Ambient", "Shifts by a minor third and a fifth. Play single notes, get chords.",
         { .type = Type::shimmer, .decay = 6.0f, .size = 70, .low = 0.7f, .lowCut = 180, .mix = 45, .more = { { kShimmerPitch1, 3 }, { kShimmerPitch2, 7 }, { kShimmerBalance, 50 }, { kShimmerSource, input }, { kShimmerAmount, 60 } } });
    add ("Monks", "Ambient", "Low voices that sing after you.",
         { .type = Type::choir, .decay = 7.0f, .size = 80, .low = 1.1f, .high = 0.4f, .lowCut = 50, .highCut = 7000, .mix = 26, .more = { { kChoirRegister, bass }, { kChoirVowel, 20 }, { kChoirIntensity, 85 } } });
    add ("Angels Wander", "Ambient", "High voices, and the vowel keeps changing.",
         { .type = Type::choir, .decay = 6.0f, .size = 75, .low = 0.6f, .lowCut = 250, .mix = 46, .more = { { kChoirRegister, soprano }, { kChoirIntensity, 80 }, { kChoirMotion, 85 } } });
    add ("Slow Sunrise", "Ambient", "Takes three seconds to open. Leave room for it.",
         { .type = Type::bloom, .decay = 12.0f, .size = 90, .low = 0.9f, .lowCut = 80, .mix = 55, .more = { { kBloomTime, 2.8f }, { kBloomHarmonics, 45 } } });
    add ("Broken Tape Loop", "Ambient", "Old tape that wobbles and saturates, never quite in step.",
         { .type = Type::tape, .decay = 8.0f, .diffusion = 60, .high = 0.35f, .lowCut = 150, .highCut = 4500, .mix = 28, .more = { { kTapeTime, 780 }, { kTapeSpacing, golden }, { kModDepth, 80 }, { kModRate, 0.35f }, { kDrive, 45 } } });

    //==========================================================================
    add ("Jam Glue", "Jams", "Lightly over the whole jam, so that every player stands in the same room.",
         { .type = Type::room, .decay = 0.6f, .size = 50, .low = 0.6f, .high = 0.6f, .lowCut = 180, .highCut = 12000, .mix = 16, .more = { { kDistance, 40 }, { kModDepth, 5 } } });
    add ("Jam Live Venue", "Jams", "The jam as the tenth row would hear it.",
         { .type = Type::hall, .decay = 1.8f, .preDelay = 15, .size = 65, .low = 0.7f, .high = 0.45f, .lowCut = 140, .highCut = 9000, .mix = 26, .more = { { kHallType, arena }, { kDistance, 45 } } });
    add ("Jam Return Hall", "Jams", "For a return track: only reverb comes out. Send everything into it.",
         { .type = Type::hall, .decay = 2.4f, .preDelay = 25, .size = 60, .low = 0.7f, .lowCut = 180, .highCut = 10000, .mix = 100 });
    add ("Jam Return Plate", "Jams", "The second return: shorter and brighter than the hall.",
         { .type = Type::plate, .decay = 1.4f, .preDelay = 15, .low = 0.6f, .high = 0.6f, .lowCut = 220, .mix = 100 });
    add ("Breakdown Wash", "Jams", "Turn the mix up when the drums drop out.",
         { .type = Type::cloud, .decay = 9.0f, .size = 80, .low = 0.6f, .lowCut = 220, .highCut = 9000, .mix = 50, .more = { { kCloudHaze, 65 }, { kDuck, 25 } } });

    //==========================================================================
    add ("Tail Rewind", "Tails & Effects", "Plays the tail backwards, one bar at a time. Made for capturing.",
         { .type = Type::plate, .decay = 4.0f, .lowCut = 120, .mix = 60, .more = { { kReverse, 1 }, { kReverseSync, d1 } } });
    add ("Reverse Half Notes", "Tails & Effects", "Sucks into every second beat.",
         { .type = Type::hall, .decay = 3.0f, .size = 60, .lowCut = 150, .mix = 50, .more = { { kReverse, 1 }, { kReverseSync, d2 } } });
    add ("Freeze Pad", "Tails & Effects", "Play a chord, press Freeze, play over it. Rich and even, so it holds for ever.",
         { .type = Type::cloud, .decay = 10.0f, .size = 75, .diffusion = 90, .low = 0.8f, .lowCut = 80, .mix = 50, .more = { { kCloudEnsemble, 55 }, { kModDepth, 40 } } });
    add ("Riser Maker", "Tails & Effects", "One hit becomes a three second riser that stops dead.",
         { .type = Type::nonlinear, .decay = 3.0f, .diffusion = 95, .lowCut = 150, .mix = 70, .more = { { kNonlinearShape, ramp }, { kWidth, 160 } } });
    add ("Swoosh Transition", "Tails & Effects", "Comes, passes, goes. On a single cymbal or a word.",
         { .type = Type::nonlinear, .decay = 2.2f, .diffusion = 95, .lowCut = 200, .mix = 65, .more = { { kNonlinearShape, swoosh }, { kWidth, 160 } } });
    add ("Metal Sheet", "Tails & Effects", "A thunder sheet: highs first, then the rest falls down.",
         { .type = Type::plate, .decay = 6.0f, .size = 90, .diffusion = 40, .high = 0.9f, .mix = 45, .more = { { kPlateMetal, 100 }, { kModDepth, 5 } } });
    add ("Dub Throw", "Tails & Effects", "Automate the mix for one word and let it fly away.",
         { .type = Type::tape, .decay = 6.0f, .diffusion = 20, .high = 0.4f, .lowCut = 300, .highCut = 4000, .mix = 38, .more = { { kTapeSync, d4dot }, { kTapeHeads, 0 }, { kDrive, 55 } } });

    return presets;
}
