# Presets

63 factory presets. The mix is set for a plugin on the track itself. On a return track, set Mix to 100 % and close the padlock next to it: then it stays there whatever preset you load.

Loading a preset never lets go of a frozen tail, and what still rings from the old sound fades out by itself.

## Vocals

| Preset | |
|---|---|
| **Vocal Plate** | The classic: bright, dense, right behind the voice. Pre-delay keeps the words clear. |
| **Vocal Plate Dark** | An old, dark plate for voices that are already bright. |
| **Vocal Gold** | Silky highs that float above a dense mix. |
| **Vocal Chamber** | A hard room next to the studio with one speaker in it, as on old soul records. |
| **Vocal Close Room** | Takes the booth off a dry voice. You miss it when it is gone. |
| **Vocal Ballad Hall** | Long and smooth. Steps back while the voice sings and fills the gaps. |
| **Vocal Ducked Wash** | Big between the phrases, almost gone during them. |
| **Vocal Slap Room** | One quick echo that turns into a room. Rockabilly and lo-fi. |
| **Backing Vocal Choir** | Turns two backing voices into a crowd. |

## Talk & Comedy

| Preset | |
|---|---|
| **Comedy Club** | A small, full club: short, soft walls. Puts a dry skit on a stage. |
| **Stadium Announcer** | The voice comes back from the far stand. |
| **Bathroom Bit** | Tiles, everywhere tiles. |
| **Church Sermon** | Speak slowly. |
| **Voice of God** | Dark, huge, and an octave of thunder below. |
| **Dream Sequence** | Backwards, wobbly, unreal. |

## Drums

| Preset | |
|---|---|
| **Drum Room** | A good live room around a dry kit or e-drums. |
| **Drum Room Crushed** | The room mics through an angry compressor. |
| **Snare Plate** | Short and bright, for a snare that needs length. |
| **Snare Gated 80s** | The big burst that stops dead. Decay sets the length of the gate. |
| **Snare Reverse** | Swells up behind every hit. |
| **Snare Spring** | Dub snare: one spring, hit hard. |
| **Toms Arena** | Long, low and heavy for fills. |
| **E-Drums Get a Room** | On the stereo out of an electronic kit, so it sounds played, not triggered. |
| **Warehouse Kit** | Concrete, high ceiling, door open. |
| **Percussion Pulses** | Every hit gets a pumping burst behind it. |

## Guitars

| Preset | |
|---|---|
| **Amp Spring** | The tank in the bottom of a tube combo. |
| **Surf Drip** | Wet, splashy and proud of it. Play short notes. |
| **Clean Guitar Room** | A cab in a wooden room, mic two steps back. |
| **Lead Guitar Plate** | Sustain for solos. Ducks while you play fast. |
| **Volume Pedal** | Every note fades in by itself, the pick disappears. |
| **Swell Behind** | Dry guitar in front, a pad that rises behind it. |
| **Shimmer Guitar** | The octave that climbs out of slow chords. |
| **Tape Rhythm Guitar** | Dotted eighths that smear into space, in the tempo of the song. |
| **Fuzz Wall** | The tail itself is distorted. Shoegaze. |
| **Acoustic Air** | Just some air around a dry DI or a close mic. |

## Synths & Keys

| Preset | |
|---|---|
| **Synth Wide Hall** | Puts a mono synth on both sides. |
| **String Machine** | Detuned voices around plain chords. |
| **Pad Bloom** | The chord opens like a flower after you let go. |
| **Synthwave Plate** | Bright, wide, neon. |
| **Arp Echo Space** | Four heads in the tempo of the song weave between the notes. |
| **Piano Concert** | A grand on a real stage. |
| **Electric Piano Spring** | Three soft springs under a Rhodes. |
| **Bass Sub Safe** | Space on a bass without mud: nothing below 300 Hz reverberates. |

## Ambient

| Preset | |
|---|---|
| **Endless Cloud** | No walls, no floor. Two notes are enough for a minute. |
| **Cathedral of Light** | Octaves and fifths stack up to the ceiling. |
| **Undertow** | Shimmer downwards: every pass sinks an octave. |
| **Minor Sky** | Shifts by a minor third and a fifth. Play single notes, get chords. |
| **Monks** | Low voices that sing after you. |
| **Angels Wander** | High voices, and the vowel keeps changing. |
| **Slow Sunrise** | Takes three seconds to open. Leave room for it. |
| **Broken Tape Loop** | Old tape that wobbles and saturates, never quite in step. |

## Jams

| Preset | |
|---|---|
| **Jam Glue** | Lightly over the whole jam, so that every player stands in the same room. |
| **Jam Live Venue** | The jam as the tenth row would hear it. |
| **Jam Return Hall** | For a return track: only reverb comes out. Send everything into it. |
| **Jam Return Plate** | The second return: shorter and brighter than the hall. |
| **Breakdown Wash** | Turn the mix up when the drums drop out. |

## Tails & Effects

| Preset | |
|---|---|
| **Tail Rewind** | Plays the tail backwards, one bar at a time. Made for capturing. |
| **Reverse Half Notes** | Sucks into every second beat. |
| **Freeze Pad** | Play a chord, press Freeze, play over it. Rich and even, so it holds for ever. |
| **Riser Maker** | One hit becomes a three second riser that stops dead. |
| **Swoosh Transition** | Comes, passes, goes. On a single cymbal or a word. |
| **Metal Sheet** | A thunder sheet: highs first, then the rest falls down. |
| **Dub Throw** | Automate the mix for one word and let it fly away. |

## Your own

Save, rename, delete, export and import from the menu next to the preset name. An export is one JSON file; drop it on the window to import it. Import never overwrites a preset and never changes the sound that is playing.

## Code

Add a factory preset to `source/presets/FactoryPresets.cpp`. `PresetSoundTests` plays it drums, a voice or chords, chosen by category, and checks that the reverb is audible and does not drown the track. The shared preset code is `pfs::PresetLibrary` in `libs/pfs-core`.
