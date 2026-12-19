#pragma once

#include "DspUtils.h"
#include <algorithm>

namespace dsp {

// Per-voice 3-tap stereo delay with 65536-sample power-of-2 buffers,
// Hermite interpolation, damping LPF, DC blocker, soft-clipped feedback,
// and stereo cross-feed / hard ping-pong modes.
struct MultiTapPingPongDelay {
    static constexpr std::size_t kBufferSize = 65536; // ~1.36s at 48kHz, power-of-2

    FractionalDelay<kBufferSize> delayL;
    FractionalDelay<kBufferSize> delayR;
    OnePoleLPF dampL, dampR;
    DCBlocker dcL, dcR;

    OnePoleSmoother tapTimeSmooth[3];
    OnePoleSmoother fbSmooth;
    float sampleRate = 48000.0f;

    void setSampleRate(float sr) noexcept {
        sampleRate = std::max(sr, 1.0f);
        dcL.setSampleRate(sampleRate);
        dcR.setSampleRate(sampleRate);
        dampL.setCutoff(6000.0f, sampleRate);
        dampR.setCutoff(6000.0f, sampleRate);
        for (int i = 0; i < 3; ++i) {
            tapTimeSmooth[i].setTimeMs(35.0f, sampleRate);
            tapTimeSmooth[i].reset(0.25f * sampleRate * static_cast<float>(i + 1) * 0.5f);
        }
        fbSmooth.setTimeMs(18.0f, sampleRate);
        fbSmooth.reset(0.0f);
    }

    void reset() noexcept {
        delayL.reset();
        delayR.reset();
        dampL.reset();
        dampR.reset();
        dcL.reset();
        dcR.reset();
        fbSmooth.reset(0.0f);
    }

    struct Params {
        float tapTimeSec[3] = { 0.18f, 0.36f, 0.54f };
        float tapLevel[3]   = { 0.0f, 0.0f, 0.0f };
        float feedback      = 0.35f; // 0..0.95
        float dampingHz     = 6000.0f;
        bool  pingPong      = false;
        bool  hardInput     = false; // Mono-sum input to L when ping-pong is enabled
    };

    inline StereoSample process(StereoSample in, const Params& p) noexcept {
        const float maxSamples = static_cast<float>(kBufferSize - 8);
        const float fb = fbSmooth.process(std::clamp(p.feedback, 0.0f, 0.96f));

        dampL.setCutoff(p.dampingHz, sampleRate);
        dampR.setCutoff(p.dampingHz, sampleRate);

        float tSamples[3];
        for (int i = 0; i < 3; ++i) {
            const float target = std::clamp(p.tapTimeSec[i] * sampleRate, 8.0f, maxSamples);
            tSamples[i] = tapTimeSmooth[i].process(target);
        }

        // Read 3 taps from L and R lines
        float wetL = 0.0f;
        float wetR = 0.0f;
        for (int i = 0; i < 3; ++i) {
            const float lvl = p.tapLevel[i];
            if (lvl > 0.0001f) {
                wetL += delayL.read(tSamples[i]) * lvl;
                wetR += delayR.read(tSamples[i]) * lvl;
            }
        }

        // Feedback tap uses the longest active tap (tap 3 if nonzero, else tap 1)
        const float fbTapL = delayL.read(tSamples[2]);
        const float fbTapR = delayR.read(tSamples[2]);

        const float fbFilteredL = dcL.process(dampL.process(fbTapL));
        const float fbFilteredR = dcR.process(dampR.process(fbTapR));

        float inL = in.L;
        float inR = in.R;
        if (p.pingPong && p.hardInput) {
            inL = 0.5f * (in.L + in.R);
            inR = 0.0f;
        }

        float writeL = 0.0f;
        float writeR = 0.0f;
        if (p.pingPong) {
            writeL = inL + fb * fbFilteredR;
            writeR = inR + fb * fbFilteredL;
        } else {
            writeL = inL + fb * fbFilteredL;
            writeR = inR + fb * fbFilteredR;
        }

        delayL.write(flushDenormal(fastTanh(writeL)));
        delayR.write(flushDenormal(fastTanh(writeR)));

        return { in.L + wetL, in.R + wetR };
    }
};

} // namespace dsp
