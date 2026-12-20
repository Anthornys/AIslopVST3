#include <iostream>
#include <cmath>
#include <vector>
#include <cassert>
#include "Source/DSP/GojiraSignalChain.h"

using namespace leviathan::dsp;

struct Stats {
    float peak = 0.0f;
    double rms = 0.0;
    bool hasBad = false;
};

static Stats runTest(GojiraSignalChain& chain, const ChainParameters& p, double sampleRate, int numSamples, bool silent = false) {
    chain.applyParameters(p);
    Stats st;
    double sumSq = 0.0;
    for (int i = 0; i < numSamples; ++i) {
        float x = 0.0f;
        if (!silent) {
            const double t = static_cast<double>(i) / sampleRate;
            // Synthetic Drop-D power chord DI (D2 = 73.42 Hz, A2 = 110 Hz, D3 = 146.83 Hz)
            x = 0.18f * std::sin(2.0 * kPi * 73.42 * t)
              + 0.12f * std::sin(2.0 * kPi * 110.00 * t)
              + 0.08f * std::sin(2.0 * kPi * 146.83 * t)
              + 0.04f * std::sin(2.0 * kPi * 293.66 * t);
            // Palm mute envelope
            const double env = std::exp(-std::fmod(t, 0.25) * 8.0);
            x *= static_cast<float>(env);
        }
        float l = x, r = x;
        chain.processStereoSample(l, r);
        if (!std::isfinite(l) || !std::isfinite(r)) st.hasBad = true;
        st.peak = std::max(st.peak, std::max(std::abs(l), std::abs(r)));
        sumSq += 0.5 * (l * l + r * r);
    }
    st.rms = std::sqrt(sumSq / std::max(1, numSamples));
    return st;
}

int main() {
    constexpr double sr = 48000.0;
    GojiraSignalChain chain;
    chain.prepare(sr);

    ChainParameters tight;
    auto s1 = runTest(chain, tight, sr, 48000);
    std::cout << "[Lead Tight] Peak=" << s1.peak << " RMS=" << s1.rms << " Bad=" << s1.hasBad << "\n";
    assert(!s1.hasBad && s1.peak > 0.05f && s1.peak <= 1.0f);

    ChainParameters pitchFx = tight;
    pitchFx.pitchEnabled = true;
    pitchFx.pitchSemitones = 12.0f;
    pitchFx.pitchMix = 0.4f;
    pitchFx.chorusEnabled = true;
    pitchFx.delayEnabled = true;
    pitchFx.reverbEnabled = true;
    auto s2 = runTest(chain, pitchFx, sr, 48000);
    std::cout << "[Lead+Pitch+FX] Peak=" << s2.peak << " RMS=" << s2.rms << " Bad=" << s2.hasBad << "\n";
    assert(!s2.hasBad && s2.peak > 0.05f && s2.peak <= 1.0f);

    ChainParameters clean = tight;
    clean.ampChannel = 0;
    clean.odEnabled = false;
    clean.ampGain = 0.35f;
    clean.chorusEnabled = true;
    clean.delayEnabled = true;
    clean.reverbEnabled = true;
    auto s3 = runTest(chain, clean, sr, 48000);
    std::cout << "[Clean Ambient] Peak=" << s3.peak << " RMS=" << s3.rms << " Bad=" << s3.hasBad << "\n";
    assert(!s3.hasBad && s3.peak > 0.01f && s3.peak <= 1.0f);

    // Silence test for gate release
    chain.reset();
    auto s4 = runTest(chain, tight, sr, 24000, true);
    std::cout << "[Gate Silence] Peak=" << s4.peak << " RMS=" << s4.rms << " Bad=" << s4.hasBad << "\n";
    assert(!s4.hasBad && s4.peak < 1e-4f);

    std::cout << "ALL DSP TESTS PASSED!\n";
    return 0;
}
