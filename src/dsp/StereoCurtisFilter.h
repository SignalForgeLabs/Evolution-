#pragma once

#include "DspUtils.h"
#include <algorithm>
#include <cmath>

namespace dsp {

struct ZDFCurtisFilter {
    float s[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
    float g = 0.1f;
    float k = 0.0f; // 0.0 .. 4.05 (self-oscillation near 3.9 - 4.0)
    float sampleRate = 96000.0f;

    void setSampleRate(float sr) noexcept { sampleRate = std::max(sr, 1.0f); }

    void reset() noexcept {
        s[0] = s[1] = s[2] = s[3] = 0.0f;
    }

    inline void setParams(float cutoffHz, float resonance01) noexcept {
        cutoffHz = std::clamp(cutoffHz, 20.0f, sampleRate * 0.45f);
        const float wd = kPi * cutoffHz / sampleRate;
        g = std::tan(wd);
        // Slightly exceed 4.0f to guarantee crisp self-oscillation even with tanh damping
        k = std::clamp(resonance01, 0.0f, 1.0f) * 4.05f;
    }

    // 4-pole (24 dB/oct) or 2-pole (12 dB/oct) Zero-Delay Feedback solve
    inline float process(float x, bool is4Pole) noexcept {
        const float G  = g / (1.0f + g);
        const float G2 = G * G;
        const float G3 = G2 * G;
        const float G4 = G2 * G2;

        // Predict zero-delay feedback state S
        const float S = G3 * s[0] + G2 * s[1] + G * s[2] + s[3];
        const float u = (x - k * S) / (1.0f + k * G4);

        // Soft-clip input to the ladder for Curtis-style warmth
        float v = fastTanh(u);

        // 4 cascaded TPT 1-pole integrators with gentle inter-stage saturation & anti-denormal FTZ
        float y[4];
        for (int i = 0; i < 4; ++i) {
            const float vn = (v - s[i]) * G;
            y[i] = vn + s[i];
            s[i] = flushDenormal(y[i] + vn);
            v = fastTanh(y[i]);
        }

        return is4Pole ? y[3] : y[1];
    }
};

struct StereoCurtisFilter {
    ZDFCurtisFilter lpfL, lpfR;

    void setSampleRate(float sr) noexcept {
        lpfL.setSampleRate(sr);
        lpfR.setSampleRate(sr);
    }

    void reset() noexcept {
        lpfL.reset();
        lpfR.reset();
    }

    // splitSemitones offsets L down and R up (e.g., -12 to +12 semitones) for wide stereo imaging
    inline StereoSample process(StereoSample in, float cutoffHz, float splitSemitones,
                                float resonance01, bool is4Pole) noexcept {
        const float ratio = std::pow(2.0f, splitSemitones / 12.0f);
        lpfL.setParams(cutoffHz / ratio, resonance01);
        lpfR.setParams(cutoffHz * ratio, resonance01);
        return {
            lpfL.process(in.L, is4Pole),
            lpfR.process(in.R, is4Pole)
        };
    }
};

} // namespace dsp
