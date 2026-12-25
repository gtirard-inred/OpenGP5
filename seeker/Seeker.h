// Seeker.h — tempo-synced step filter ("Seeker") for bass
//
// A resonant filter that jumps between 2 to 8 cutoff frequencies following a
// pattern, one step per rhythmic subdivision. It chops a sustained bass note
// into a rhythmic, arpeggio-like line (same idea as the Z.Vex Seek-Wah or the
// Line 6 HX "Seeker" block).
//
// Single self-contained header:
//   - float only (single-precision FPU friendly, e.g. Cortex-M7)
//   - no heap allocation, no exceptions, no external dependencies
//   - mono, in-place block processing, any block size
//
// Author: Guillaume Tirard, 2026.
#pragma once
#include <cmath>
#include <cstddef>

namespace seeker {

constexpr float kPi = 3.14159265358979f;

// ---------------------------------------------------------------------------
// Rhythmic subdivision: number of steps per beat (quarter note).
enum class Subdiv { Quarter = 0, Eighth, EighthTriplet, Sixteenth };

inline float NotesPerBeat(Subdiv s) {
    switch (s) {
        case Subdiv::Quarter:       return 1.f;
        case Subdiv::Eighth:        return 2.f;
        case Subdiv::EighthTriplet: return 3.f;
        case Subdiv::Sixteenth:     return 4.f;
    }
    return 1.f;
}

// ---------------------------------------------------------------------------
// TPT state-variable filter (Zavalishin topology). Stays stable when the
// cutoff is modulated very fast, which a step filter needs.
struct Svf {
    float ic1 = 0.f, ic2 = 0.f;
    float k = 1.414f, a1 = 0.f, a2 = 0.f, a3 = 0.f;

    // fc in Hz, q = quality factor (0.5 … 20), sr = sample rate
    void Set(float fc, float q, float sr) {
        const float nyq = 0.49f * sr;
        if (fc > nyq) fc = nyq;
        if (fc < 10.f) fc = 10.f;
        const float g = tanf(kPi * fc / sr);
        k  = 1.f / q;
        a1 = 1.f / (1.f + g * (g + k));
        a2 = g * a1;
        a3 = g * a2;
    }

    void Reset() { ic1 = ic2 = 0.f; }

    inline void Tick(float x, float& lp, float& bp, float& hp) {
        const float v3 = x - ic2;
        const float v1 = a1 * ic1 + a2 * v3;
        const float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.f * v1 - ic1;
        ic2 = 2.f * v2 - ic2;
        lp = v2;
        bp = v1;
        hp = x - k * v1 - v2;
    }
};

// ---------------------------------------------------------------------------
class Seeker {
public:
    enum class Mode { LowPass, BandPass };

    static constexpr int kMaxSteps = 8;

    // ---- Parameters (can be changed at any time, even between blocks) ----
    // Defaults = the settings used on the song this was designed for.
    int    steps   = 7;                       // number of steps, 2 … 8
    float  bpm     = 94.f;                    // tempo, 50 … 240
    Subdiv subdiv  = Subdiv::EighthTriplet;   // one step per subdivision
    float  q       = 0.87f;                   // resonance, 0 … 1
    float  minHz   = 155.f;                   // cutoff of the lowest step
    float  maxHz   = 4600.f;                  // cutoff of the highest step
    float  mix     = 1.f;                     // 0 = dry, 1 = 100 % filtered
    float  levelDb = 0.f;                     // output gain
    float  glideMs = 5.f;                     // smoothing between steps (avoids clicks)
    Mode   mode    = Mode::LowPass;

    // Height of each step between 0 (minHz) and 1 (maxHz), on a log scale.
    float pattern[kMaxSteps] = {0.15f, 0.85f, 0.45f, 1.0f, 0.3f, 0.7f, 0.55f, 0.9f};

    void Init(float sampleRate) {
        sr_ = sampleRate;
        svf_.Reset();
        phase_ = 0.f;
        step_ = 0;
        curLog_ = TargetLog(0);
        ctr_ = 0;
        UpdateFilter();
    }

    // Step rate in steps per second, from tempo and subdivision.
    float RateHz() const { return (bpm < 20.f ? 20.f : bpm) / 60.f * NotesPerBeat(subdiv); }

    // Re-align the pattern on its first step (tap tempo, footswitch, MIDI clock start…).
    void Restart() { phase_ = 0.f; step_ = 0; }

    // In-place mono processing.
    void Process(float* buf, size_t n) {
        const float gain   = powf(10.f, levelDb / 20.f);
        const float inc    = RateHz() / sr_;
        const float glide  = 1.f - expf(-1000.f / (glideMs * sr_ + 1.f));
        const int   nSteps = steps < 2 ? 2 : (steps > kMaxSteps ? kMaxSteps : steps);

        for (size_t i = 0; i < n; ++i) {
            phase_ += inc;
            if (phase_ >= 1.f) {
                phase_ -= 1.f;
                step_ = (step_ + 1) % nSteps;
            }
            if (step_ >= nSteps) step_ = 0;

            // exponential glide towards the current step's cutoff (log domain)
            curLog_ += (TargetLog(step_) - curLog_) * glide;

            // update coefficients every 8 samples (tanf is the costly part)
            if ((ctr_++ & 7) == 0) UpdateFilter();

            float lp, bp, hp;
            const float x = buf[i];
            svf_.Tick(x, lp, bp, hp);
            const float wet = (mode == Mode::BandPass) ? bp * svf_.k   // unity-gain peak
                                                       : lp;
            buf[i] = gain * ((1.f - mix) * x + mix * wet);
        }
    }

private:
    float TargetLog(int s) const {
        const float lo = logf(minHz), hi = logf(maxHz);
        return lo + (hi - lo) * pattern[s];
    }
    void UpdateFilter() {
        const float Q = 0.7f + q * q * 12.f;   // resonance 0 → Q 0.7 ; 1 → Q ~12.7
        svf_.Set(expf(curLog_), Q, sr_);
    }

    Svf      svf_;
    float    sr_ = 48000.f;
    float    phase_ = 0.f;
    int      step_ = 0;
    float    curLog_ = 0.f;
    unsigned ctr_ = 0;
};

} // namespace seeker
