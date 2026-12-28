# How the reverbs work

Everything is computed, there are no recordings of rooms inside. All types run without latency.

## The tank

Room, Chamber, Hall, Shimmer, Bloom, Cloud, Choir and Swell share one core: sixteen delay loops of different length that all feed each other through a Hadamard matrix. That mix keeps the energy exactly, so the loss in each loop alone decides how long the tail lasts, and it can be worked out from Decay: `10^(-3 × loop length / decay)`. A low and a high shelf in each loop give lows and highs their own decay. Each loop holds an allpass filter that multiplies the echoes, and its length moves slowly, which keeps the tail from ringing.

What sits in front of the tank makes the difference:

- **Room, Chamber, Hall:** early reflections as many single taps, then a diffuser. Distance fades between the two
- **Shimmer:** two pitch shifters, on the input, inside the loops, or both
- **Bloom:** a long, slow diffuser that spreads the start; octave and fifth on request
- **Cloud:** stronger diffusion, detuned voices and an octave
- **Choir:** five moving resonances per voice, tuned to the vowels of bass, tenor, alto and soprano
- **Swell:** an envelope that starts again with each note, in front of everything

## The others

- **Plate:** two crossed loops with allpasses after Jon Dattorro (1997). A chain of short allpasses in front lets highs arrive before lows, as in a steel sheet
- **Spring:** long chains of allpasses that smear each echo into a chirp, once for the lows up to about 4 kHz and once, quieter, for what is above. Dwell saturates on the way in
- **Tape:** a delay with up to four heads, wow and flutter, saturation and a filter in the loop, followed by a diffuser
- **Nonlinear:** 192 taps under an envelope that you choose. It ends when the envelope does

## Freeze and Infinite

The loss in the loops goes to exactly 1 and the modulation stops, so nothing fades and nothing drifts. Freeze closes the input. Infinite leaves it open and, once the tank is full, turns down what is in there to make room. Spring and Nonlinear cannot hold a tail, so a separate tank takes over from them. Both hold everything that sounds, also the tail of a type you have just left.

## Mix

Up to 50 % the dry signal stays exactly as it is and the reverb comes up. Above, the reverb stays and the dry signal fades out.

## Drive

An anti-aliased tanh curve, with the gain taken back afterwards by half (in dB), so that quiet tails come up and loud ones flatten.
