#pragma once

#include <vector>
#include <cmath>
#include <algorithm>
#include <atomic>

namespace leviathan::dsp {

// Low-CPU McLeod-style NSDF autocorrelation pitch detector tuned for electric guitar (55 Hz - 1050 Hz).
// Picks the first strong peak above 90% of global max to avoid sub-harmonic / octave-down errors.
class GuitarTuner {
public:
    void prepare(double sampleRate) noexcept {
        sampleRate_ = std::max(8000.0, sampleRate);
        bufferSize_ = 2048;
        buffer_.assign(static_cast<size_t>(bufferSize_), 0.0f);
        nsdf_.assign(static_cast<size_t>(bufferSize_ / 2 + 2), 0.0);
        writePos_ = 0;
        reset();
    }

    void reset() noexcept {
        std::fill(buffer_.begin(), buffer_.end(), 0.0f);
        writePos_ = 0;
        detectedFreqHz_.store(0.0f, std::memory_order_relaxed);
    }

    inline void pushSample(float x) noexcept {
        if (buffer_.empty()) return;
        buffer_[static_cast<size_t>(writePos_)] = x;
        writePos_++;
        if (writePos_ >= bufferSize_) {
            writePos_ = 0;
            detectPitch();
        }
    }

    float getFrequencyHz() const noexcept {
        return detectedFreqHz_.load(std::memory_order_relaxed);
    }

private:
    void detectPitch() noexcept {
        double energy = 0.0;
        for (int i = 0; i < bufferSize_; ++i) {
            const double s = buffer_[static_cast<size_t>(i)];
            energy += s * s;
        }
        const double rms = std::sqrt(energy / bufferSize_);
        if (rms < 0.008) {
            detectedFreqHz_.store(0.0f, std::memory_order_relaxed);
            return;
        }

        const int minLag = std::max(16, static_cast<int>(sampleRate_ / 1050.0));
        const int maxLag = std::min(bufferSize_ / 2, static_cast<int>(sampleRate_ / 55.0));

        double maxPeak = 0.0;
        for (int lag = minLag; lag <= maxLag; ++lag) {
            double ac = 0.0;
            double m = 0.0;
            const int limit = bufferSize_ - lag;
            for (int i = 0; i < limit; i += 2) {
                const double a = buffer_[static_cast<size_t>(i)];
                const double b = buffer_[static_cast<size_t>(i + lag)];
                ac += a * b;
                m += a * a + b * b;
            }
            const double val = (m > 1e-12) ? (2.0 * ac / m) : 0.0;
            nsdf_[static_cast<size_t>(lag)] = val;
            if (val > maxPeak) maxPeak = val;
        }

        if (maxPeak < 0.65) return;

        // First local maximum above 90% of global max gives the true fundamental
        const double thresh = maxPeak * 0.90;
        int bestLag = -1;
        for (int lag = minLag + 1; lag < maxLag; ++lag) {
            const double yL = nsdf_[static_cast<size_t>(lag - 1)];
            const double yC = nsdf_[static_cast<size_t>(lag)];
            const double yR = nsdf_[static_cast<size_t>(lag + 1)];
            if (yC >= thresh && yC >= yL && yC >= yR) {
                bestLag = lag;
                break;
            }
        }

        if (bestLag > minLag && bestLag < maxLag) {
            const double yL = nsdf_[static_cast<size_t>(bestLag - 1)];
            const double yC = nsdf_[static_cast<size_t>(bestLag)];
            const double yR = nsdf_[static_cast<size_t>(bestLag + 1)];
            const double denom = (yL - 2.0 * yC + yR);
            double shift = 0.0;
            if (std::abs(denom) > 1e-9) {
                shift = std::clamp(0.5 * (yL - yR) / denom, -0.5, 0.5);
            }
            const double freq = sampleRate_ / (static_cast<double>(bestLag) + shift);
            detectedFreqHz_.store(static_cast<float>(freq), std::memory_order_relaxed);
        }
    }

    double sampleRate_ = 48000.0;
    int bufferSize_ = 2048;
    int writePos_ = 0;
    std::vector<float> buffer_;
    std::vector<double> nsdf_;
    std::atomic<float> detectedFreqHz_{0.0f};
};

} // namespace leviathan::dsp
