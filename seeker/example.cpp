// Minimal usage example: g++ -std=c++17 -O2 example.cpp -o example
#include "Seeker.h"
#include <cstdio>

int main() {
    seeker::Seeker fx;
    fx.Init(48000.f);
    fx.bpm = 120.f;                              // e.g. from the global tempo
    fx.subdiv = seeker::Subdiv::Sixteenth;

    float block[48];
    float peak = 0.f;
    for (int b = 0; b < 1000; ++b) {             // 1 s of a 41.2 Hz sawtooth (low E)
        for (int i = 0; i < 48; ++i) {
            const int t = b * 48 + i;
            block[i] = 0.5f * (2.f * (t * 41.2f / 48000.f - (int)(t * 41.2f / 48000.f)) - 1.f);
        }
        fx.Process(block, 48);                   // in place, any block size
        for (float s : block) peak = s > peak ? s : (-s > peak ? -s : peak);
    }
    std::printf("Rate: %.2f steps/s, output peak: %.3f\n", fx.RateHz(), peak);
}
