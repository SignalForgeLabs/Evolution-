#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>

namespace dsp {

inline constexpr float kPi = 3.14159265358979323846f;
inline constexpr float kTwoPi = 6.28318530717958647692f;

struct StereoSample {
    float L = 0.0f;
    float R = 0.0f;

    inline StereoSample operator+(const StereoSample& o) const noexcept { return { L + o.L, R + o.R }; }
    inline StereoSample operator-(const StereoSample& o) const noexcept { return { L - o.L, R - o.R }; }
    inline StereoSample operator*(float s) const noexcept { return { L * s, R * s }; }
    inline StereoSample& operator+=(const StereoSample& o) noexcept {
        L += o.L;
        R += o.R;
        return *this;
    }
};

// Fast branch-minimal Padé [3/3] approximant for tanh(x), clamped for stability
inline float fastTanh(float x) noexcept {
    x = std::clamp(x, -3.0f, 3.0f);
    const float x2 = x * x;
    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}

// Guard against NaN / Inf escaping to the DAW bus or speakers
inline float sanitizeAudio(float x) noexcept {
    return std::isfinite(x) ? x : 0.0f;
}

// Explicit flush-to-zero guard for filter integrators & feedback accumulators
inline float flushDenormal(float x) noexcept {
    return (std::fabs(x) < 1e-20f) ? 0.0f : x;
}

inline float midiNoteToHz(float midiNote) noexcept {
    return 440.0f * std::pow(2.0f, (midiNote - 69.0f) / 12.0f);
}

inline float softLimit(float x) noexcept {
    return fastTanh(x);
}

// 1-pole exponential parameter smoother (zero allocations)
struct OnePoleSmoother {
    float value = 0.0f;
    float coeff = 0.01f;

    void setTimeMs(float ms, float sampleRate) noexcept {
        const float samples = std::max(1.0f, sampleRate * ms * 0.001f);
        coeff = 1.0f - std::exp(-1.0f / samples);
    }

    void reset(float v) noexcept { value = v; }

    inline float process(float target) noexcept {
        value += coeff * (target - value);
        return value;
    }
};

// First-order DC blocker
struct DCBlocker {
    float x1 = 0.0f;
    float y1 = 0.0f;
    float R = 0.995f;

    void setSampleRate(float sr) noexcept {
        R = std::clamp(1.0f - (2.0f * kPi * 10.0f / std::max(sr, 1.0f)), 0.9f, 0.9999f);
    }

    void reset() noexcept { x1 = y1 = 0.0f; }

    inline float process(float x) noexcept {
        const float y = x - x1 + R * y1;
        x1 = x;
        y1 = y;
        return y;
    }
};

// Simple 1-pole low-pass damping filter
struct OnePoleLPF {
    float z = 0.0f;
    float a = 0.5f;

    void setCutoff(float hz, float sr) noexcept {
        const float clamped = std::clamp(hz, 20.0f, sr * 0.48f);
        a = 1.0f - std::exp(-kTwoPi * clamped / std::max(sr, 1.0f));
    }

    void reset() noexcept { z = 0.0f; }

    inline float process(float x) noexcept {
        z += a * (x - z);
        return z;
    }
};

// Simple 1-pole high-pass filter (for digital HPF after Curtis LPF)
struct OnePoleHPF {
    float z = 0.0f;
    float a = 0.0f;

    void setCutoff(float hz, float sr) noexcept {
        const float clamped = std::clamp(hz, 15.0f, sr * 0.45f);
        a = 1.0f - std::exp(-kTwoPi * clamped / std::max(sr, 1.0f));
    }

    void reset() noexcept { z = 0.0f; }

    inline float process(float x) noexcept {
        z += a * (x - z);
        return x - z;
    }
};

// Power-of-2 ring buffer delay line with 4-point Cubic Hermite interpolation
template <std::size_t MaxSize>
struct FractionalDelay {
    static_assert((MaxSize & (MaxSize - 1)) == 0, "MaxSize must be a power of 2");
    static constexpr std::size_t kMask = MaxSize - 1;

    std::array<float, MaxSize> buf{};
    std::size_t writeIdx = 0;

    void reset() noexcept {
        buf.fill(0.0f);
        writeIdx = 0;
    }

    inline void write(float x) noexcept {
        buf[writeIdx] = x;
        writeIdx = (writeIdx + 1) & kMask;
    }

    inline float read(float delaySamples) const noexcept {
        const float clamped = std::clamp(delaySamples, 1.0f, static_cast<float>(MaxSize - 4));
        const std::size_t intPart = static_cast<std::size_t>(clamped);
        const float frac = clamped - static_cast<float>(intPart);

        // Read indices around the fractional point (backward from writeIdx)
        const std::size_t i0 = (writeIdx - intPart + 1) & kMask;
        const std::size_t i1 = (writeIdx - intPart) & kMask;
        const std::size_t i2 = (writeIdx - intPart - 1) & kMask;
        const std::size_t i3 = (writeIdx - intPart - 2) & kMask;

        const float y0 = buf[i0];
        const float y1 = buf[i1];
        const float y2 = buf[i2];
        const float y3 = buf[i3];

        // Cubic Hermite (Catmull-Rom)
        const float c0 = y1;
        const float c1 = 0.5f * (y2 - y0);
        const float c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
        const float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
        return ((c3 * frac + c2) * frac + c1) * frac + c0;
    }
};

// Deterministic fast PRNG (xorshift32) for noise / analog slop / S&H
struct FastRandom {
    uint32_t state = 0x12345678u;

    void seed(uint32_t s) noexcept {
        state = (s == 0u) ? 0x12345678u : s;
    }

    inline float nextFloatBipolar() noexcept {
        uint32_t x = state;
        x ^= x << 13;
        x ^= x >> 17;
        x ^= x << 5;
        state = x;
        return static_cast<float>(static_cast<int32_t>(x)) * (1.0f / 2147483648.0f);
    }

    inline float nextFloat01() noexcept {
        return 0.5f * (nextFloatBipolar() + 1.0f);
    }
};

} // namespace dsp
