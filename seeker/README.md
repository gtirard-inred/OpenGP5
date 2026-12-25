# Seeker — tempo-synced step filter for bass

A resonant filter that steps through 2 to 8 cutoff frequencies, one step per
rhythmic subdivision, in sync with the tempo. On a sustained bass note it
produces a rhythmic, arpeggio-like line. Same family as the Z.Vex Seek-Wah
and the Line 6 HX "Seeker" block.

## Files

- `Seeker.h`: the whole effect in one header (filter, tempo logic, parameters).
- `example.cpp`: minimal usage example (`g++ -std=c++17 -O2 example.cpp`).

## Integration

```cpp
#include "Seeker.h"

seeker::Seeker fx;
fx.Init(sampleRate);          // once, or when the sample rate changes
fx.bpm = globalTempo;         // parameters can change between blocks
fx.Process(buffer, nFrames);  // mono, in place, any block size
fx.Restart();                 // optional: re-align the pattern (tap tempo, clock start)
```

The code is designed for embedded targets:

- single-precision float only;
- no heap allocation and no exceptions;
- no dependencies beyond `<cmath>`.

Per sample, the cost is:

- one 2-pole TPT state-variable filter;
- a `tanf`/`expf` coefficient update every 8 samples.

## Parameters

| Parameter | Range | Default | Notes |
|---|---|---|---|
| `steps` | 2 … 8 | 7 | Length of the pattern |
| `bpm` | 50 … 240 | 94 | Ideally driven by the global tempo |
| `subdiv` | Quarter, Eighth, Eighth triplet, Sixteenth | Eighth triplet | One step per subdivision |
| `q` | 0 … 1 | 0.87 | Resonance (maps to Q 0.7 … ~12.7) |
| `minHz` | 40 … 2000 | 155 | Cutoff of the lowest step |
| `maxHz` | 500 … 8000 | 4600 | Cutoff of the highest step |
| `mix` | 0 … 1 | 1 | Dry/wet |
| `levelDb` | −24 … +24 | 0 | Output level |
| `glideMs` | fixed | 5 | Smoothing between steps; set it as a fixed internal value |
| `mode` | LowPass / BandPass | LowPass | LowPass sounds best on bass |
| `pattern[8]` | 0 … 1 each | see code | Step heights on a log scale between `minHz` and `maxHz` |

The defaults are the settings I use on a song at 94 BPM.

At high resonance, the low-pass peak can raise the output level by a few dB.
A ceiling or a lower default level may be useful.

## Bass-specific tip

In my plugin I put the Seeker after a crossover: below about 370 Hz the signal
stays clean, and only the upper band goes through a fuzz and then the Seeker.
The low end stays solid while the pattern stays clearly audible. Without a
drive before it, the Seeker needs a higher output level to be heard over the
dry lows.
