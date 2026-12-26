#pragma once

#include "DspUtils.h"
#include <algorithm>
#include <cmath>

namespace dsp {

struct ZDFCurtisFilter {
    float s[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
    float g = 0.1f;
    float G = 0.0909f;
    float G2 = 0.0f, G3 = 0.0f, G4 = 0.0f;
    float k = 0.0f; // 0.0 .. 4.05 (self-oscillation near 3.9 - 4.0)
    float invDenom = 1.0f;
    float lastCutoffHz = -1.0f;
    float lastRes01 = -1.0f;
    float sampleRate = 96000.0f;

    void setSampleRate(float sr) noexcept {
        sampleRate = std::max(sr, 1.0f);
        lastCutoffHz = -1.0f;
        lastRes01 = -1.0f;
    }

    void reset() noexcept {
        s[0] = s[1] = s[2] = s[3] = 0.0f;
        lastCutoffHz = -1.0f;
        lastRes01 = -1.0f;
    }

    inline void setParams(float cutoffHz, float resonance01) noexcept {
        cutoffHz = std::clamp(cutoffHz, 20.0f, sampleRate * 0.45f);
        resonance01 = std::clamp(resonance01, 0.0f, 1.0f);

        const bool cutChanged = std::fabs(cutoffHz - lastCutoffHz) > 0.05f;
        const bool resChanged = std::fabs(resonance01 - lastRes01) > 1e-4f;
        if (!cutChanged && !resChanged)
            return;

        if (cutChanged) {
            lastCutoffHz = cutoffHz;
            const float wd = kPi * cutoffHz / sampleRate;
            g = std::tan(wd);
            G = g / (1.0f + g);
            G2 = G * G;
            G3 = G2 * G;
            G4 = G2 * G2;
        }
        if (resChanged) {
            lastRes01 = resonance01;
            // Slightly exceed 4.0f to guarantee crisp self-oscillation even with tanh damping
            k = resonance01 * 4.05f;
        }
        invDenom = 1.0f / (1.0f + k * G4);
    }

    // 4-pole (24 dB/oct) or 2-pole (12 dB/oct) Zero-Delay Feedback solve
    inline float process(float x, bool is4Pole) noexcept {
        // Predict zero-delay feedback state S
        const float S = G3 * s[0] + G2 * s[1] + G * s[2] + s[3];
        const float u = (x - k * S) * invDenom;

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
    float lastSplitSemi = -999.0f;
    float lastSplitRatio = 1.0f;
    float lastInvSplitRatio = 1.0f;

    void setSampleRate(float sr) noexcept {
        lpfL.setSampleRate(sr);
        lpfR.setSampleRate(sr);
        lastSplitSemi = -999.0f;
    }

    void reset() noexcept {
        lpfL.reset();
        lpfR.reset();
        lastSplitSemi = -999.0f;
    }

    // splitSemitones offsets L down and R up (e.g., -12 to +12 semitones) for wide stereo imaging
    inline StereoSample process(StereoSample in, float cutoffHz, float splitSemitones,
                                float resonance01, bool is4Pole) noexcept {
        if (std::fabs(splitSemitones - lastSplitSemi) > 1e-4f) {
            lastSplitSemi = splitSemitones;
            lastSplitRatio = std::pow(2.0f, splitSemitones * (1.0f / 12.0f));
            lastInvSplitRatio = 1.0f / lastSplitRatio;
        }
        lpfL.setParams(cutoffHz * lastInvSplitRatio, resonance01);
        lpfR.setParams(cutoffHz * lastSplitRatio, resonance01);
        return {
            lpfL.process(in.L, is4Pole),
            lpfR.process(in.R, is4Pole)
        };
    }
};

} // namespace dsp
